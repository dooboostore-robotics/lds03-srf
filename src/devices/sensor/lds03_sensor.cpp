#include "lds03_srf/devices/sensor/lds03_sensor.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

#include "lds03_srf/hardware/lds_base_hardware.hpp"
#include "srf_engine/math.hpp"
#include "srf_engine/qos.hpp"

namespace lds03_srf {

namespace {
constexpr double kPadding = 0.05;  // m around the shapes: the lidar measures about 1 cm off here and there, and one point of a leg in the map stays
constexpr double kRing = 0.1;      // s, one turn of the LDS-03: a beam is up to this much older than the scan
}  // namespace

Lds03Sensor::Lds03Sensor(srf_engine::Context& context, LdsBaseHardware& device, std::string topic,
                         std::string frame_id, std::string node)
    : srf_engine::device::Sensor(context), device_(device), topic_(std::move(topic)),
      frame_id_(std::move(frame_id)), node_(std::move(node)) {}

bool Lds03Sensor::is_connected() const { return device_.is_connected(); }

bool Lds03Sensor::read(double time, double period) {
  (void)time;
  (void)period;
  if (auto scan = device_.take_scan(now()); scan && context().topics().publishing(topic_, node_)) {
    scan->header.frame_id = frame_id_;
    ScanFilter filter;
    {
      std::lock_guard<std::mutex> lock(filter_mutex_);
      filter = filter_;
    }
    bool known = true;
    if (!topic_.empty() && (filter.tf || !filter.boxes.empty())) {
      context().topics().publish<srf_engine::msgs::LaserScan>(topic_ + "_raw", *scan, srf_engine::QOS_SENSOR_DATA, node_);
      known = apply(filter, *scan);
    }
    if (!topic_.empty() && known) {
      context().topics().publish<srf_engine::msgs::LaserScan>(topic_, std::move(*scan),
                                                        srf_engine::QOS_SENSOR_DATA, node_);
    }
  }
  return device_.is_connected() && device_.scan_age() <= 1.0;
}

bool Lds03Sensor::apply(const ScanFilter& filter, srf_engine::msgs::LaserScan& scan) {
  struct Placed {
    const srf_tf::BodyShape* shape;
    srf_engine::msgs::Transform shape_from_scan;
  };
  std::vector<Placed> body;
  std::string waiting;
  if (filter.tf && !filter.body) waiting = "waiting for robot_description";
  if (filter.tf && filter.body && filter.buffer != nullptr) {
    // A leg moves while the lidar turns: where it is now, and where it was when the ring began
    for (const std::optional<double>& at : {std::optional<double>{}, std::optional<double>{scan.header.stamp - 0.5 * kRing}, std::optional<double>{scan.header.stamp - kRing}}) {
      for (const auto& shape : *filter.body) try {
          const auto link = filter.buffer->lookup_transform(frame_id_, shape.link, at).transform;
          body.push_back({&shape, srf_engine::math::inverse(srf_engine::math::compose(link, shape.link_from_shape))});
        } catch (const srf_tf::TransformException&) {
          if (!at) waiting = "waiting for the TF of " + shape.link;  // the past is not there for the first scans: now is enough
        }
    }
  }
  {
    std::lock_guard<std::mutex> lock(filter_mutex_);
    waiting_ = waiting;
  }
  if (!waiting.empty()) return false;  // a leg in a scan stays in the map for good
  for (std::size_t i = 0; i < scan.ranges.size(); ++i) {
    if (!std::isfinite(scan.ranges[i])) continue;
    const double angle = scan.angle_min + static_cast<double>(i) * scan.angle_increment, range = static_cast<double>(scan.ranges[i]);
    const srf_engine::msgs::Vector3 point{range * std::cos(angle), range * std::sin(angle), 0.0};
    const double x = filter.mount_x + point.x;
    if (std::any_of(filter.boxes.begin(), filter.boxes.end(), [&](const auto& box) { return x >= box[0] && x <= box[1] && point.y >= box[2] && point.y <= box[3]; }) ||
        std::any_of(body.begin(), body.end(), [&](const Placed& part) { return srf_tf::inside(*part.shape, srf_engine::math::apply(part.shape_from_scan, point), kPadding); })) {
      scan.ranges[i] = std::numeric_limits<float>::quiet_NaN();
    }
  }
  return true;
}

void Lds03Sensor::set_scan_filter(ScanFilter filter) {
  std::lock_guard<std::mutex> lock(filter_mutex_);
  filter_ = std::move(filter);
  waiting_.clear();
}

std::string Lds03Sensor::waiting() const {
  std::lock_guard<std::mutex> lock(filter_mutex_);
  return waiting_;
}

}  // namespace lds03_srf

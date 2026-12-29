#include "lds03_srf/lds03_sensor.hpp"

#include <cmath>
#include <limits>
#include <utility>

#include "lds03_srf/lds_base_hardware.hpp"
#include "srf_engine/qos.hpp"

namespace lds03_srf {

Lds03Sensor::Lds03Sensor(srf_engine::Context& context, LdsBaseHardware& device, std::string topic,
                         std::string frame_id, std::string node)
    : srf_engine::sensor::Sensor(context), device_(device), topic_(std::move(topic)),
      frame_id_(std::move(frame_id)), node_(std::move(node)) {}

bool Lds03Sensor::is_connected() const { return device_.is_connected(); }

bool Lds03Sensor::read(double time, double period) {
  (void)time;
  (void)period;
  if (auto scan = device_.take_scan(now()); scan && context().topics().publishing(topic_, node_)) {
    scan->header.frame_id = frame_id_;
    BodyFilter filter;
    {
      std::lock_guard<std::mutex> lock(filter_mutex_);
      filter = filter_;
    }
    if (filter.enabled) {
      for (std::size_t i = 0; i < scan->ranges.size(); ++i) {
        const float distance = scan->ranges[i];
        if (!std::isfinite(distance)) continue;
        const double angle = scan->angle_min + static_cast<double>(i) * scan->angle_increment;
        const double x = filter.mount_x + static_cast<double>(distance) * std::cos(angle);
        const double y = static_cast<double>(distance) * std::sin(angle);
        if (x >= filter.box[0] && x <= filter.box[1] && y >= filter.box[2] && y <= filter.box[3]) {
          scan->ranges[i] = std::numeric_limits<float>::infinity();
        }
      }
    }
    if (!topic_.empty()) {
      context().topics().publish<srf_engine::msgs::LaserScan>(topic_, std::move(*scan),
                                                        srf_engine::QOS_SENSOR_DATA, node_);
    }
  }
  return device_.is_connected() && device_.scan_age() <= 1.0;
}

void Lds03Sensor::set_body_filter(const BodyFilter& filter) {
  std::lock_guard<std::mutex> lock(filter_mutex_);
  filter_ = filter;
}

}  // namespace lds03_srf

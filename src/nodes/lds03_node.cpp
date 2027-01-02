#include "lds03_srf/nodes/lds03_node.hpp"

#include <stdexcept>
#include <utility>

#include "lds03_srf/devices/sensor/lds03_sensor.hpp"
#include "lds03_srf/hardware/lds_base_hardware.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/device/device_manager.hpp"
#include "srf_engine/urdf.hpp"
#include "srf_engine/util/strings.hpp"

namespace lds03_srf {

namespace {
bool positive(double value) { return value > 0.0; }
bool valid_boxes(const std::vector<double>& boxes) {
  if (boxes.size() % 4 != 0) return false;
  for (std::size_t i = 0; i < boxes.size(); i += 4) {
    if (!(boxes[i] < boxes[i + 1] && boxes[i + 2] < boxes[i + 3])) return false;
  }
  return true;
}
void add_value(srf_engine::msgs::DiagnosticStatus& status, std::string key, std::string value) {
  status.values.push_back(srf_engine::msgs::KeyValue{std::move(key), std::move(value)});
}
}  // namespace

Lds03Node::Lds03Node(srf_engine::Context& context, std::unique_ptr<LdsBaseHardware> device, std::string name,
                     std::map<std::string, srf_engine::ParamValue> parameters)
    : Lds03Node(context, *device, std::move(name), std::move(parameters)) {
  owned_ = std::move(device);
}

Lds03Node::Lds03Node(srf_engine::Context& context, LdsBaseHardware& device, std::string name,
                     std::map<std::string, srf_engine::ParamValue> parameters)
    : LifecycleNode(context, std::move(name), std::move(parameters)), device_(device) {
  // 토픽 · 프레임은 켤 때 센서에 박혀 읽기 전용, 주기는 바꾸면 센서를 그 주기로 다시 등록
  const srf_engine::msgs::rcl_interfaces::ParameterDescriptor read_only{.read_only = true};
  const std::string topic = declare_parameter<std::string>("topic", "scan", read_only);
  const std::string frame_id = declare_parameter<std::string>("frame_id", "base_scan", read_only);
  period_ = declare_parameter<double>("period", 0.1, positive, [this](const double& value) {
    if (!this->context().devices().remove(this->name())) return;  // configure 전: on_configure 가 새 값을 쓴다. Lds03Sensor 는 start/stop 이 없어 장치는 그대로 돈다
    if (!this->context().devices().add(*sensor_, this->name(), value)) {
      logger().warn("Lds03Node: could not re-register sensor '%s'", this->name().c_str());
    }
  });
  const auto reapply = [this](const auto&) { apply_scan_filter(); };
  filter_tf_ = declare_parameter<bool>("scan_filter.tf", false, nullptr, reapply);
  filter_boxes_ = declare_parameter<std::vector<double>>("scan_filter.boxes", std::vector<double>{}, valid_boxes, reapply);
  mount_x_ = declare_parameter<double>("mount_x", 0.0, nullptr, reapply);
  const double diagnostics_period = declare_parameter<double>("diagnostics_period", 1.0, positive, [this](const double& value) {
    diagnostics_timer_.cancel();
    diagnostics_timer_ = create_timer(value, [this] { publish_diagnostics(); });
  });
  data_timeout_ = declare_parameter<double>("data_timeout", 2.0, positive);
  diagnostics_name_ = declare_parameter<std::string>("diagnostics_name", "LDS-03");
  hardware_id_ = declare_parameter<std::string>("hardware_id", "");

  switch_topic(topic, {.parameter = "enable_scan", .warning = "SLAM · 충돌 감시 · costmap 이 라이다를 못 본다 (충돌 감시는 로봇을 세운다)"});
  sensor_ = std::make_unique<Lds03Sensor>(context, device_, resolve_name(topic), frame_id, this->name());  // 센서는 Context 로 바로 발행한다: 이름 바꾸기 (remappings) 를 여기서 푼다
  apply_scan_filter();
  diagnostics_timer_ = create_timer(diagnostics_period, [this] { publish_diagnostics(); });
  create_wall_timer(0.1, [this] {
    const bool here = there();
    follow_device(here, here ? "scans come" : device_.is_connected() ? "connected, waiting for a scan" : "not connected");
  });
  autostart();
}

Lds03Node::CallbackReturn Lds03Node::on_configure(const State&) {
  device_.start();
  if (!context().devices().add(*sensor_, name(), period_.value())) {
    logger().warn("Lds03Node: could not register sensor '%s' (name taken?)", name().c_str());
  }
  return CallbackReturn::SUCCESS;
}

Lds03Node::CallbackReturn Lds03Node::on_activate(const State&) {
  if (there()) return CallbackReturn::SUCCESS;
  set_reason(device_.is_connected() ? "connected, waiting for a scan" : "not connected");
  return CallbackReturn::FAILURE;  // active with the first scan
}

Lds03Node::CallbackReturn Lds03Node::on_cleanup(const State&) {
  context().devices().remove(name());
  device_.stop();
  there_ = false;
  return CallbackReturn::SUCCESS;
}

bool Lds03Node::there() {
  there_ = device_.is_connected() && (there_ || device_.scan_age() <= data_timeout_.value());
  return there_;
}

Lds03Node::~Lds03Node() {
  shutdown();  // 구독 · 타이머 콜백이 아래에서 지우는 멤버를 더 만지지 못하게 (Node::~Node 는 멤버가 사라진 뒤에야 끊는다)
}

void Lds03Node::apply_scan_filter() {
  if (!sensor_) return;
  ScanFilter filter;
  filter.tf = filter_tf_.value();
  filter.buffer = &buffer_;
  filter.mount_x = mount_x_.value();
  const auto boxes = filter_boxes_.value();
  for (std::size_t i = 0; i + 3 < boxes.size(); i += 4) filter.boxes.push_back({boxes[i], boxes[i + 1], boxes[i + 2], boxes[i + 3]});
  if (filter.tf && !listener_) {
    listener_ = std::make_unique<srf_tf::TransformListener>(buffer_, *this);
    subscribe<srf_engine::msgs::String>("robot_description", [this](const srf_engine::msgs::String& description) {
      try {
        std::string warnings;
        auto shapes = std::make_shared<const std::vector<srf_tf::BodyShape>>(srf_tf::body_shapes(srf_engine::parse_urdf(description.data), context().packages(), warnings));
        if (!warnings.empty()) logger().warn("Lds03Node: the robot's body: %s", warnings.c_str());
        {
          std::lock_guard<std::mutex> lock(body_mutex_);
          body_ = std::move(shapes);
        }
        apply_scan_filter();
      } catch (const std::exception& e) {
        logger().warn("Lds03Node: robot_description: %s", e.what());
      }
    }, srf_engine::QOS_LATCHED);
  }
  {
    std::lock_guard<std::mutex> lock(body_mutex_);
    filter.body = body_;
  }
  sensor_->set_scan_filter(std::move(filter));
}

void Lds03Node::publish_diagnostics() {
  if (!publishes("diagnostics")) return;
  srf_engine::msgs::DiagnosticStatus status;
  status.name = diagnostics_name_.value();
  status.hardware_id = hardware_id_.value().empty() ? device_.port() : hardware_id_.value();
  const double scan_age = device_.scan_age();
  if (!device_.is_connected()) {
    status.level = 2;
    status.message = "not connected";
  } else if (scan_age > data_timeout_.value()) {
    status.level = 1;
    status.message = "scan is stale";
  } else if (const auto waiting = sensor_->waiting(); !waiting.empty()) {
    status.level = 1;
    status.message = waiting;
  } else {
    status.level = 0;
    status.message = "ok";
  }
  add_value(status, "connected", device_.is_connected() ? "true" : "false");
  add_value(status, "port", device_.port());
  add_value(status, "scans", std::to_string(device_.scans()));
  add_value(status, "bad_packets", std::to_string(device_.bad_packets()));
  add_value(status, "scan_age", srf_engine::strings::fixed(scan_age));
  srf_engine::msgs::DiagnosticArray array;
  array.header.stamp = now();
  array.status.push_back(std::move(status));
  publish("diagnostics", std::move(array));
}

}  // namespace lds03_srf

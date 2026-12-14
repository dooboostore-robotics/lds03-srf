#include "lds03_srf/lds03_node.hpp"

#include <utility>

#include "lds03_srf/lds03_sensor.hpp"
#include "lds03_srf/lds_device.hpp"
#include "srf/sensor/sensor_manager.hpp"

namespace lds03_srf {

namespace {
bool positive(double value) { return value > 0.0; }
}  // namespace

Lds03Node::Lds03Node(srf::Context& context, std::unique_ptr<LdsDevice> device, std::string name,
                     std::map<std::string, srf::ParamValue> parameters)
    : Lds03Node(context, *device, std::move(name), std::move(parameters)) {
  owned_ = std::move(device);
}

Lds03Node::Lds03Node(srf::Context& context, LdsDevice& device, std::string name,
                     std::map<std::string, srf::ParamValue> parameters)
    : Node(context, std::move(name), std::move(parameters)), device_(device) {
  const std::string topic = declare_parameter<std::string>("topic", "scan");
  const std::string frame_id = declare_parameter<std::string>("frame_id", "base_scan");
  const double period = declare_parameter<double>("period", 0.1, positive);
  device_.start();
  sensor_ = std::make_unique<Lds03Sensor>(context, device_, topic, frame_id);
  if (!context.sensors().add(*sensor_, this->name(), period)) {
    logger().warn("Lds03Node: could not register sensor '%s' (name taken?)", this->name().c_str());
  }
}

Lds03Node::~Lds03Node() {
  context().sensors().remove(name());
  device_.stop();
}

}  // namespace lds03_srf

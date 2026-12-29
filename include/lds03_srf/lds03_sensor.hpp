#pragma once

#include <array>
#include <mutex>
#include <string>

#include "srf_engine/context.hpp"
#include "srf_engine/device/sensor.hpp"

namespace lds03_srf {

class LdsBaseHardware;

// Drops returns that hit the robot's own body: points inside a box in base_link (x_min, x_max, y_min, y_max),
// with the lidar mounted at (mount_x, 0) facing +x. Off by default — the box is robot-specific.
struct BodyFilter {
  bool enabled = false;
  double mount_x = 0.0;
  std::array<double, 4> box{0.0, 0.0, 0.0, 0.0};
};

// Sensor logic layer for LDS-03. Takes scans from the physical device and publishes them as a topic.
class Lds03Sensor final : public srf_engine::device::Sensor {
 public:
  // node: the node that owns the topic's on/off switch (Node::switch_topic)
  Lds03Sensor(srf_engine::Context& context, LdsBaseHardware& device, std::string topic = "scan",
              std::string frame_id = "base_scan", std::string node = {});

  [[nodiscard]] bool is_connected() const override;
  bool read(double time, double period) override;

  // Thread-safe: may be called while the sensor loop runs (e.g. from a parameter change).
  void set_body_filter(const BodyFilter& filter);

 private:
  std::mutex filter_mutex_;
  BodyFilter filter_;
  LdsBaseHardware& device_;
  std::string topic_;
  std::string frame_id_;
  std::string node_;
};

}  // namespace lds03_srf

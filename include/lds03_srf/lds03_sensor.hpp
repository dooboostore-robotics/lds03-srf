#pragma once

#include <array>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "srf_engine/context.hpp"
#include "srf_engine/device/sensor.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_tf/buffer.hpp"
#include "srf_tf/robot_body.hpp"

namespace lds03_srf {

class LdsBaseHardware;

// Which returns are not for navigation, because they are the robot itself. Nothing is set by default.
struct ScanFilter {
  bool tf = false;  // the collision shapes of the URDF, where TF says they are: for a body that moves (legs, arms)
  const srf_tf::Buffer* buffer = nullptr;                          // for tf
  std::shared_ptr<const std::vector<srf_tf::BodyShape>> body{};   // for tf; null until robot_description has come
  std::vector<std::array<double, 4>> boxes{};  // areas in base_link (x_min, x_max, y_min, y_max), with the lidar at (mount_x, 0) facing +x
  double mount_x = 0.0;
};

// Sensor logic layer for LDS-03. Takes scans from the physical device and publishes them as a topic.
// With a filter the beams that end on the robot are NaN there ("no measurement", REP 117: what is behind is not known, unlike
// infinity), and `<topic>_raw` has the scan as it was measured, for a viewer.
class Lds03Sensor final : public srf_engine::device::Sensor {
 public:
  // node: the node that owns the topic's on/off switch (Node::switch_topic)
  Lds03Sensor(srf_engine::Context& context, LdsBaseHardware& device, std::string topic = "scan",
              std::string frame_id = "base_scan", std::string node = {});

  [[nodiscard]] bool is_connected() const override;
  bool read(double time, double period) override;

  // Thread-safe: may be called while the sensor loop runs (e.g. from a parameter change).
  void set_scan_filter(ScanFilter filter);
  // Why no scan goes out although the lidar measures: the tf filter does not know yet where the body is. Empty when it does.
  [[nodiscard]] std::string waiting() const;

 private:
  // false: where the body is is not known yet
  bool apply(const ScanFilter& filter, srf_engine::msgs::LaserScan& scan);

  mutable std::mutex filter_mutex_;
  ScanFilter filter_;
  std::string waiting_;
  LdsBaseHardware& device_;
  std::string topic_;
  std::string frame_id_;
  std::string node_;
};

}  // namespace lds03_srf

#pragma once

#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "srf_engine/lifecycle/lifecycle_node.hpp"
#include "srf_tf/buffer.hpp"
#include "srf_tf/robot_body.hpp"
#include "srf_tf/tf_topics.hpp"

namespace lds03_srf {

class LdsBaseHardware;
class Lds03Sensor;

// The one thing to create: starts the lidar, publishes its scans and registers itself with context.devices().
// Hand it the real Lds03Hardware (owned) or any LdsBaseHardware, e.g. a simulator stand-in (borrowed).
//
// States (LifecycleNode, srf-engine docs/lifecycle.md): configure starts the lidar, active publishes, cleanup stops it. It starts by itself.
// Active with the first data of a connection, inactive while there is no connection — unless a person deactivated it: then it stays off.
//
// Parameters (defaults; topic and frame_id are read-only, the rest can be changed at run time through the node's
// parameter services):
//   topic "scan", frame_id "base_scan", period 0.1 s (10 Hz, the LDS-03 ring rate)
//   scan_filter.tf false: leave out the beams that end on the robot itself, by robot_description (URDF) and TF
//   scan_filter.boxes []: leave out what is in these areas of base_link, four numbers each (x_min, x_max, y_min, y_max)
//   mount_x 0.0 (lidar x in base_link, for the boxes)
//   diagnostics_period 1.0 s, data_timeout 2.0 s, diagnostics_name "LDS-03", hardware_id "" (= the serial port)
// With a filter `scan` has NaN for what is left out, and `<topic>_raw` is the scan as it was measured (for a viewer).
// Publishes its health on `diagnostics` (connected, port, scans, bad_packets, scan_age).
class Lds03Node final : public srf_engine::LifecycleNode {
 public:
  Lds03Node(srf_engine::Context& context, std::unique_ptr<LdsBaseHardware> device, std::string name = "lds03",
            std::map<std::string, srf_engine::ParamValue> parameters = {});
  Lds03Node(srf_engine::Context& context, LdsBaseHardware& device, std::string name = "lds03",
            std::map<std::string, srf_engine::ParamValue> parameters = {});
  ~Lds03Node() override;

  [[nodiscard]] LdsBaseHardware& device() { return device_; }

 private:
  CallbackReturn on_configure(const State& previous) override;
  CallbackReturn on_activate(const State& previous) override;
  CallbackReturn on_cleanup(const State& previous) override;
  [[nodiscard]] bool there();
  void apply_scan_filter();
  void publish_diagnostics();

  std::unique_ptr<LdsBaseHardware> owned_;
  LdsBaseHardware& device_;
  std::unique_ptr<Lds03Sensor> sensor_;
  // for scan_filter.tf, once it was switched on
  srf_tf::Buffer buffer_;
  std::unique_ptr<srf_tf::TransformListener> listener_;
  std::mutex body_mutex_;
  std::shared_ptr<const std::vector<srf_tf::BodyShape>> body_;
  std::atomic<bool> there_{false};  // scans came on this connection
  srf_engine::Parameter<double> period_;
  srf_engine::Parameter<bool> filter_tf_;
  srf_engine::Parameter<std::vector<double>> filter_boxes_;
  srf_engine::Parameter<double> mount_x_;
  srf_engine::Parameter<double> data_timeout_;
  srf_engine::Parameter<std::string> diagnostics_name_;
  srf_engine::Parameter<std::string> hardware_id_;
  srf_engine::Timer diagnostics_timer_;
};

}  // namespace lds03_srf

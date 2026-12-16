#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "srf_engine/node.hpp"
#include "srf_engine/time/timer.hpp"

namespace lds03_srf {

class LdsDevice;
class Lds03Sensor;

// The one thing to create: starts the lidar, publishes its scans and registers itself with context.sensors().
// Hand it the real Lds03Device (owned) or any LdsDevice, e.g. a simulator stand-in (borrowed).
//
// Parameters (defaults; topic and frame_id are read-only, the rest can be changed at run time through the node's
// parameter services):
//   topic "scan", frame_id "base_scan", period 0.1 s (10 Hz, the LDS-03 ring rate)
//   body_filter false, body_box [] (x_min, x_max, y_min, y_max in base_link), mount_x 0.0 (lidar x in base_link)
//   diagnostics_period 1.0 s, data_timeout 2.0 s, diagnostics_name "LDS-03", hardware_id "" (= the serial port)
// Publishes its health on `diagnostics` (connected, port, scans, bad_packets, scan_age).
class Lds03Node final : public srf_engine::Node {
 public:
  Lds03Node(srf_engine::Context& context, std::unique_ptr<LdsDevice> device, std::string name = "lds03",
            std::map<std::string, srf_engine::ParamValue> parameters = {});
  Lds03Node(srf_engine::Context& context, LdsDevice& device, std::string name = "lds03",
            std::map<std::string, srf_engine::ParamValue> parameters = {});
  ~Lds03Node() override;

  [[nodiscard]] LdsDevice& device() { return device_; }

 private:
  void apply_body_filter();
  void publish_diagnostics();

  std::unique_ptr<LdsDevice> owned_;
  LdsDevice& device_;
  std::unique_ptr<Lds03Sensor> sensor_;
  srf_engine::Parameter<bool> body_filter_;
  srf_engine::Parameter<std::vector<double>> body_box_;
  srf_engine::Parameter<double> mount_x_;
  srf_engine::Parameter<double> data_timeout_;
  srf_engine::Parameter<std::string> diagnostics_name_;
  srf_engine::Parameter<std::string> hardware_id_;
  srf_engine::Timer diagnostics_timer_;
};

}  // namespace lds03_srf

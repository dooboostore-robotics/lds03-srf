#pragma once

#include <map>
#include <memory>
#include <string>

#include "srf/node.hpp"

namespace lds03_srf {

class LdsDevice;
class Lds03Sensor;

// The one thing to create: starts the lidar, publishes its scans and registers itself with context.sensors().
// Hand it the real Lds03Device (owned) or any LdsDevice, e.g. a simulator stand-in (borrowed).
//
// Parameters (defaults): topic "scan", frame_id "base_scan", period 0.1 s (10 Hz, the LDS-03 ring rate)
class Lds03Node final : public srf::Node {
 public:
  Lds03Node(srf::Context& context, std::unique_ptr<LdsDevice> device, std::string name = "lds03",
            std::map<std::string, srf::ParamValue> parameters = {});
  Lds03Node(srf::Context& context, LdsDevice& device, std::string name = "lds03",
            std::map<std::string, srf::ParamValue> parameters = {});
  ~Lds03Node() override;

  [[nodiscard]] LdsDevice& device() { return device_; }

 private:
  std::unique_ptr<LdsDevice> owned_;
  LdsDevice& device_;
  std::unique_ptr<Lds03Sensor> sensor_;
};

}  // namespace lds03_srf

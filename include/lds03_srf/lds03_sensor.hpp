#pragma once

#include <string>

#include "srf/context.hpp"
#include "srf/sensor/sensor.hpp"

namespace lds03_srf {

class LdsDevice;

// Sensor logic layer for LDS-03. Takes scans from the physical device and publishes them as a topic.
class Lds03Sensor final : public srf::sensor::Sensor {
 public:
  Lds03Sensor(srf::Context& context, LdsDevice& device, std::string topic = "scan",
              std::string frame_id = "base_scan");

  [[nodiscard]] bool is_connected() const override;
  bool read(double time, double period) override;

 private:
  LdsDevice& device_;
  std::string topic_;
  std::string frame_id_;
};

}  // namespace lds03_srf

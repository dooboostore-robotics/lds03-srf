#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "srf_engine/hardware/hardware.hpp"
#include "srf_engine/msgs.hpp"

namespace lds03_srf {

// Device interface shared by the real Lds03Hardware and the simulator LDS.
class LdsBaseHardware : public srf_engine::hardware::Hardware {
 public:
  [[nodiscard]] virtual std::optional<srf_engine::msgs::LaserScan> take_scan(double stamp) = 0;
  [[nodiscard]] virtual std::uint64_t scans() const = 0;
  [[nodiscard]] virtual std::uint64_t bad_packets() const = 0;
  [[nodiscard]] virtual double scan_age() const = 0;
  [[nodiscard]] virtual const std::string& port() const = 0;
};

}  // namespace lds03_srf

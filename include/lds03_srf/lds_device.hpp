#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "srf/hardware/hardware.hpp"
#include "srf/msgs.hpp"

namespace lds03_srf {

// Device interface shared by the real Lds03Device and the simulator LDS.
class LdsDevice : public srf::hardware::Hardware {
 public:
  [[nodiscard]] virtual std::optional<srf::msgs::LaserScan> take_scan(double stamp) = 0;
  [[nodiscard]] virtual std::uint64_t scans() const = 0;
  [[nodiscard]] virtual std::uint64_t bad_packets() const = 0;
  [[nodiscard]] virtual double scan_age() const = 0;
  [[nodiscard]] virtual const std::string& port() const = 0;
};

}  // namespace lds03_srf

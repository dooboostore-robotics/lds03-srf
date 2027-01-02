#include "lds03_srf/simulator/hardware/simulated_lds_hardware.hpp"

#include <cmath>
#include <cstdio>
#include <limits>

namespace lds03_srf::simulator {

SimulatedLdsHardware::SimulatedLdsHardware(SimulatedLdsOptions options)
    : srf_simulator::SimPlugin({"lds03_srf.lds03", "LDS-03 (sim)", "1.0", {"LidarMount"}}), options_(std::move(options)), rng_(options_.seed) {}

SimulatedLdsHardware::~SimulatedLdsHardware() { detach(); }

void SimulatedLdsHardware::initialize(srf_simulator::SimHost& /*host*/, srf_simulator::RobotSlot& robot) {
  auto* lidar = robot.mount<srf_simulator::mounts::LidarMount>();
  if (lidar == nullptr) {
    std::fprintf(stderr, "[lds03_srf::simulator] the robot has no LidarMount — no scans\n");
    return;
  }
  attach(*lidar);
}

void SimulatedLdsHardware::attach(srf_simulator::mounts::LidarMount& lidar) {
  lidar_ = &lidar;
  lidar.set_scan_callback([this](const srf_engine::msgs::LaserScan& scan) {
    std::lock_guard<std::mutex> lock(mutex_);
    scan_ = scan;
    ++scans_;
    last_scan_ = std::chrono::steady_clock::now();
    has_scan_ = true;
  });
}

void SimulatedLdsHardware::detach() {
  if (lidar_ != nullptr) lidar_->set_scan_callback({});
  lidar_ = nullptr;
}

std::optional<srf_engine::msgs::LaserScan> SimulatedLdsHardware::take_scan(double stamp) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!scan_) return std::nullopt;
  auto scan = std::move(scan_);
  scan_.reset();
  scan->header.stamp = stamp;
  constexpr double kPi = 3.141592653589793;
  std::normal_distribution<double> normal(0.0, 1.0);
  std::uniform_real_distribution<double> uniform(0.0, 1.0);
  if (!options_.noisy) return scan;  // the clean (--no-noise) scan has neither noise nor body occlusion, as before
  for (std::size_t i = 0; i < scan->ranges.size(); ++i) {
    auto& range = scan->ranges[i];
    const double deg = std::fmod((scan->angle_min + static_cast<double>(i) * scan->angle_increment) * 180.0 / kPi + 720.0, 360.0);
    bool blocked = false;
    for (const auto& [from, to] : options_.blocked_sectors) blocked = blocked || (deg >= from && deg <= to);
    if (blocked) {
      range = std::numeric_limits<float>::infinity();
      continue;
    }
    if (!std::isfinite(range) || range < scan->range_min || range > scan->range_max) continue;
    if (uniform(rng_) < options_.dropout) {
      range = std::numeric_limits<float>::infinity();
      continue;
    }
    range = static_cast<float>(static_cast<double>(range) + normal(rng_) * options_.range_sigma);
  }
  return scan;
}

std::uint64_t SimulatedLdsHardware::scans() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return scans_;
}

double SimulatedLdsHardware::scan_age() const {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!has_scan_) return 1e9;
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - last_scan_).count();
}

std::string SimulatedLdsHardware::noise_summary() const {
  if (!options_.noisy) return "off";
  char buffer[128];
  std::snprintf(buffer, sizeof(buffer), "range sigma=%.3f m dropout=%.2f%%", options_.range_sigma, options_.dropout * 100.0);
  return buffer;
}

}  // namespace lds03_srf::simulator

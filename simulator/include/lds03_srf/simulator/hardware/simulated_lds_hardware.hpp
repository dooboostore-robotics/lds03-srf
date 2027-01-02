#pragma once
// A simulated LDS-03: the same LdsBaseHardware interface as the real lidar, fed by srf-simulator.
//   As a simulator plugin it finds the robot's LidarMount (or a tool attaches one directly) and takes the robot's true scans.
//   On take_scan() it adds what the real unit does: range noise and beam dropout (measured on a real LDS-03), and the
//   sectors the robot's own body hides (robot-specific, given by the app). With noisy = false the scan passes through clean.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "lds03_srf/hardware/lds_base_hardware.hpp"
#include "srf_simulator/mounts/lidar_mount.hpp"
#include "srf_simulator/sim_plugin.hpp"

namespace lds03_srf::simulator {

struct SimulatedLdsOptions {
  bool noisy = true;
  std::uint32_t seed = 42;
  double range_sigma = 0.003;  // m — real LDS-03, same beam while still: 2.9 mm (2026-12-08, 1215 scans)
  double dropout = 0.006;      // real: a beam that always sees something is empty 0.56% of the time
  // Sectors hidden by the robot's own body, in degrees of the scan frame [from, to] (e.g. a Waffle Pi's rear 135°–204°)
  std::vector<std::pair<double, double>> blocked_sectors;
};

class SimulatedLdsHardware final : public lds03_srf::LdsBaseHardware, public srf_simulator::SimPlugin {
 public:
  explicit SimulatedLdsHardware(SimulatedLdsOptions options = {});
  ~SimulatedLdsHardware() override;

  // srf_simulator::SimPlugin: needs the robot's LidarMount
  void initialize(srf_simulator::SimHost& host, srf_simulator::RobotSlot& robot) override;  // attaches to that robot's mount
  void shutdown() override { detach(); }
  void attach(srf_simulator::mounts::LidarMount& lidar);
  void detach();

  // lds03_srf::LdsBaseHardware
  void start() override { connected_.store(true); }
  void stop() override { connected_.store(false); }
  void connect() override { connected_.store(true); }
  void disconnect() override { connected_.store(false); }
  [[nodiscard]] bool is_connected() const override { return connected_.load(); }
  [[nodiscard]] std::optional<srf_engine::msgs::LaserScan> take_scan(double stamp) override;
  [[nodiscard]] std::uint64_t scans() const override;
  [[nodiscard]] std::uint64_t bad_packets() const override { return 0; }
  [[nodiscard]] double scan_age() const override;
  [[nodiscard]] const std::string& port() const override { return port_; }
  [[nodiscard]] std::string noise_summary() const;

 private:
  SimulatedLdsOptions options_;
  srf_simulator::mounts::LidarMount* lidar_ = nullptr;
  std::atomic<bool> connected_{true};
  std::mt19937 rng_;
  std::string port_ = "sim";
  mutable std::mutex mutex_;
  std::optional<srf_engine::msgs::LaserScan> scan_;
  std::uint64_t scans_ = 0;
  std::chrono::steady_clock::time_point last_scan_{};
  bool has_scan_ = false;
};

}  // namespace lds03_srf::simulator

#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "srf/msgs.hpp"

#include "lds03_srf/lds_device.hpp"

namespace lds03_srf {

// LDS-03 (COIN-D4) packet parser. A pure parser, testable without a serial port.
class LdsParser {
 public:
  static constexpr int kBeams = 360;
  static constexpr double kRangeMin = 0.05;
  static constexpr double kRangeMax = 12.0;
  static constexpr int kMaxSamples = 128;

  explicit LdsParser(int beams = kBeams, bool reverse = true);

  void feed(const std::uint8_t* data, std::size_t size);
  [[nodiscard]] std::optional<std::vector<float>> take_scan();
  [[nodiscard]] std::uint64_t bad_packets() const { return bad_packets_.load(); }
  [[nodiscard]] int beams() const { return beams_; }

 private:
  struct Packet {
    std::vector<std::pair<double, double>> points;
    bool ring_start = false;
  };
  [[nodiscard]] std::optional<Packet> parse(const std::uint8_t* header, const std::uint8_t* payload, int count);
  void complete();

  const int beams_;
  const bool reverse_;
  std::vector<std::uint8_t> buffer_;
  std::vector<std::pair<double, double>> pending_;
  double last_interval_ = 0.0;
  std::optional<std::vector<float>> scan_;
  mutable std::mutex scan_mutex_;
  std::atomic<std::uint64_t> bad_packets_{0};
};

// Real LDS-03 serial device: 230400 baud, 10 Hz. USB2LDS only sends data with DTR low.
// Points on the robot body (inside a base_link box) are removed.
// Topic/frame are set by the sensor logic layer (Lds03Sensor).
class Lds03Device final : public LdsDevice {
 public:
  explicit Lds03Device(std::string port, double mount_x = 0.060, bool reverse = true,
                       bool body_filter = true, int baud = 230400);
  ~Lds03Device() override;

  Lds03Device(const Lds03Device&) = delete;
  Lds03Device& operator=(const Lds03Device&) = delete;

  void start() override;
  void stop() override;
  void connect() override;
  void disconnect() override;
  [[nodiscard]] bool is_connected() const override { return connected_.load(); }

  // Fills header.stamp only. frame_id/topic are set by the Sensor layer.
  [[nodiscard]] std::optional<srf::msgs::LaserScan> take_scan(double stamp) override;
  [[nodiscard]] std::uint64_t scans() const override { return scans_.load(); }
  [[nodiscard]] std::uint64_t bad_packets() const override { return parser_.bad_packets(); }
  [[nodiscard]] double scan_age() const override;
  [[nodiscard]] const std::string& port() const override { return port_; }

 private:
  void reader_loop();
  void close_fd();
  bool send_line(const std::uint8_t* data, std::size_t size);

  static constexpr std::array<double, 4> kBodyBox{-0.21, 0.075, -0.17, 0.17};

  std::string port_;
  const double mount_x_;
  const bool body_filter_;
  const int baud_;
  LdsParser parser_;

  std::atomic<bool> stop_{false};
  std::atomic<bool> connected_{false};
  std::atomic<bool> auto_connect_{true};
  std::atomic<std::uint64_t> scans_{0};
  std::thread reader_thread_;
  mutable std::mutex fd_mutex_;
  int fd_ = -1;
  std::chrono::steady_clock::time_point last_data_{};
  mutable std::mutex scan_time_mutex_;
  std::chrono::steady_clock::time_point last_scan_time_{};
  bool has_scan_time_ = false;
};

}  // namespace lds03_srf

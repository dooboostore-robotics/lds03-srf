// The state of Lds03Node follows the lidar; a person's choice comes first
#include <atomic>
#include <chrono>
#include <string>
#include <thread>

#include "lds03_srf/hardware/lds_base_hardware.hpp"
#include "lds03_srf/nodes/lds03_node.hpp"
#include "srf_engine/context.hpp"
#include "srf_engine/device/device_manager.hpp"
#include "test_framework.hpp"

using namespace std::chrono_literals;

namespace {
template <typename Ready>
bool eventually(const Ready& ready, std::chrono::milliseconds limit = 8000ms) {
  const auto end = std::chrono::steady_clock::now() + limit;
  while (!ready() && std::chrono::steady_clock::now() < end) std::this_thread::sleep_for(5ms);
  return ready();
}
template <typename Node>
bool state(const Node& node, const std::string& label) {
  return eventually([&] { return node.get_current_state().label == label; });
}

class Lidar final : public lds03_srf::LdsBaseHardware {  // a scan whenever it is asked, while plugged in and turning
 public:
  std::atomic<bool> plugged{true}, turning{true}, started{false};
  void start() override { started = true; }
  void stop() override { started = false; }
  void connect() override {}
  void disconnect() override {}
  [[nodiscard]] bool is_connected() const override { return plugged && started; }
  std::optional<srf_engine::msgs::LaserScan> take_scan(double stamp) override {
    if (!is_connected() || !turning) return std::nullopt;
    srf_engine::msgs::LaserScan scan;
    scan.header.stamp = stamp;
    scan.ranges.assign(360, 1.0F);
    came_ = true;
    return scan;
  }
  [[nodiscard]] std::uint64_t scans() const override { return 0; }
  [[nodiscard]] std::uint64_t bad_packets() const override { return 0; }
  [[nodiscard]] double scan_age() const override { return came_ && turning ? 0.0 : 1e9; }
  [[nodiscard]] const std::string& port() const override { return port_; }

 private:
  std::atomic<bool> came_{false};
  std::string port_ = "fake";
};
}  // namespace

SRF_TEST(lds03_node_is_active_while_the_lidar_is_there) {
  srf_engine::Context context;
  Lidar lidar;
  lidar.turning = false;
  std::atomic<int> scans{0};
  const auto subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>("scan", [&](const srf_engine::msgs::LaserScan&) { ++scans; });
  const auto more = [&] {
    const int before = scans;
    return eventually([&] { return scans > before + 2; });
  };
  CHECK(context.devices().start());
  {
    lds03_srf::Lds03Node node(context, lidar);
    CHECK_EQ(std::string("inactive"), node.get_current_state().label);
    CHECK_EQ(std::string("connected, waiting for a scan"), node.state_reason());
    lidar.turning = true;
    CHECK(state(node, "active"));
    CHECK(more());
    lidar.plugged = false;
    CHECK(state(node, "inactive"));
    CHECK_EQ(std::string("not connected"), node.state_reason());
    lidar.plugged = true;
    CHECK(state(node, "active"));
    CHECK(more());

    CHECK(node.deactivate("not needed"));
    lidar.plugged = false;
    std::this_thread::sleep_for(300ms);
    lidar.plugged = true;
    std::this_thread::sleep_for(300ms);
    CHECK_EQ(std::string("not needed"), node.state_reason());
    const int before = scans;
    std::this_thread::sleep_for(300ms);
    CHECK_EQ(before, scans.load());
    CHECK(lidar.started);  // it keeps turning: back at once
    CHECK(node.activate());
    CHECK(more());

    CHECK(node.deactivate() && node.cleanup());
    CHECK(!lidar.started);
    CHECK(node.configure());
    (void)node.activate();
    CHECK(state(node, "active"));
    CHECK(more());
  }
  CHECK(!lidar.started);
  context.devices().stop();
}

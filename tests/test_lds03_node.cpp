// Lds03Node: creating it starts the device and registers the scan sensor with context.sensors();
// destroying it unregisters and stops the device.
#include <atomic>
#include <memory>
#include <string>

#include "lds03_srf/lds03_node.hpp"
#include "lds03_srf/lds_device.hpp"
#include "srf/sensor/sensor_manager.hpp"
#include "srf/time/time.hpp"
#include "test_framework.hpp"

namespace {

class FakeLds final : public lds03_srf::LdsDevice {
 public:
  bool started = false;
  void start() override { started = true; }
  void stop() override { started = false; }
  void connect() override {}
  void disconnect() override {}
  [[nodiscard]] bool is_connected() const override { return true; }
  std::optional<srf::msgs::LaserScan> take_scan(double stamp) override {
    srf::msgs::LaserScan scan;
    scan.header.stamp = stamp;
    scan.ranges.assign(360, 1.0F);
    return scan;
  }
  [[nodiscard]] std::uint64_t scans() const override { return 0; }
  [[nodiscard]] std::uint64_t bad_packets() const override { return 0; }
  [[nodiscard]] double scan_age() const override { return 0.0; }
  [[nodiscard]] const std::string& port() const override { return port_; }

 private:
  std::string port_ = "fake";
};

}  // namespace

SRF_TEST(lds03_node_registers_publishes_and_unregisters) {
  auto time = std::make_shared<srf::SimulatedTimeSource>();
  srf::Context::Options options;
  options.time_source = time;
  srf::Context context(options);
  FakeLds lidar;
  std::atomic<int> received{0};
  auto subscription = context.topics().subscribe<srf::msgs::LaserScan>(
      "scan", [&](const srf::msgs::LaserScan& scan) { received += scan.ranges.size() == 360 ? 1 : 0; });
  {
    lds03_srf::Lds03Node node(context, lidar);
    CHECK(lidar.started);
    CHECK(context.sensors().start());
    for (int i = 0; i < 30; ++i) {
      time->advance(0.01);  // 0.3 s at 10 Hz
    }
    CHECK(received >= 2);
  }
  CHECK(!lidar.started);
  CHECK(!context.sensors().remove("lds03"));  // the node already removed itself
  context.shutdown();
}

// Lds03Node: creating it starts the device and registers the scan sensor with context.sensors();
// destroying it unregisters and stops the device.
#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "lds03_srf/nodes/lds03_node.hpp"
#include "lds03_srf/lds_device.hpp"
#include "srf_engine/sensor/sensor_manager.hpp"
#include "srf_engine/time/time.hpp"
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
  std::optional<srf_engine::msgs::LaserScan> take_scan(double stamp) override {
    srf_engine::msgs::LaserScan scan;
    scan.header.stamp = stamp;
    scan.angle_min = 0.0;
    scan.angle_increment = 2.0 * 3.14159265358979323846 / 360.0;
    scan.ranges.assign(360, 1.0F);
    scan.ranges[0] = 0.05F;  // straight ahead, 5 cm: inside a body box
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
  auto time = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context::Options options;
  options.time_source = time;
  srf_engine::Context context(options);
  FakeLds lidar;
  std::atomic<int> received{0};
  auto subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>(
      "scan", [&](const srf_engine::msgs::LaserScan& scan) { received += scan.ranges.size() == 360 ? 1 : 0; });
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

SRF_TEST(lds03_node_body_filter_from_parameters) {
  auto time = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context::Options options;
  options.time_source = time;
  srf_engine::Context context(options);
  FakeLds lidar;
  std::vector<float> last;
  auto subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>(
      "scan", [&](const srf_engine::msgs::LaserScan& scan) { last = scan.ranges; });
  lds03_srf::Lds03Node node(context, lidar, "lds03",
                            {{"body_filter", true},
                             {"body_box", std::vector<double>{-0.2, 0.1, -0.1, 0.1}},
                             {"mount_x", 0.0}});
  CHECK(context.sensors().start());
  for (int i = 0; i < 12; ++i) time->advance(0.01);
  CHECK(last.size() == 360);
  CHECK(std::isinf(last[0]));       // the body hit is dropped
  CHECK_NEAR(1.0, last[90], 1e-6);  // 1 m to the side stays
  // turned off at run time through the parameter
  context.parameters().set("lds03", "body_filter", srf_engine::ParamValue{false});
  for (int i = 0; i < 12; ++i) time->advance(0.01);
  CHECK_NEAR(0.05, last[0], 1e-6);
  context.sensors().stop();
  context.shutdown();
}

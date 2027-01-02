// Lds03Node: creating it starts the device and registers the scan sensor with context.devices();
// destroying it unregisters and stops the device.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "lds03_srf/nodes/lds03_node.hpp"
#include "lds03_srf/hardware/lds_base_hardware.hpp"
#include "srf_engine/device/device_manager.hpp"
#include "srf_engine/time/simulated_time_source.hpp"
#include "test_framework.hpp"

namespace {

class FakeLds final : public lds03_srf::LdsBaseHardware {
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
    CHECK(context.devices().start());
    for (int i = 0; i < 30; ++i) {
      time->advance(0.01);  // 0.3 s at 10 Hz
    }
    CHECK(received >= 2);
  }
  CHECK(!lidar.started);
  CHECK(!context.devices().remove("lds03"));  // the node already removed itself
  context.shutdown();
}

SRF_TEST(lds03_node_scan_filter_boxes) {
  auto time = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context::Options options;
  options.time_source = time;
  srf_engine::Context context(options);
  FakeLds lidar;
  std::vector<float> last, raw;
  auto subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>(
      "scan", [&](const srf_engine::msgs::LaserScan& scan) { last = scan.ranges; });
  auto raw_subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>(
      "scan_raw", [&](const srf_engine::msgs::LaserScan& scan) { raw = scan.ranges; });
  lds03_srf::Lds03Node node(context, lidar, "lds03",
                            {{"scan_filter.boxes", std::vector<double>{-0.2, 0.1, -0.1, 0.1, -1.1, -0.9, -0.1, 0.1}}, {"mount_x", 0.0}});
  CHECK(context.devices().start());
  for (int i = 0; i < 12; ++i) time->advance(0.01);
  CHECK(last.size() == 360 && raw.size() == 360);
  CHECK(std::isnan(last[0]) && std::isnan(last[180]));  // in the first and in the second box: not measured
  CHECK_NEAR(1.0, last[90], 1e-6);                      // 1 m to the side stays
  CHECK_NEAR(0.05, raw[0], 1e-6);                       // as it was measured
  // without boxes at run time: everything, and nothing more on scan_raw
  context.parameters().set("lds03", "scan_filter.boxes", srf_engine::ParamValue{std::vector<double>{}});
  raw.clear();
  for (int i = 0; i < 12; ++i) time->advance(0.01);
  CHECK_NEAR(0.05, last[0], 1e-6);
  CHECK(raw.empty());
  CHECK_THROWS_AS(node.set_parameter("scan_filter.boxes", std::vector<double>{0.0, 1.0, 0.0}), srf_engine::ParameterRejectedError);
  context.devices().stop();
  context.shutdown();
}

// scan_filter.tf: a leg (a box of 10 cm) is left out where TF says it is, also where it was while the lidar turned; the rest of the room is not
SRF_TEST(lds03_node_scan_filter_tf) {
  auto time = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context::Options options;
  options.time_source = time;
  srf_engine::Context context(options);
  FakeLds lidar;  // 1 m all around
  std::vector<float> last;
  std::string said;
  auto subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>(
      "scan", [&](const srf_engine::msgs::LaserScan& scan) { last = scan.ranges; });
  auto diagnostics = context.topics().subscribe<srf_engine::msgs::DiagnosticArray>(
      "diagnostics", [&](const srf_engine::msgs::DiagnosticArray& array) { for (const auto& status : array.status) if (status.name == "LDS-03") said = status.message; });
  lds03_srf::Lds03Node node(context, lidar, "lds03", {{"scan_filter.tf", true}});
  srf_engine::Node robot(context, "robot");
  CHECK(context.devices().start());
  const auto pass = [&](double seconds) { for (int i = 0; i < static_cast<int>(seconds * 100.0 + 0.5); ++i) time->advance(0.01); };
  pass(1.2);
  CHECK(last.empty());  // a leg in the first scan would stay in the map
  CHECK_EQ(std::string("waiting for robot_description"), said);
  robot.publish("robot_description", srf_engine::msgs::String{R"(<robot name="r"><link name="base_scan"/><link name="leg"><collision><geometry><box size="0.1 0.1 0.1"/></geometry></collision></link>
    <joint name="hip" type="floating"><parent link="base_scan"/><child link="leg"/></joint></robot>)"}, srf_engine::QOS_LATCHED);
  pass(1.2);
  CHECK(last.empty());
  CHECK_EQ(std::string("waiting for the TF of leg"), said);
  const auto leg_at = [&](double angle) {
    srf_engine::msgs::TransformStamped leg;
    leg.header = {context.now(), "base_scan"}, leg.child_frame_id = "leg";
    leg.transform.translation = {std::cos(angle), std::sin(angle), 0.0}, leg.transform.rotation.w = 1.0;
    robot.publish("tf", srf_engine::msgs::TFMessage{{leg}}, srf_engine::QOS_SENSOR_DATA);
  };
  constexpr double kDegree = 3.14159265358979323846 / 180.0;
  for (int i = 0; i < 30; ++i) leg_at(90.0 * kDegree), pass(0.01);
  CHECK(last.size() == 360);
  CHECK(std::isnan(last[90]));
  CHECK(!std::isnan(last[80]) && !std::isnan(last[100]) && !std::isnan(last[270]));  // a box around the legs would leave out all of these
  for (int i = 0; i < 30; ++i) leg_at((90.0 + i) * kDegree), pass(0.01);  // it goes 10 degrees while the lidar turns once
  const auto left_out = std::count_if(last.begin(), last.end(), [](float range) { return std::isnan(range); });
  CHECK(left_out > 14 && left_out < 24);  // the leg with its margin is about 8 degrees wide, and 10 more on its way
  context.devices().stop();
  context.shutdown();
}

SRF_TEST(lds03_node_periods_live_wiring_read_only) {  // ROS 2: period / diagnostics_period take effect, topic is read-only
  namespace rcl = srf_engine::msgs::rcl_interfaces;
  auto time = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context::Options options;
  options.time_source = time;
  srf_engine::Context context(options);
  FakeLds lidar;
  std::atomic<int> received{0};
  auto subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>(
      "scan", [&](const srf_engine::msgs::LaserScan&) { ++received; });
  lds03_srf::Lds03Node node(context, lidar);
  srf_engine::Node client(context, "lds03_param_client");
  CHECK(context.devices().start());
  rcl::SetParametersRequest request;
  rcl::Parameter p;
  p.name = "period";
  p.value.type = static_cast<std::uint8_t>(rcl::ParameterType::Double);
  p.value.double_value = 0.02;
  request.parameters.push_back(p);
  p = {};
  p.name = "diagnostics_period";
  p.value.type = static_cast<std::uint8_t>(rcl::ParameterType::Double);
  p.value.double_value = 0.25;
  request.parameters.push_back(p);
  p = {};
  p.name = "topic";
  p.value.type = static_cast<std::uint8_t>(rcl::ParameterType::String);
  p.value.string_value = "other";
  request.parameters.push_back(p);
  const auto response = client.call_service<rcl::SetParametersRequest, rcl::SetParametersResponse>("lds03/set_parameters", request);
  CHECK_EQ(3U, response.results.size());
  if (response.results.size() == 3) {
    CHECK(response.results[0].successful);
    CHECK(response.results[1].successful);
    CHECK(!response.results[2].successful);
  }
  received = 0;
  for (int i = 0; i < 20; ++i) time->advance(0.01);  // 0.2 s: 10 scans at 50 Hz, 2 at the old 10 Hz
  CHECK(received >= 8);
  bool found = false;
  for (const auto& timer : context.timers().stats())
    if (std::abs(timer.period - 0.25) < 1e-9) found = true;
  CHECK(found);
  CHECK(lidar.started);  // the period change left the device running
  context.devices().stop();
  context.shutdown();
}

SRF_TEST(lds03_node_scan_topic_can_be_remapped) {
  auto time = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context::Options options;
  options.time_source = time;
  options.remappings = {{"scan", "scan_front"}};
  srf_engine::Context context(options);
  FakeLds lidar;
  std::atomic<int> received{0};
  auto subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>(
      "scan_front", [&](const srf_engine::msgs::LaserScan&) { ++received; });
  lds03_srf::Lds03Node node(context, lidar);
  CHECK(context.devices().start());
  for (int i = 0; i < 30; ++i) time->advance(0.01);
  CHECK(received >= 2);
  context.devices().stop();
  context.shutdown();
}

// The scan topic can be switched off and on while the lidar keeps running (the sensor publishes through Context)
SRF_TEST(lds03_node_scan_can_be_switched_off) {
  auto time = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context::Options options;
  options.time_source = time;
  srf_engine::Context context(options);
  FakeLds lidar;
  std::atomic<int> received{0};
  auto subscription = context.topics().subscribe<srf_engine::msgs::LaserScan>("scan", [&](const srf_engine::msgs::LaserScan&) { ++received; });
  lds03_srf::Lds03Node node(context, lidar);
  CHECK(context.devices().start());
  const auto run = [&] { for (int i = 0; i < 30; ++i) time->advance(0.01); return received.exchange(0); };
  CHECK(run() >= 2);
  CHECK(context.parameters().declared("lds03").count("enable_scan") == 1);
  node.set_parameter("enable_scan", false);
  CHECK_EQ(0, run());
  CHECK(lidar.started);
  node.set_parameter("enable_scan", true);
  CHECK(run() >= 2);
  context.devices().stop();
  context.shutdown();
}

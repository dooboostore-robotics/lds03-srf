// Lds03 화면 시험: 진짜 diagnostics 토픽 → 화면 글, 다른 이름 항목은 무시
#include <chrono>
#include <thread>

#include "tui/lds03_plugin.hpp"
#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/testing/tui_driver.hpp"
#include "test_framework.hpp"

using namespace std::chrono_literals;
namespace msgs = srf_engine::msgs;

SRF_TEST(lds03_screen_shows_device_values) {
  srf_engine::Context context;
  srf_engine::Node robot(context, "robot", {{"node_diagnostics_period", 0.0}});
  srf_viz::tui::App app(context, {.title = "t"});
  app.install(std::make_unique<lds03_srf::viz::Lds03TuiPlugin>());
  srf_viz::tui::TuiDriver drive(app, 120, 30);

  drive.press("i");  // 탭 글자 = 바로 그 탭
  CHECK(drive.shows("Main › LDS-03 (lidar)"));
  CHECK(drive.shows("LDS-03: no data"));

  msgs::DiagnosticArray array;
  msgs::DiagnosticStatus other;  // 다른 장치 — 보이면 안 된다
  other.name = "Other";
  other.message = "SHOULD_NOT_SHOW";
  msgs::DiagnosticStatus status;
  status.name = "LDS-03";
  status.level = 1;
  status.message = "warming up";
  status.values = {{"scans", "1500"}, {"bad_packets", "3"}, {"scan_age", "0.10"}, {"port", "/dev/ttyUSB0"}, {"connected", "true"}};
  array.status = {other, status};
  for (int i = 0; i < 100 && !drive.shows("warming up"); ++i) {
    robot.publish(srf_engine::DIAGNOSTICS_TOPIC_NAME, array);
    std::this_thread::sleep_for(10ms);
    drive.draw();
  }
  CHECK(drive.shows("LDS-03  warming up"));
  CHECK(drive.shows("scans      ") && drive.shows("  1500"));  // 라벨 · 물결 · 값
  CHECK(drive.shows("bad packets  3"));
  CHECK(drive.shows("port         /dev/ttyUSB0 · connected true"));
  CHECK(drive.shows("SHOULD_NOT_SHOW") == false);
}

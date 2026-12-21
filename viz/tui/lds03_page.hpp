#pragma once
// Lds03 탭 (Menu): 가운데 큰 보기 = 보는 로봇의 LDS-03 진단 값 (3 초 넘게 소식이 없으면 "데이터 없음").
#include "srf_viz/tui/menus/menu.hpp"

namespace srf_viz::core {
class DeviceStatus;
}

namespace lds03_srf::viz {

class Lds03Page final : public srf_viz::tui::Menu {
 public:
  explicit Lds03Page(const srf_viz::core::DeviceStatus& status);
  [[nodiscard]] srf_viz::tui::Lines center_lines() override;

 private:
  const srf_viz::core::DeviceStatus& status_;
};

}  // namespace lds03_srf::viz

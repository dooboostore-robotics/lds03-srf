#pragma once
// lds03-srf 기능 (터미널): diagnostics 의 "LDS-03" 항목을 지켜보고, 경로 "lds03" 로 Lds03Page, 메인 메뉴 한 줄.
// status_name = 노드의 진단 이름, menu_key = 탭의 이름 (다른 탭과 달라야 한다).
#include <memory>
#include <string>

#include "srf_viz/core/i18n.hpp"
#include "srf_viz/tui/plugin.hpp"

namespace srf_viz::core {
class DeviceStatus;
}

namespace lds03_srf::viz {

class Lds03TuiPlugin final : public srf_viz::tui::Plugin {
 public:
  explicit Lds03TuiPlugin(std::string status_name = "LDS-03", std::string menu_key = "i");
  ~Lds03TuiPlugin() override;
  [[nodiscard]] srf_viz::tui::PluginInfo info() const override { return {"lds03", srf_viz::tr("lds03-srf.lds03.lds_03_lidar")}; }
  void install(srf_viz::tui::App& app) override;

 private:
  std::string status_name_;
  std::string menu_key_;
  std::unique_ptr<srf_viz::core::DeviceStatus> status_;
};

}  // namespace lds03_srf::viz

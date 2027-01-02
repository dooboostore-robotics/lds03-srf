#include "tui/lds03_plugin.hpp"

#include <utility>

#include "tui/lds03_page.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/core/models/diagnostics/device_status.hpp"
#include "srf_viz/tui/app.hpp"
#include "srf_viz/tui/menus/go_menu.hpp"

namespace lds03_srf::viz {

Lds03TuiPlugin::Lds03TuiPlugin(std::string status_name, std::string menu_key)
    : status_name_(std::move(status_name)), menu_key_(std::move(menu_key)) {}
Lds03TuiPlugin::~Lds03TuiPlugin() = default;

void Lds03TuiPlugin::install(srf_viz::tui::App& app) {
  app.add_lang(LDS03_SRF_LANG);
  status_ = std::make_unique<srf_viz::core::DeviceStatus>(app.store(), status_name_);
  const srf_viz::core::DeviceStatus& status = *status_;
  app.navigator().route("lds03", [&status](const srf_viz::core::Params&) { return std::make_unique<Lds03Page>(status); });
  app.window().main_menu().add<srf_viz::tui::GoMenu>(menu_key_, srf_viz::i18n::tr_later("lds03-srf.lds03.lds_03_lidar"), app.window(), [&app] { return app.navigator().make("lds03"); });
}

}  // namespace lds03_srf::viz

#include "tui/lds03_page.hpp"

#include "core/lds03_report.hpp"
#include "srf_viz/core/i18n.hpp"
#include "srf_viz/core/models/diagnostics/device_status.hpp"

namespace lds03_srf::viz {

Lds03Page::Lds03Page(const srf_viz::core::DeviceStatus& status) : Menu(srf_viz::i18n::tr_later("lds03-srf.lds03.lds_03_lidar"), Place::Main), status_(status) {}

srf_viz::tui::Lines Lds03Page::center_lines() {
  const auto status = status_.current();
  if (!status) return {{status_.name() + srf_viz::tr("lds03-srf.lds03.no_data_not_in_diagnostics"), srf_viz::core::Tone::Dim}};
  return Lds03Report(*status, status_.history("scans")).lines();
}

}  // namespace lds03_srf::viz

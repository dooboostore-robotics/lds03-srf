#include "tui/lds03_page.hpp"

#include "core/lds03_report.hpp"
#include "srf_viz/core/models/diagnostics/device_status.hpp"

namespace lds03_srf::viz {

Lds03Page::Lds03Page(const srf_viz::core::DeviceStatus& status) : Menu("LDS-03 (라이다)", Place::Main), status_(status) {}

srf_viz::tui::Lines Lds03Page::center_lines() {
  const auto status = status_.current();
  if (!status) return {{status_.name() + ": 데이터 없음 (3 초 동안 diagnostics 에 없다)", srf_viz::core::Tone::Dim}};
  return Lds03Report(*status, status_.history("scans")).lines();
}

}  // namespace lds03_srf::viz

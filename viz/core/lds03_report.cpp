#include "core/lds03_report.hpp"

#include <string>

#include "srf_viz/core/i18n.hpp"
#include "srf_viz/core/models/diagnostics/device_status.hpp"
#include "srf_viz/core/models/diagnostics/diagnostics_row.hpp"

namespace lds03_srf::viz {

using srf_viz::core::Tone;

srf_viz::core::Lines Lds03Report::lines() const {
  const auto& status = status_;
  srf_viz::core::Lines lines;
  lines.push_back({status.name + "  " + (status.message.empty() ? std::string("-") : status.message),
                   srf_viz::core::DiagnosticsRow::level_tone(status.level), true});
  lines.push_back({""});
  const auto get = [&status](const char* key) { return srf_viz::core::DeviceStatus::value(status, key); };
  const std::string bad = get("bad_packets");
  // 물결 = 진단마다 새로 온 스캔 수 (라이다가 느려지거나 멈추면 꺼진다)
  lines.push_back({.text = srf_viz::tr("lds03-srf.common.scans"), .bold = true, .figure = srf_viz::core::Wave{srf_viz::core::steps(scans_)}, .value = get("scans")});
  lines.push_back({.text = srf_viz::tr("lds03-srf.common.bad_packets"), .tone = bad == "0" || bad == "-" ? Tone::Good : Tone::Warn, .bold = true, .value = bad});
  lines.push_back({.text = srf_viz::tr("lds03-srf.common.scan_age"), .bold = true, .value = get("scan_age") + " s"});
  lines.push_back({.text = srf_viz::tr("lds03-srf.common.port"), .tone = Tone::Dim, .value = srf_viz::i18n::text("lds03-srf.common.connected", get("port").c_str(), get("connected").c_str())});
  return lines;
}

}  // namespace lds03_srf::viz

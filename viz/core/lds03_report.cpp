#include "core/lds03_report.hpp"

#include <string>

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
  lines.push_back({.text = "스캔", .bold = true, .figure = srf_viz::core::Wave{srf_viz::core::steps(scans_)}, .value = get("scans")});
  lines.push_back({.text = "깨진 패킷", .tone = bad == "0" || bad == "-" ? Tone::Good : Tone::Warn, .bold = true, .value = bad});
  lines.push_back({.text = "스캔 나이", .bold = true, .value = get("scan_age") + " s"});
  lines.push_back({.text = "포트", .tone = Tone::Dim, .value = get("port") + " · 연결 " + get("connected")});
  return lines;
}

}  // namespace lds03_srf::viz

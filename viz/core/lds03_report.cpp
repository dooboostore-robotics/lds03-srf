#include "core/lds03_report.hpp"

#include <exception>
#include <string>

#include "srf_viz/core/models/diagnostics/device_status.hpp"
#include "srf_viz/core/models/diagnostics/diagnostics_row.hpp"

namespace lds03_srf::viz {

using srf_viz::core::Tone;

namespace {
std::string row(const std::string& label) {
  std::string out = label;
  // 한글 한 자 = 두 칸 (UTF-8 3바이트) — 칸 맞춤
  int width = 0;
  for (std::size_t i = 0; i < label.size(); ++i) {
    const auto c = static_cast<unsigned char>(label[i]);
    if ((c & 0xC0) == 0x80) continue;
    width += c >= 0xE0 ? 2 : 1;
  }
  for (; width < 13; ++width) out += ' ';
  return out;
}
}  // namespace

srf_viz::core::Lines Lds03Report::lines() const {
  const auto& status = status_;
  srf_viz::core::Lines lines;
  lines.push_back({status.name + "  " + (status.message.empty() ? std::string("-") : status.message),
                   srf_viz::core::DiagnosticsRow::level_tone(status.level), true});
  lines.push_back({""});
  const auto get = [&status](const char* key) { return srf_viz::core::DeviceStatus::value(status, key); };
  const std::string bad = get("bad_packets");
  lines.push_back({row("스캔") + get("scans"), Tone::Normal, true});
  lines.push_back({row("깨진 패킷") + bad, bad == "0" || bad == "-" ? Tone::Good : Tone::Warn, true});
  lines.push_back({row("스캔 나이") + get("scan_age") + " s", Tone::Normal, true});
  lines.push_back({row("포트") + get("port") + " · 연결 " + get("connected"), Tone::Dim});
  return lines;
}

}  // namespace lds03_srf::viz

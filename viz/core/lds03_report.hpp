#pragma once
// LDS-03 라이다 진단 항목 → 화면 줄: 스캔 수 · 깨진 패킷 · 스캔 나이 · 포트.
#include <utility>

#include "srf_engine/msgs.hpp"
#include "srf_viz/core/presentation/line.hpp"

namespace lds03_srf::viz {

class Lds03Report {
 public:
  explicit Lds03Report(srf_engine::msgs::DiagnosticStatus status) : status_(std::move(status)) {}
  // 첫 줄 = 이름 · 메시지 (수준 색), 그다음 값 줄들
  [[nodiscard]] srf_viz::core::Lines lines() const;

 private:
  srf_engine::msgs::DiagnosticStatus status_;
};

}  // namespace lds03_srf::viz

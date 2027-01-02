// LDS-03 (COIN-D4) packet parser: decodes angle/distance, bins one ring into a scan, drops bad checksums.
#include <cmath>
#include <cstdint>
#include <vector>

#include "lds03_srf/hardware/lds03_hardware.hpp"
#include "test_framework.hpp"

namespace {

// One packet: AA 55 | ct | count | first angle | last angle | checksum | count × (intensity, distance lo, distance hi).
std::vector<std::uint8_t> packet(bool ring_start, double first_deg, double last_deg, const std::vector<int>& distances_mm) {
  const int count = static_cast<int>(distances_mm.size());
  const std::uint8_t ct = ring_start ? 0x01 : 0x00;
  const auto angle = [](double deg) { return static_cast<std::uint16_t>((static_cast<int>(deg * 64.0) << 1) | 1); };
  const std::uint16_t first = angle(first_deg);
  const std::uint16_t last = angle(last_deg);
  std::vector<std::uint8_t> payload;
  std::uint16_t checksum = static_cast<std::uint16_t>(0x55AA ^ first ^ (ct | (count << 8)) ^ last);
  for (const int mm : distances_mm) {
    const std::uint8_t b0 = 100;
    const auto b1 = static_cast<std::uint8_t>((mm & 0x3F) << 2);
    const auto b2 = static_cast<std::uint8_t>(mm >> 6);
    payload.insert(payload.end(), {b0, b1, b2});
    checksum ^= b0;
    checksum ^= static_cast<std::uint16_t>(b1 | (b2 << 8));
  }
  std::vector<std::uint8_t> out{0xAA, 0x55, ct, static_cast<std::uint8_t>(count),
                                static_cast<std::uint8_t>(first & 0xFF), static_cast<std::uint8_t>(first >> 8),
                                static_cast<std::uint8_t>(last & 0xFF), static_cast<std::uint8_t>(last >> 8),
                                static_cast<std::uint8_t>(checksum & 0xFF), static_cast<std::uint8_t>(checksum >> 8)};
  out.insert(out.end(), payload.begin(), payload.end());
  return out;
}

}  // namespace

SRF_TEST(lds03_parser_bins_one_ring) {
  lds03_srf::LdsParser parser(360, false);
  const auto ring = packet(true, 10.0, 12.0, {1000, 1500, 2000});
  const auto next = packet(true, 0.0, 0.0, {500});  // the next ring start closes the first ring
  parser.feed(ring.data(), ring.size());
  CHECK(!parser.take_scan().has_value());
  parser.feed(next.data(), next.size());
  const auto scan = parser.take_scan();
  CHECK(scan.has_value());
  CHECK_EQ(std::size_t{360}, scan->size());
  CHECK_NEAR(1.0, (*scan)[10], 1e-6);
  CHECK_NEAR(1.5, (*scan)[11], 1e-6);
  CHECK_NEAR(2.0, (*scan)[12], 1e-6);
  CHECK(std::isinf((*scan)[90]));  // no return there
  CHECK_EQ(std::uint64_t{0}, parser.bad_packets());
}

SRF_TEST(lds03_parser_drops_bad_checksum) {
  lds03_srf::LdsParser parser(360, false);
  auto bad = packet(true, 10.0, 12.0, {1000, 1500, 2000});
  bad[8] ^= 0xFF;
  parser.feed(bad.data(), bad.size());
  CHECK_EQ(std::uint64_t{1}, parser.bad_packets());
}

SRF_TEST(lds03_parser_reverse_maps_angles) {
  lds03_srf::LdsParser parser(360, true);  // the LDS-03 turns clockwise; reverse maps it to counter-clockwise
  const auto ring = packet(true, 0.0, 90.0, {1000, 2000});
  const auto next = packet(true, 0.0, 0.0, {3000});
  parser.feed(ring.data(), ring.size());
  parser.feed(next.data(), next.size());
  const auto scan = parser.take_scan();
  CHECK(scan.has_value());
  CHECK_NEAR(1.0, (*scan)[0], 1e-3);    // 0° → 360° → 0°
  CHECK_NEAR(2.0, (*scan)[270], 1e-3);  // 90° → 270°
}

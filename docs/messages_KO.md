[English](messages.md) · 한국어

# 시리얼 패킷

> **요약**: LDS-03 과 `Lds03Hardware` 사이의 USB 시리얼 포트로 오가는 것 (230400 baud, 데이터 8 비트, 숫자는 낮은 바이트부터) 과, 그것이 `sensor_msgs/LaserScan` 이 되는 방법. `src/hardware/lds03_hardware.cpp` 의 `LdsParser` 가 읽는 대로 적었다.

```mermaid
classDiagram
    class Command {
        4 바이트 START
        4 바이트 STOP
    }
    class Packet {
        머리 AA 55
        uint8 ct
        uint8 count
        uint16 first_angle
        uint16 last_angle
        uint16 checksum
    }
    class Sample {
        3 바이트
        거리 mm
    }
    class LaserScan {
        float32 ranges, 빔 360 개
    }
    Command ..> Packet : 시작, 멈춤
    Packet *-- "1..128" Sample
    LaserScan o-- "한 바퀴" Packet
```

## 명령, 컴퓨터 → 라이다

| 명령 | 바이트 | 언제 |
|---|---|---|
| START | `AA 55 F0 0F` | DTR low 로 포트를 열고 100 ms 뒤, 그리고 3 초 동안 바이트가 없으면 다시 |
| STOP | `AA 55 F5 0A` | `stop()` 과 `disconnect()` |

## 패킷, 라이다 → 컴퓨터

10 바이트 뒤에 3 바이트짜리 샘플이 `count` 개: 10 + 3 · `count` 바이트.

| 바이트 | 이름 | 타입 | 단위 | 뜻 |
|---|---|---|---|---|
| 0–1 | 머리 | 2 × uint8 | | `AA 55` |
| 2 | `ct` | uint8 | | 비트 0 = 한 바퀴의 첫 패킷. 나머지 비트는 여기서 안 쓴다 |
| 3 | `count` | uint8 | 샘플 | 1–128. 0 이거나 128 을 넘으면 틀린 패킷으로 센다 |
| 4–5 | 첫 각도 | uint16 | 1/64° | 첫 샘플의 각도 = 값 >> 1. 비트 0 은 1 이어야 한다 |
| 6–7 | 끝 각도 | uint16 | 1/64° | 마지막 샘플의 각도, 같은 방법 |
| 8–9 | checksum | uint16 | | 아래를 보라 |
| 10… | 샘플들 | `count` × 3 바이트 | | 아래를 보라 |

샘플 하나, 바이트 `b0 b1 b2`:

| 칸 | 셈 | 단위 | 뜻 |
|---|---|---|---|
| 거리 | `(b2 << 6) \| (b1 >> 2)` | mm | 50 보다 작거나 12000 보다 크면 뺀다 |
| `b0` | `b0` | | checksum 에만 쓴다: 드라이버는 반사 세기를 내지 않는다 |

**Checksum**: `0x55AA`, 첫 각도, `ct | count << 8`, 끝 각도, 그리고 샘플마다의 `b0` 과 `b1 | b2 << 8` 을 모두 XOR 한 값.

**i 번째 샘플의 각도**: 첫 각도 + i · (끝 − 첫) / (count − 1). 끝 각도가 첫 각도보다 작으면, 360° 를 지나는 패킷이거나 (첫 각도가 270° 보다 크고 끝 각도가 90° 보다 작다: 360° 를 더한다), 아니면 앞 패킷의 간격을 쓴다.

checksum 이 틀리거나 각도의 비트 0 이 0 인 패킷은 버리고 `bad_packets` 에 센다.

## 한 바퀴에서 `LaserScan` 으로

| 필드 | 단위 | 값 |
|---|---|---|
| `header.stamp` | 초 | 센서가 바퀴를 가져간 때 |
| `header.frame_id` | | 파라미터 `frame_id` |
| `angle_min` · `angle_max` · `angle_increment` | rad | 0 · 2π − 2π/360 · 2π/360 |
| `range_min` · `range_max` | m | 0.05 · 12.0 |
| `ranges` | m | 1° 마다 빔 360 개. 저마다 가장 가까운 샘플, 없으면 무한대, 스캔 필터가 뺐으면 (로봇 자신) `NaN` |
| `intensities` | | 비어 있음 |

srf-engine 의 `LaserScan` 에는 ROS 2 와 달리 `time_increment` 와 `scan_time` 이 없다.

라이다는 시계 방향으로 돈다. `reverse` (기본) 면 각도가 360° − 각도가 되어 ROS 처럼 반시계 방향이 된다.

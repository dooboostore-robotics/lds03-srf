English · [한국어](messages_KO.md)

# Serial packets

> **Summary**: what goes over the USB serial port between the LDS-03 and `Lds03Hardware` (230400 baud, 8 data bits, numbers low byte first), and how it becomes a `sensor_msgs/LaserScan`. As read by `LdsParser` in `src/hardware/lds03_hardware.cpp`.

```mermaid
classDiagram
    class Command {
        4 bytes START
        4 bytes STOP
    }
    class Packet {
        header AA 55
        uint8 ct
        uint8 count
        uint16 first_angle
        uint16 last_angle
        uint16 checksum
    }
    class Sample {
        3 bytes
        distance in mm
    }
    class LaserScan {
        float32 ranges, 360 beams
    }
    Command ..> Packet : starts, stops
    Packet *-- "1..128" Sample
    LaserScan o-- "one ring" Packet
```

## Commands, computer → lidar

| Command | Bytes | When |
|---|---|---|
| START | `AA 55 F0 0F` | 100 ms after opening the port with DTR low, and again after 3 s without a byte |
| STOP | `AA 55 F5 0A` | `stop()` and `disconnect()` |

## Packet, lidar → computer

10 bytes, then `count` samples of 3 bytes: 10 + 3 · `count` bytes.

| Byte | Name | Type | Unit | Meaning |
|---|---|---|---|---|
| 0–1 | header | 2 × uint8 | | `AA 55` |
| 2 | `ct` | uint8 | | bit 0 = first packet of a ring; the other bits are not used here |
| 3 | `count` | uint8 | samples | 1–128; 0 or more than 128 counts as a bad packet |
| 4–5 | first angle | uint16 | 1/64° | angle of the first sample = value >> 1; bit 0 must be 1 |
| 6–7 | last angle | uint16 | 1/64° | angle of the last sample, the same way |
| 8–9 | checksum | uint16 | | see below |
| 10… | samples | `count` × 3 bytes | | see below |

A sample, bytes `b0 b1 b2`:

| Field | From | Unit | Meaning |
|---|---|---|---|
| distance | `(b2 << 6) \| (b1 >> 2)` | mm | below 50 or above 12000 it is left out |
| `b0` | `b0` | | only used for the checksum: the driver publishes no intensity |

**Checksum**: the exclusive or of `0x55AA`, first angle, `ct | count << 8`, last angle, and of every sample `b0` and `b1 | b2 << 8`.

**Angle of sample i**: first + i · (last − first) / (count − 1). When the last angle is smaller than the first, the packet either passes 360° (first above 270°, last below 90°: 360° is added), or the step of an earlier packet is used.

A packet with a wrong checksum, or an angle whose bit 0 is 0, is dropped and counted in `bad_packets`.

## From a ring to `LaserScan`

| Field | Unit | Value |
|---|---|---|
| `header.stamp` | s | when the sensor took the ring |
| `header.frame_id` | | parameter `frame_id` |
| `angle_min` · `angle_max` · `angle_increment` | rad | 0 · 2π − 2π/360 · 2π/360 |
| `range_min` · `range_max` | m | 0.05 · 12.0 |
| `ranges` | m | 360 beams of 1°; the nearest sample in each, infinity when there is none, `NaN` when the scan filter left it out (the robot itself) |
| `intensities` | | empty |

srf-engine's `LaserScan` has no `time_increment` and no `scan_time`, unlike ROS 2's.

The lidar turns clockwise; with `reverse` (default) the angle becomes 360° − angle, counter-clockwise as in ROS.

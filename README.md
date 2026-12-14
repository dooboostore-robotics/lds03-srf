# lds03-srf

ROBOTIS **LDS-03** 2D lidar (COIN-D4 module, the TurtleBot3 lidar) driver for [srf](https://github.com/dooboostore-robotics/srf), the ROS 2–style C++ robotics framework.

It ships both layers you need on a robot:

| Layer | Class | What it does |
|---|---|---|
| **Node** | `lds03_srf::Lds03Node` | **The one thing to create.** Starts the lidar, creates the sensor below and registers it with `context.sensors()`; unregisters on destruction. Configured through srf parameters. |
| Device | `lds03_srf::Lds03Device` | Opens the USB2LDS serial port (230400 baud, 10 Hz), starts the motor, parses packets on a reader thread, reconnects on unplug. |
| Device interface | `lds03_srf::LdsDevice` | What the sensor node talks to. Implement it to plug in a simulator stand-in. |
| Packet parser | `lds03_srf::LdsParser` | Pure parser (no serial): bytes in, one 360-beam ring out. Unit-tested. |
| Sensor node | `lds03_srf::Lds03Sensor` | An `srf::sensor::Sensor` that publishes `srf::msgs::LaserScan`. |

## Topics

| Topic (default) | Type | Frame | Rate |
|---|---|---|---|
| `scan` | `LaserScan` (360 beams, 0.05–12 m) | `base_scan` | 10 Hz |

Topic and frame are constructor arguments of `Lds03Sensor`.

## Requirements

- C++20, CMake ≥ 3.25, Linux or macOS (POSIX serial)
- [srf-engine](https://github.com/dooboostore-robotics/srf-engine) (`srf::core`; the serial helpers live in `srf/hardware/serial.hpp`)

## Use it in your srf project

Add it next to srf-engine (for example as a git submodule) and pull it in after the engine:

```bash
git submodule add https://github.com/dooboostore-robotics/lds03-srf.git lds03-srf
```

```cmake
add_subdirectory(../srf-engine srf_engine_build)
add_subdirectory(../lds03-srf lds03_srf_build)
target_link_libraries(my_robot PRIVATE lds03_srf::lds03_srf)
```

```cpp
#include "lds03_srf/lds03_device.hpp"
#include "lds03_srf/lds03_node.hpp"

lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Device>(""));  // "" = /dev/tb3_lidar, else /dev/ttyUSB0
// ...create your other nodes, then run the hardware loops once:
context.sensors().start();
```

| Node parameter | Default | Meaning |
|---|---|---|
| `topic` / `frame_id` / `period` | `scan` / `base_scan` / `0.1` s | Scan topic, its frame, how often a new ring is picked up |
| `body_filter` | `false` | Drop returns that land on the robot's own body. Changeable at run time |
| `body_box` | `[]` | That body as a box in `base_link`: `[x_min, x_max, y_min, y_max]` m. Changeable at run time |
| `mount_x` | `0.0` | Lidar x offset from `base_link` [m], for the body filter. Changeable at run time |
| `diagnostics_period` / `data_timeout` | `1.0` / `2.0` s | Health report interval; a scan older than this is "stale" |
| `diagnostics_name` / `hardware_id` | `LDS-03` / `""` (= port) | Name and id in the `diagnostics` status |

Run-time changes go through the node's standard parameter services (`<name>/set_parameters`, e.g. from the web viewer's parameter panel). Example for a TurtleBot3 Waffle Pi:

```cpp
lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Device>(""), "lds03",
                           {{"body_filter", true}, {"body_box", std::vector<double>{-0.21, 0.075, -0.17, 0.17}}, {"mount_x", 0.060}});
```

The node publishes its health on `diagnostics` once a second: connected, port, scans, bad_packets, scan_age.

`Lds03Device(port, reverse, baud)`:

| Argument | Default | Meaning |
|---|---|---|
| `port` | — | Serial port. Empty picks `/dev/tb3_lidar`, then `/dev/ttyUSB0`. |
| `reverse` | `true` | The LDS-03 turns clockwise; `true` flips it to the ROS counter-clockwise convention. |
| `baud` | `230400` | |

## Stable device name (udev)

```bash
sudo cp udev/99-tb3-lidar.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger   # → /dev/tb3_lidar
```

## Simulator

Implement `lds03_srf::LdsDevice` with your simulator's ray caster and hand a reference to the same `Lds03Node` (`Lds03Node node(context, my_sim_lidar);` — borrowed, not owned). The rest of the robot code can't tell the difference.

## Build and test on its own

```bash
cmake -S . -B build          # finds srf-engine next to this repo, or -DSRF_ENGINE_DIR=/path/to/srf-engine
cmake --build build -j
ctest --test-dir build
```

## Layout

```
include/lds03_srf/   lds03_node.hpp  lds_device.hpp  lds03_device.hpp  lds03_sensor.hpp
src/                 lds03_node.cpp  lds03_device.cpp  lds03_sensor.cpp
tests/               test_lds03_parser.cpp  test_lds03_node.cpp
udev/                99-tb3-lidar.rules
```

## License

MIT — see [LICENSE](LICENSE).

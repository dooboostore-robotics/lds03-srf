English · [한국어](README_KO.md)

# lds03-srf

**The walls around you, ten times a second.** The driver for the ROBOTIS LDS-03 lidar of the TurtleBot3. It publishes `scan`. [See it on the site](https://dooboostore-robotics.github.io/package/lds03-srf).

![Lidar panel: walls seen as red dots on rings of distance](docs/images/front/hero.jpg)

*One turn of the lidar in the web viewer, with the walls as red dots. Simulation.*

| One node | It leaves out the robot | The cable can come out |
|---|---|---|
| Create `Lds03Node`. It starts the motor and publishes 360 distances per turn. | The directions hidden by the robot’s own body can be filtered away. | It connects again by itself when the lidar is back. |

## Try it: without a lidar

The tests put a stand-in in the place of the lidar and run the real node on it:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j 4
SRF_TEST_FILTER=lds03_node ./build/lds03_srf_tests
```

```text
running 10 tests
[ OK ] lds03_node_registers_publishes_and_unregisters
[ OK ] lds03_node_scan_filter_boxes
[ OK ] lds03_node_scan_filter_tf
[ OK ] lds03_node_periods_live_wiring_read_only
[ OK ] lds03_node_scan_topic_can_be_remapped
[ OK ] lds03_node_scan_can_be_switched_off
all tests passed (7 ran)
```

[Getting started](#getting-started) lists what to install first. With a real lidar, continue at [Use it in your srf project](#use-it-in-your-srf-project).

## What is inside

ROBOTIS **LDS-03** 2D lidar (COIN-D4 module, the TurtleBot3 lidar) driver for [srf](https://github.com/dooboostore-robotics/srf), the ROS 2–style C++ robotics framework.

It ships both layers you need on a robot:

| Layer | Class | What it does |
|---|---|---|
| **Node** | `lds03_srf::Lds03Node` | **The one thing to create.** Starts the lidar, creates the sensor below and registers it with `context.devices()`; unregisters on destruction. Configured through srf parameters. |
| Device | `lds03_srf::Lds03Hardware` | Opens the USB2LDS serial port (230400 baud, 10 Hz), starts the motor, parses packets on a reader thread, reconnects on unplug. |
| Device interface | `lds03_srf::LdsBaseHardware` | What the sensor node talks to. Implement it to plug in a simulator stand-in. |
| Packet parser | `lds03_srf::LdsParser` | Pure parser (no serial): bytes in, one 360-beam ring out. Unit-tested. |
| Sensor node | `lds03_srf::Lds03Sensor` | An `srf_engine::device::Sensor` that publishes `srf_engine::msgs::LaserScan`. |

## Flow

```mermaid
flowchart LR
    C["LDS-03<br/>USB serial"] --> D["Lds03Hardware<br/>one ring, 360 beams"]
    S["simulator"] -.-> N
    D --> N["Lds03Node<br/>scan filter"]
    N -->|scan| M["SLAM<br/>collision monitor"]
    N -->|scan| V["viewer"]
    N -->|diagnostics| V
```

Parts, threads, the way of one ring and what happens after an unplug: [architecture](docs/architecture.md). The bytes of the serial packets: [messages](docs/messages.md).

## Topics

| Topic (default) | Type | Frame | Rate |
|---|---|---|---|
| `scan` | `LaserScan` (360 beams, 0.05–12 m) | `base_scan` | 10 Hz |
| `diagnostics` | `DiagnosticArray` | — | 1 Hz: connected, port, scans, bad packets, scan age |

Topic and frame are the node parameters `topic` and `frame_id`. The scan carries the time it was picked up from the driver, not the time each beam was measured; intensities are not published.

## Getting started

Copy the blocks in order. Each one was run as written on macOS and on clean Ubuntu 24.04 and 26.04 machines — no lidar needed.

### 1. Prerequisites

CMake 3.25 or newer, a C++20 compiler, git, zlib, zstd and libsodium (for srf-engine). The driver itself uses only POSIX serial calls.

**macOS** — the Xcode Command Line Tools (compiler, git, zlib) and [Homebrew](https://brew.sh) for CMake:

```bash
xcode-select --install
brew install cmake zstd libsodium
```

**Ubuntu 24.04 / 26.04**:

```bash
sudo apt update && sudo apt install -y build-essential cmake git zlib1g-dev libzstd-dev libsodium-dev
```

Tested with Apple Clang 21 (Xcode 27) + CMake 3.28 on macOS, GCC 13 + CMake 3.28 (Ubuntu 24.04) and GCC 15 + CMake 4.2 (Ubuntu 26.04).

### 2. Get the source

```bash
git clone https://github.com/dooboostore-robotics/lds03-srf.git && cd lds03-srf
```

### 3. Configure

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

The driver needs [srf-engine](https://github.com/dooboostore-robotics/srf-engine) and [srf-tf](https://github.com/dooboostore-robotics/srf-tf). If a checkout sits next to this repo (`../srf-engine` · `../srf-tf`, or `-DSRF_ENGINE_DIR=/path` · `-DSRF_TF_DIR=/path`) it is used; otherwise the first configure downloads it from GitHub (`-DSRF_ENGINE_GIT_TAG=main`), so it needs network access. For faster builds add `-G Ninja` (`brew install ninja` / `sudo apt install ninja-build`).

### 4. Build

```bash
cmake --build build -j 4
```

### 5. Test

```bash
ctest --test-dir build --output-on-failure
```

You should see `100% tests passed, 0 tests failed out of 1` (`lds03_srf_tests`: packet parser, checksum, angle mapping, the node).

### 6. Try it

```bash
SRF_TEST_FILTER=lds03_node ./build/lds03_srf_tests
```

This runs `Lds03Node` against an in-memory stand-in lidar (`FakeLds` in [tests/test_lds03_node.cpp](tests/test_lds03_node.cpp)) — the same way a simulator plugs in — and checks that it starts the device, publishes 360-ray `scan` messages, filters the robot body, changes its rates and switches the scan off while it runs, and unregisters on destruction. You should see seven `[ OK ] lds03_node_…` lines and `all tests passed (7 ran)`. On the real robot, plug the LDS-03 in, set up the [udev rule](#stable-device-name-udev) and create the node with `Lds03Hardware` as shown in [Use it in your srf project](#use-it-in-your-srf-project).

### 7. Use it in your project

With CMake's FetchContent — nothing to clone by hand (srf-engine comes along unless your project already has `srf_engine::srf_engine`):

```cmake
cmake_minimum_required(VERSION 3.25)
project(my_robot LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)

include(FetchContent)
FetchContent_Declare(lds03_srf GIT_REPOSITORY https://github.com/dooboostore-robotics/lds03-srf.git GIT_TAG main GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(lds03_srf)

add_executable(my_robot main.cpp)
target_link_libraries(my_robot PRIVATE lds03_srf::lds03_srf)
```

Or as git submodules under `libs/` (what [srf-examples](https://github.com/dooboostore-robotics/srf-examples) does), engine first:

```bash
git submodule add https://github.com/dooboostore-robotics/srf-engine.git libs/srf-engine
git submodule add https://github.com/dooboostore-robotics/srf-tf.git libs/srf-tf
git submodule add https://github.com/dooboostore-robotics/lds03-srf.git libs/lds03-srf
```

```cmake
add_subdirectory(libs/srf-engine)
add_subdirectory(libs/srf-tf)
add_subdirectory(libs/lds03-srf)
target_link_libraries(my_robot PRIVATE lds03_srf::lds03_srf)
```

`GIT_TAG main` follows the latest commit; pin a commit hash for reproducible builds. The code to create the node is in the next section.

### 8. Troubleshooting

- **`CMake 3.25 or higher is required`** — your CMake is too old (Ubuntu 22.04 ships 3.22). Install a newer one from [Kitware's APT repository](https://apt.kitware.com/) or with `pip install cmake`.
- **The first configure hangs or fails at `srf_engine`** — it is cloning srf-engine from GitHub. Check the network/proxy, or clone it yourself next to this repo (`git clone https://github.com/dooboostore-robotics/srf-engine.git ../srf-engine`) and configure again.
- **`Permission denied` opening `/dev/ttyUSB0` on Linux** — add yourself to the `dialout` group (`sudo usermod -aG dialout $USER`, then log in again) or install the [udev rule](#stable-device-name-udev).
- **No scans, `bad_packets` keeps rising** — wrong port or another program has it open; check the `diagnostics` topic (`srf topic echo diagnostics`).
- **Strange errors after switching compilers or CMake versions** — configure into a new build directory or delete `build/`.
- **The machine slows to a crawl or the compiler gets killed during the build** — with the default Makefile generator, `-j` without a number starts every compile job at once, which is why the build commands here say `-j 4`. Raise the number if you have more cores and RAM (about 1 GB per job), or configure with `-G Ninja`, which picks a sensible number by itself.

## Use it in your srf project

Add the library to your build as in [Getting started › 7](#7-use-it-in-your-project), then create the node:

```cpp
#include "lds03_srf/hardware/lds03_hardware.hpp"
#include "lds03_srf/nodes/lds03_node.hpp"
#include "srf_engine/device/device_manager.hpp"  // context.devices()

lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Hardware>(""));  // "" = /dev/tb3_lidar, else /dev/ttyUSB0
// ...create your other nodes, then run the hardware loops once:
context.devices().start();
```

| Node parameter | Default | Meaning |
|---|---|---|
| `topic` / `frame_id` / `period` | `scan` / `base_scan` / `0.1` s | Scan topic, its frame (both read-only), how often a new ring is picked up |
| `scan_filter.tf` | `false` | Leave out the beams that end on the robot itself: the collision shapes of the URDF (`robot_description`) where TF says they are, and 5 cm around them. For a body that moves (legs, arms). No `scan` goes out before it is known where the body is (`diagnostics` says what it waits for). Changeable at run time |
| `scan_filter.boxes` | `[]` | Leave out what is in these areas of `base_link`: four numbers each, `x_min, x_max, y_min, y_max` (m), one area after the other. Works together with `tf`. Changeable at run time |
| `mount_x` | `0.0` | Lidar x offset from `base_link` [m], for the boxes. Changeable at run time |
| `diagnostics_period` / `data_timeout` | `1.0` / `2.0` s | Health report interval; a scan older than this is "stale" |
| `diagnostics_name` / `hardware_id` | `LDS-03` / `""` (= port) | Name and id in the `diagnostics` status |
| `enable_scan` | `true` | Publish the scan. Changeable at run time; without it collision monitoring stops the robot |

With a filter the beams that are left out are `NaN` in `scan` ("no measurement", [REP 117](https://ros.org/reps/rep-0117.html)): what is behind them is not known, unlike infinity, which says that nothing is there. The scan as it was measured goes out as `<topic>_raw`, and the web viewer draws the points that were left out in yellow.

Run-time changes go through the node's standard parameter services (`<name>/set_parameters`, e.g. from the web viewer's parameter panel). Example for a TurtleBot3 Waffle Pi:

```cpp
#include "lds03_srf/hardware/lds03_hardware.hpp"
#include "lds03_srf/nodes/lds03_node.hpp"

lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Hardware>(""), "lds03",
                           {{"scan_filter.boxes", std::vector<double>{-0.21, 0.075, -0.17, 0.17}}, {"mount_x", 0.060}});
```

The node publishes its health on `diagnostics` once a second: connected, port, scans, bad_packets, scan_age.

`Lds03Node` has states ([lifecycle](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/lifecycle.md)): `active` with the first scan, `inactive` while there is no connection, and `active` again when the data is back. `lds03/change_state` with `deactivate` stops all its topics and keeps the lidar turning, `cleanup` stops the lidar; a node a person deactivated stays off until a person activates it. No app needs to do anything. The node looks every 0.1 s, so the first scan of a connection may not be published.

`Lds03Hardware(port, reverse, baud)`:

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

## Viewer plugins

![LDS-03 panel of the web viewer: status, scan count, bad packets, scan age, and the walls seen by the lidar as red dots](docs/images/lds03-panel.png)

*The web panel with the simulated lidar in a walled room.*

Optional panels for the [srf-viz](https://github.com/dooboostore-robotics/srf-viz) viewers — Qt, terminal and web — showing the lidar's `diagnostics` status (from `Lds03Node`): level and message, **scans, bad packets, scan age**, port; the Qt and web panels also draw a small polar plot of the latest `scan`, and the web plugin draws the scan points on the viewer's 2D / 3D map (the `Laser scan` display and the `Scan` button). "no data" when nothing arrived for 3 s. They only read topics, never the device, so they work from a viewer on another machine.

| Viewer | Library (`viz/`) | Register in the viewer's main | Plugin id |
|---|---|---|---|
| Qt | `lds03_srf::viz_qt` (`viz/qt/lds03_srf_qt_plugin.hpp`) | `lds03_srf::viz::register_qt_plugin(registry);` | `lds03` (dock "LDS-03") |
| Terminal | `lds03_srf::viz_tui` (`viz/tui/lds03_plugin.hpp`) | `registry.add("lds03", [] { return std::make_unique<lds03_srf::viz::Lds03TuiPlugin>(); });` | `lds03` (main menu → "LDS-03 (lidar)" screen) |
| Web | `lds03_srf::viz_web` (`viz/web/lds03_srf_web_plugin.hpp`) | `lds03_srf::viz::register_web_plugin(registry);` | `lds03` (panel "LDS-03") |

Each `register_*_plugin` takes an optional status name — the node's `diagnostics_name`, default `"LDS-03"`. The web plugin is a `srf_viz::web::VizWebPlugin`: its `configure()` adds this repo's `artifacts/viz/web` (holding `lds03_srf.js`, built from `viz/web/front/*.ts`) to the gateway's static folders, and forwards `scan`, so the app needs no copy of the JS.

Each library is built only where its srf-viz target exists (`srf_viz::qt`, `srf_viz::tui`, `srf_viz::web`). The viewer apps are built inside the srf-viz build, which does not add this driver, so an app viewer adds `viz/` itself — adding it more than once is safe:

```cmake
add_subdirectory(<path>/lds03-srf/viz ${CMAKE_CURRENT_BINARY_DIR}/lds03_srf_viz)
target_link_libraries(my_viz_web PRIVATE lds03_srf::viz_web)   # or lds03_srf::viz_qt · lds03_srf::viz_tui
```

This repo's own `CMakeLists.txt` also ends with `add_subdirectory(viz)`, which builds the plugins when srf-viz was added before the driver. Example: srf-examples' `recycling-ws/viz/web`, `default-ws/viz/web` and `default-ws/viz/qt`.

## Simulator

Implement `lds03_srf::LdsBaseHardware` with your simulator's ray caster and hand a reference to the same `Lds03Node` (`Lds03Node node(context, my_sim_lidar);` — borrowed, not owned). The rest of the robot code can't tell the difference.

`simulator/` has such a lidar for [srf-simulator](https://github.com/dooboostore-robotics/srf-simulator): `lds03_srf::simulator::SimulatedLdsHardware` (`lds03_srf/simulator/hardware/simulated_lds_hardware.hpp`), a simulator plugin that reads the robot's `LidarMount`.

```cmake
add_subdirectory(<path>/lds03-srf/simulator ${CMAKE_CURRENT_BINARY_DIR}/lds03_srf_simulator)  # after srf-simulator
target_link_libraries(my_simulator PRIVATE lds03_srf::simulator)
```

| `SimulatedLdsOptions` | Default | Meaning |
|---|---|---|
| `noisy` | `true` | `false`: the true scan, without the effects below |
| `seed` | `42` | Seed of the noise |
| `range_sigma` | `0.003` m | Range noise of each beam (σ) |
| `dropout` | `0.006` | Share of the beams that come back empty |
| `blocked_sectors` | `{}` | Sectors that the robot's body always hides, [from, to] in degrees of the scan frame (the rear of a Waffle Pi: 135–204°) |

## Measured

Not measured yet on a robot: CPU load, the rate reached, the delay from the measurement to `scan`, the accuracy of the ranges against a ruler, the time to come back after an unplug.

## Layout

```
include/lds03_srf/   nodes/lds03_node.hpp  hardware/lds_base_hardware.hpp  hardware/lds03_hardware.hpp  devices/sensor/lds03_sensor.hpp
src/                 nodes/lds03_node.cpp  hardware/lds03_hardware.cpp  devices/sensor/lds03_sensor.cpp
tests/               test_lds03_parser.cpp  test_lds03_node.cpp
udev/                99-tb3-lidar.rules
docs/                architecture.md  messages.md
simulator/                 simulated LDS-03 for srf-simulator — see "Simulator"
viz/                 viewer plugins: core/ (shared) qt/ tui/ web/ tests/ — see "Viewer plugins"
```

## License

MIT — see [LICENSE](LICENSE).

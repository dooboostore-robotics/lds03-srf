English · [한국어](README_KO.md)

# lds03-srf

ROBOTIS **LDS-03** 2D lidar (COIN-D4 module, the TurtleBot3 lidar) driver for [srf](https://github.com/dooboostore-robotics/srf), the ROS 2–style C++ robotics framework.

It ships both layers you need on a robot:

| Layer | Class | What it does |
|---|---|---|
| **Node** | `lds03_srf::Lds03Node` | **The one thing to create.** Starts the lidar, creates the sensor below and registers it with `context.sensors()`; unregisters on destruction. Configured through srf parameters. |
| Device | `lds03_srf::Lds03Device` | Opens the USB2LDS serial port (230400 baud, 10 Hz), starts the motor, parses packets on a reader thread, reconnects on unplug. |
| Device interface | `lds03_srf::LdsDevice` | What the sensor node talks to. Implement it to plug in a simulator stand-in. |
| Packet parser | `lds03_srf::LdsParser` | Pure parser (no serial): bytes in, one 360-beam ring out. Unit-tested. |
| Sensor node | `lds03_srf::Lds03Sensor` | An `srf_engine::sensor::Sensor` that publishes `srf_engine::msgs::LaserScan`. |

## Topics

| Topic (default) | Type | Frame | Rate |
|---|---|---|---|
| `scan` | `LaserScan` (360 beams, 0.05–12 m) | `base_scan` | 10 Hz |

Topic and frame are constructor arguments of `Lds03Sensor`.

## Getting started

Copy the blocks in order. Each one was run as written on macOS and on clean Ubuntu 24.04 and 26.04 machines — no lidar needed.

### 1. Prerequisites

CMake 3.25 or newer, a C++20 compiler, git, zlib and zstd (for srf-engine). The driver itself uses only POSIX serial calls.

**macOS** — the Xcode Command Line Tools (compiler, git, zlib) and [Homebrew](https://brew.sh) for CMake:

```bash
xcode-select --install
brew install cmake zstd
```

**Ubuntu 24.04 / 26.04**:

```bash
sudo apt update && sudo apt install -y build-essential cmake git zlib1g-dev libzstd-dev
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

The driver needs [srf-engine](https://github.com/dooboostore-robotics/srf-engine). If a checkout sits next to this repo (`../srf-engine`, or `-DSRF_ENGINE_DIR=/path`) it is used; otherwise the first configure downloads it from GitHub (`-DSRF_ENGINE_GIT_TAG=main`), so it needs network access. For faster builds add `-G Ninja` (`brew install ninja` / `sudo apt install ninja-build`).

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

This runs `Lds03Node` against an in-memory stand-in lidar (`FakeLds` in [tests/test_lds03_node.cpp](tests/test_lds03_node.cpp)) — the same way a simulator plugs in — and checks that it starts the device, publishes 360-ray `scan` messages, filters the robot body and unregisters on destruction. You should see `[ OK ] lds03_node_registers_publishes_and_unregisters`, `[ OK ] lds03_node_body_filter_from_parameters` and `all tests passed (2 ran)`. On the real robot, plug the LDS-03 in, set up the [udev rule](#stable-device-name-udev) and create the node with `Lds03Device` as shown in [Use it in your srf project](#use-it-in-your-srf-project).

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
git submodule add https://github.com/dooboostore-robotics/lds03-srf.git libs/lds03-srf
```

```cmake
add_subdirectory(libs/srf-engine)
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
#include "lds03_srf/lds03_device.hpp"
#include "lds03_srf/nodes/lds03_node.hpp"

lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Device>(""));  // "" = /dev/tb3_lidar, else /dev/ttyUSB0
// ...create your other nodes, then run the hardware loops once:
context.sensors().start();
```

| Node parameter | Default | Meaning |
|---|---|---|
| `topic` / `frame_id` / `period` | `scan` / `base_scan` / `0.1` s | Scan topic, its frame (both read-only), how often a new ring is picked up |
| `body_filter` | `false` | Drop returns that land on the robot's own body. Changeable at run time |
| `body_box` | `[]` | That body as a box in `base_link`: `[x_min, x_max, y_min, y_max]` m. Changeable at run time |
| `mount_x` | `0.0` | Lidar x offset from `base_link` [m], for the body filter. Changeable at run time |
| `diagnostics_period` / `data_timeout` | `1.0` / `2.0` s | Health report interval; a scan older than this is "stale" |
| `diagnostics_name` / `hardware_id` | `LDS-03` / `""` (= port) | Name and id in the `diagnostics` status |
| `enable_scan` | `true` | Publish the scan. Changeable at run time; without it collision monitoring stops the robot |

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

## Viewer plugins

Optional panels for the [srf-viz](https://github.com/dooboostore-robotics/srf-viz) viewers — Qt, terminal and web — showing the lidar's `diagnostics` status (from `Lds03Node`): level and message, **scans, bad packets, scan age**, port; the Qt and web panels also draw a small polar plot of the latest `scan`, and the web plugin draws the scan points on the viewer's 2D / 3D map (the `Laser scan` display and the `Scan` button). "no data" when nothing arrived for 3 s. They only read topics, never the device, so they work from a viewer on another machine.

| Viewer | Library (`viz/`) | Register in the viewer's main | Plugin id |
|---|---|---|---|
| Qt | `lds03_srf::viz_qt` (`viz/qt/lds03_srf_qt_plugin.hpp`) | `lds03_srf::viz::register_qt_plugin(registry);` | `lds03` (dock "LDS-03") |
| Terminal | `lds03_srf::viz_tui` (`viz/tui/lds03_plugin.hpp`) | `registry.add("lds03", [] { return std::make_unique<lds03_srf::viz::Lds03TuiPlugin>(); });` | `lds03` (main menu → "LDS-03" screen) |
| Web | `lds03_srf::viz_web` (`viz/web/lds03_srf_web_plugin.hpp`) | `lds03_srf::viz::register_web_plugin(registry);` | `lds03` (panel "LDS-03") |

Each `register_*_plugin` takes an optional status name — the node's `diagnostics_name`, default `"LDS-03"`. The web plugin is a `srf_viz::web::VizWebPlugin`: its `configure()` adds this repo's `viz/web/www` (holding `plugins/lds03.js`) to the gateway's static folders, and forwards `scan`, so the app needs no copy of the JS.

Each library is built only where its srf-viz target exists (`srf_viz::qt`, `srf_viz::tui`, `srf_viz::web`). The viewer apps are built inside the srf-viz build, which does not add this driver, so an app viewer adds `viz/` itself — adding it more than once is safe:

```cmake
add_subdirectory(<path>/lds03-srf/viz ${CMAKE_CURRENT_BINARY_DIR}/lds03_srf_viz)
target_link_libraries(my_viz_web PRIVATE lds03_srf::viz_web)   # or lds03_srf::viz_qt · lds03_srf::viz_tui
```

This repo's own `CMakeLists.txt` also ends with `add_subdirectory(viz)`, which builds the plugins when srf-viz was added before the driver. Example: srf-examples' `recycling-ws/viz/web`, `default-ws/viz/web` and `default-ws/viz/qt`.

## Simulator

Implement `lds03_srf::LdsDevice` with your simulator's ray caster and hand a reference to the same `Lds03Node` (`Lds03Node node(context, my_sim_lidar);` — borrowed, not owned). The rest of the robot code can't tell the difference.

## Layout

```
include/lds03_srf/   nodes/lds03_node.hpp  lds_device.hpp  lds03_device.hpp  lds03_sensor.hpp
src/                 nodes/lds03_node.cpp  lds03_device.cpp  lds03_sensor.cpp
tests/               test_lds03_parser.cpp  test_lds03_node.cpp
udev/                99-tb3-lidar.rules
viz/                 viewer plugins: qt/ tui/ web/ (+ web/www/plugins/lds03.js) — see "Viewer plugins"
```

## License

MIT — see [LICENSE](LICENSE).

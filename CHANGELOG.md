# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). No version has been released yet.

## [Unreleased]

### Added

- Every topic can be switched off and on while the node runs (`enable_scan`, `enable_diagnostics`, `enable_rosout`, …; see srf-engine).
- `scan_filter.tf`: the robot's own body is left out of the scan where its URDF and TF say it is, for a body that moves (legs, arms). Needs srf-tf.
- `<topic>_raw`: the scan as it was measured, when there is a filter. The web viewer draws what was left out in yellow, on the maps and in its panel, and counts it.

### Changed

- **Breaking**: the headers are in the folders that all drivers have: `lds_base_hardware.hpp`, `lds03_hardware.hpp` are in `lds03_srf/hardware/`, `lds03_sensor.hpp` is in `lds03_srf/devices/sensor/`. The stand-in of the simulator is in `lds03_srf/simulator/hardware/`. Classes are unchanged.
- The texts of the viewer plugins are in `configs/lang/` (were in `artifacts/lang/`). A plugin gives the folder to the viewer (`add_lang` of srf-viz), so they are read at start and not built in.
- **Breaking**: `body_filter` and `body_box` are `scan_filter.boxes` now: any number of areas, none is off.
- **Breaking**: a beam that the filter leaves out is `NaN` ("no measurement", REP 117) and no longer infinity: a costmap took it for free space and forgot what stands behind.
- Qt: the switch Scan above the 2D and 3D views comes from this plugin, as in the web.
- `Lds03Node` is a `LifecycleNode` (srf-engine): active with the first scan, inactive while there is no connection, and it can be switched off with `lds03/change_state`. It starts by itself as before.
- The sensor is a `srf_engine::device::Sensor` and registers with `context.devices()` (was `context.sensors()`).
- **Breaking**: one pattern for the names of all drivers: `LdsDevice` → `LdsBaseHardware`, `Lds03Device` → `Lds03Hardware`, `SimulatedLds` → `SimulatedLdsHardware`, and their files likewise (`..._hardware`, `..._sensor`); the folder `sim/` is `simulator/` (`lds03_srf/simulator/`, target `lds03_srf::simulator`, namespace `simulator`).
- The web plugin is written in TypeScript with SWC (`viz/web/front/*.ts`) and built into one file, `artifacts/viz/web/lds03_srf.js`, served as `/lds03_srf.js` (was `/plugins/lds03.js`). It looks and works as before, and needs a srf-viz that serves `/swc.js`.
- The texts of the viewer plugins are in `artifacts/lang/`, one file per language, and shown in the language of the viewer (see "Texts in other languages" of srf-engine).
- Name remapping (`Context::Options::remappings` of srf-engine) also covers the topics the sensor publishes (`scan`).
- The node header ends in `_node` like its class: `lds03_srf/nodes/lds03.hpp` → `lds03_srf/nodes/lds03_node.hpp` (`Lds03Node` unchanged).
- The web plugin draws the laser scan on the viewer's 2D / 3D map and relays `scan` (moved from the srf-viz core).
- Follows the renamed engine and viewer libraries: `srf_engine::` / `srf_engine::srf_engine`, viewer plugins on `srf_viz::qt`, `srf_viz::tui` and `srf_viz::web` (ROS-style: repo name = include folder = namespace = CMake target). Wire, topic, service and action names are unchanged.

### Added

- One-step build: when srf-engine is not next to the repo, CMake fetches it from GitHub (`SRF_ENGINE_GIT_TAG`, default `main`); README "Quick start" and FetchContent usage.
- Viewer plugins for srf-viz (`viz/`): Qt `lds03_srf::viz_qt`, terminal `lds03_srf::viz_tui` and web `lds03_srf::viz_web` (`plugins/lds03.js`) — the driver's diagnostics status at a glance; built only where the srf-viz targets exist.
- Body filter moved from the device to the sensor layer and made configurable: node parameters `body_filter`, `body_box`, `mount_x` (changeable at run time); off by default — the robot-specific box now comes from the app.
- `Lds03Node` publishes its health on `diagnostics`.

- `lds03_srf::Lds03Node`: one node that starts the lidar and registers its scan sensor with `context.sensors()`, configured through srf parameters.
- Device: `Lds03Device` (USB2LDS serial port, motor start, reader thread, reconnect on unplug) behind the `LdsDevice` interface, so a simulator stand-in can be plugged in.
- `LdsParser`: pure packet parser, bytes in, one 360-beam ring out.
- `Lds03Sensor`: sensor node that publishes `srf::msgs::LaserScan`.
- udev rule for the adapter.
- Tests (`lds03_srf_tests`): parser (including reverse direction) and node.

[English](README.md) · 한국어

# lds03-srf

**둘레의 벽을 1초에 열 번 본다.** TurtleBot3의 라이다 ROBOTIS LDS-03의 드라이버다. `scan`을 publish한다. [소개 페이지](https://dooboostore-robotics.github.io/package/lds03-srf).

![거리 원 위에 벽이 붉은 점으로 보이는 라이다 패널](docs/images/front/hero.jpg)

*웹 뷰어로 본 라이다 한 바퀴. 붉은 점이 벽이다. 시뮬레이션.*

| 노드 하나 | 로봇 몸은 뺀다 | 케이블이 빠져도 |
|---|---|---|
| `Lds03Node`만 만들면 모터를 돌리고, 한 바퀴에 거리 360개를 publish한다. | 로봇 자기 몸에 가린 방향을 걸러 낼 수 있다. | 라이다가 돌아오면 스스로 다시 붙는다. |

## 해 보기: 라이다 없이

시험 프로그램이 라이다 자리에 대역을 넣고 진짜 노드를 돌린다:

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

먼저 깔 것은 [시작하기](#시작하기)에 있다. 진짜 라이다가 있으면 [srf 프로젝트에서 사용하기](#srf-프로젝트에서-사용하기)로 간다.

## 무엇이 들어 있나

ROS 2 스타일의 C++ 로보틱스 프레임워크 [srf](https://github.com/dooboostore-robotics/srf) 용 ROBOTIS **LDS-03** 2D 라이다 (COIN-D4 모듈, TurtleBot3 라이다) 드라이버다.

로봇에서 필요한 두 계층을 모두 담고 있다:

| 계층 | 클래스 | 하는 일 |
|---|---|---|
| **노드** | `lds03_srf::Lds03Node` | **직접 만드는 건 이것 하나뿐이다.** 라이다를 시작하고, 아래의 센서를 만들어 `context.devices()` 에 등록하며, 소멸될 때 등록을 해제한다. srf 파라미터로 설정한다. |
| 장치 | `lds03_srf::Lds03Hardware` | USB2LDS 시리얼 포트를 열고 (230400 baud, 10 Hz), 모터를 돌리고, 읽기 스레드에서 패킷을 파싱하며, 케이블이 빠지면 다시 연결한다. |
| 장치 인터페이스 | `lds03_srf::LdsBaseHardware` | 센서 노드가 대화하는 상대다. 이걸 구현하면 시뮬레이터 대역을 끼울 수 있다. |
| 패킷 파서 | `lds03_srf::LdsParser` | 순수 파서 (시리얼 없음): 바이트를 넣으면 360 빔 한 바퀴가 나온다. 단위 테스트가 있다. |
| 센서 노드 | `lds03_srf::Lds03Sensor` | `srf_engine::msgs::LaserScan` 을 내는 `srf_engine::device::Sensor`. |

## 흐름

```mermaid
flowchart LR
    C["LDS-03<br/>USB 시리얼"] --> D["Lds03Hardware<br/>한 바퀴 360 빔"]
    S["시뮬레이터"] -.-> N
    D --> N["Lds03Node<br/>몸 빼기"]
    N -->|scan| M["SLAM<br/>충돌 감시"]
    N -->|scan| V["뷰어"]
    N -->|diagnostics| V
```

짜임 · 스레드 · 한 바퀴의 길 · 케이블이 빠졌을 때: [architecture](docs/architecture_KO.md). 시리얼 패킷의 바이트: [messages](docs/messages_KO.md).

## 토픽

| 토픽 (기본값) | 타입 | 프레임 | 주기 |
|---|---|---|---|
| `scan` | `LaserScan` (360 빔, 0.05–12 m) | `base_scan` | 10 Hz |
| `diagnostics` | `DiagnosticArray` | — | 1 Hz: 연결, 포트, scan 수, 잘못된 패킷 수, scan 경과 시간 |

토픽과 프레임은 노드 파라미터 `topic` 과 `frame_id` 이다. scan 의 시각은 드라이버에서 가져온 때이고, 빔마다 잰 때가 아니다. 세기 (intensity) 는 내지 않는다.

## 시작하기

블록을 순서대로 복사해 실행한다. 각 블록은 macOS 와 깨끗한 Ubuntu 24.04, 26.04 머신에서 적힌 그대로 실행해 확인했다 — 라이다는 없어도 된다.

### 1. 준비물

CMake 3.25 이상, C++20 컴파일러, git, zlib · zstd · libsodium (srf-engine 용). 드라이버 자체는 POSIX 시리얼 호출만 쓴다.

**macOS** — Xcode Command Line Tools (컴파일러, git, zlib) 와 CMake 용 [Homebrew](https://brew.sh):

```bash
xcode-select --install
brew install cmake zstd libsodium
```

**Ubuntu 24.04 / 26.04**:

```bash
sudo apt update && sudo apt install -y build-essential cmake git zlib1g-dev libzstd-dev libsodium-dev
```

macOS 에서는 Apple Clang 21 (Xcode 27) + CMake 3.28, Ubuntu 24.04 에서는 GCC 13 + CMake 3.28, Ubuntu 26.04 에서는 GCC 15 + CMake 4.2 로 테스트했다.

### 2. 소스 받기

```bash
git clone https://github.com/dooboostore-robotics/lds03-srf.git && cd lds03-srf
```

### 3. 구성 (configure)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

이 드라이버는 [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 과 [srf-tf](https://github.com/dooboostore-robotics/srf-tf) 가 필요하다. 이 저장소 옆에 체크아웃이 있으면 (`../srf-engine` · `../srf-tf`, 또는 `-DSRF_ENGINE_DIR=/path` · `-DSRF_TF_DIR=/path`) 그걸 쓰고, 없으면 첫 configure 때 GitHub 에서 받아오므로 (`-DSRF_ENGINE_GIT_TAG=main`) 네트워크 연결이 필요하다. 빌드를 빠르게 하려면 `-G Ninja` 를 붙인다 (`brew install ninja` / `sudo apt install ninja-build`).

### 4. 빌드

```bash
cmake --build build -j 4
```

### 5. 테스트

```bash
ctest --test-dir build --output-on-failure
```

`100% tests passed, 0 tests failed out of 1` 이 나와야 한다 (`lds03_srf_tests`: 패킷 파서, 체크섬, 각도 매핑, 노드).

### 6. 실행해 보기

```bash
SRF_TEST_FILTER=lds03_node ./build/lds03_srf_tests
```

`Lds03Node` 를 메모리 안의 가짜 라이다 ([tests/test_lds03_node.cpp](tests/test_lds03_node.cpp) 의 `FakeLds`)에 연결해 돌린다 — 시뮬레이터가 끼워지는 방식과 같다. 그리고 장치를 시작하는지, 360 레이 `scan` 메시지를 내는지, 로봇 몸체를 걸러내는지, 도는 동안 주기가 바뀌고 scan 이 꺼지는지, 소멸될 때 등록을 해제하는지 확인한다. `[ OK ] lds03_node_…` 일곱 줄과 `all tests passed (7 ran)` 이 나와야 한다. 실제 로봇에서는 LDS-03 을 꽂고, [udev 규칙](#고정-장치-이름-udev)을 설정한 뒤, [srf 프로젝트에서 사용하기](#srf-프로젝트에서-사용하기)에 나온 대로 `Lds03Hardware` 로 노드를 만든다.

### 7. 내 프로젝트에서 사용하기

CMake FetchContent 를 쓰면 손으로 clone 할 것이 없다 (프로젝트에 이미 `srf_engine::srf_engine` 이 없으면 srf-engine 도 함께 받아온다):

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

또는 `libs/` 아래 git submodule 로 넣을 수도 있다 ([srf-examples](https://github.com/dooboostore-robotics/srf-examples) 가 쓰는 방식). engine 을 먼저 넣는다:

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

`GIT_TAG main` 은 최신 커밋을 따라간다. 재현 가능한 빌드가 필요하면 커밋 해시로 고정한다. 노드를 만드는 코드는 다음 섹션에 있다.

### 8. 문제 해결

- **`CMake 3.25 or higher is required`** — CMake 가 너무 오래됐다 (Ubuntu 22.04 기본은 3.22). [Kitware APT 저장소](https://apt.kitware.com/)나 `pip install cmake` 로 새 버전을 설치한다.
- **첫 configure 가 `srf_engine` 에서 멈추거나 실패함** — GitHub 에서 srf-engine 을 clone 하는 중이다. 네트워크/프록시를 확인하거나, 이 저장소 옆에 직접 clone 한 뒤 (`git clone https://github.com/dooboostore-robotics/srf-engine.git ../srf-engine`) 다시 configure 한다.
- **Linux 에서 `/dev/ttyUSB0` 을 열 때 `Permission denied`** — 자신을 `dialout` 그룹에 추가하거나 (`sudo usermod -aG dialout $USER` 후 다시 로그인) [udev 규칙](#고정-장치-이름-udev)을 설치한다.
- **scan 이 안 나오고 `bad_packets` 가 계속 오름** — 포트가 틀렸거나 다른 프로그램이 포트를 열고 있다. `diagnostics` 토픽을 확인한다 (`srf topic echo diagnostics`).
- **컴파일러나 CMake 버전을 바꾼 뒤 이상한 오류가 남** — 새 빌드 디렉터리로 configure 하거나 `build/` 를 지운다.
- **빌드 중 머신이 극도로 느려지거나 컴파일러가 강제 종료됨** — 기본 Makefile 생성기에서 숫자 없이 `-j` 를 쓰면 모든 컴파일 작업을 한꺼번에 시작한다. 그래서 여기 빌드 명령은 `-j 4` 로 적혀 있다. 코어와 RAM 이 더 많으면 숫자를 올리거나 (작업당 약 1 GB), 알아서 적당한 수를 고르는 `-G Ninja` 로 configure 한다.

## srf 프로젝트에서 사용하기

[시작하기 › 7](#7-내-프로젝트에서-사용하기) 처럼 라이브러리를 빌드에 추가한 뒤 노드를 만든다:

```cpp
#include "lds03_srf/hardware/lds03_hardware.hpp"
#include "lds03_srf/nodes/lds03_node.hpp"
#include "srf_engine/device/device_manager.hpp"  // context.devices()

lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Hardware>(""));  // "" = /dev/tb3_lidar, 없으면 /dev/ttyUSB0
// ...다른 node 들을 만든 뒤, 하드웨어 루프를 한 번 시작:
context.devices().start();
```

| 노드 파라미터 | 기본값 | 의미 |
|---|---|---|
| `topic` / `frame_id` / `period` | `scan` / `base_scan` / `0.1` s | scan 토픽, 그 프레임 (둘 다 읽기 전용), 새 한 바퀴를 가져오는 간격 |
| `scan_filter.tf` | `false` | 로봇 자기 몸에 맞은 빔을 뺀다: URDF (`robot_description`) 의 충돌 모양을 TF 가 말하는 자리에 놓고, 그 둘레 5 cm 까지. 움직이는 몸 (다리, 팔) 에 쓴다. 몸이 어디 있는지 알기 전에는 `scan` 을 내지 않는다 (`diagnostics` 가 까닭을 말한다). 실행 중 변경 가능 |
| `scan_filter.boxes` | `[]` | `base_link` 의 이 영역들에 든 빔을 뺀다. 하나에 수 네 개 `x_min, x_max, y_min, y_max` (m), 여러 개를 이어 적는다. `tf` 와 같이 써도 된다. 실행 중 변경 가능 |
| `mount_x` | `0.0` | `boxes` 용, `base_link` 에서 라이다까지의 x 오프셋 [m]. 실행 중 변경 가능 |
| `diagnostics_period` / `data_timeout` | `1.0` / `2.0` s | 상태 보고 간격. 이보다 오래된 scan 은 "stale" |
| `diagnostics_name` / `hardware_id` | `LDS-03` / `""` (= 포트) | `diagnostics` 상태에 쓰이는 이름과 id |
| `enable_scan` | `true` | scan 을 낸다. 실행 중에 바꿀 수 있다. 끄면 충돌 감시가 로봇을 세운다 |

필터가 있으면 뺀 빔은 `scan` 에서 `NaN` ("재지 못했다", [REP 117](https://ros.org/reps/rep-0117.html)) 이다. 무한대 ("그쪽에는 아무것도 없다") 와 달리, 그 뒤에 무엇이 있는지 모른다는 뜻이다. 잰 그대로의 스캔은 `<topic>_raw` 로 나가고, 웹 뷰어는 뺀 점을 노란색으로 그린다.

실행 중 변경은 노드의 표준 파라미터 서비스(`<name>/set_parameters`, 예를 들어 웹 뷰어의 파라미터 패널)로 한다. TurtleBot3 Waffle Pi 예시:

```cpp
#include "lds03_srf/hardware/lds03_hardware.hpp"
#include "lds03_srf/nodes/lds03_node.hpp"

lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Hardware>(""), "lds03",
                           {{"scan_filter.boxes", std::vector<double>{-0.21, 0.075, -0.17, 0.17}}, {"mount_x", 0.060}});
```

노드는 자기 상태를 1초마다 `diagnostics` 로 낸다: connected, port, scans, bad_packets, scan_age.

`Lds03Node` 에는 상태가 있다 ([lifecycle](https://github.com/dooboostore-robotics/srf-engine/blob/main/docs/lifecycle_KO.md)): 스캔이 처음 오면 `active`, 연결이 없는 동안 `inactive`, 다시 오면 다시 `active` 다. `lds03/change_state` 에 `deactivate` 를 주면 라이다가 도는 채 토픽을 모두 멈추고, `cleanup` 은 라이다를 멈춘다. 사람이 끈 노드는 사람이 켤 때까지 꺼져 있다. 앱이 할 일은 없다. 노드는 0.1 초마다 보므로 연결된 뒤의 첫 스캔은 나가지 않을 수 있다.

`Lds03Hardware(port, reverse, baud)`:

| 인자 | 기본값 | 의미 |
|---|---|---|
| `port` | — | 시리얼 포트. 비우면 `/dev/tb3_lidar`, 그다음 `/dev/ttyUSB0` 을 고른다. |
| `reverse` | `true` | LDS-03 은 시계 방향으로 돈다. `true` 면 ROS 의 반시계 방향 규약으로 뒤집는다. |
| `baud` | `230400` | |

## 고정 장치 이름 (udev)

```bash
sudo cp udev/99-tb3-lidar.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger   # → /dev/tb3_lidar
```

## 뷰어 플러그인

![웹 뷰어의 LDS-03 패널: 상태 · 스캔 수 · 잘못된 패킷 · 스캔 나이, 라이다가 본 벽 (빨간 점)](docs/images/lds03-panel.png)

*벽이 있는 방에서 시뮬레이션 라이다를 보는 웹 패널.*

[srf-viz](https://github.com/dooboostore-robotics/srf-viz) 뷰어(Qt, 터미널, 웹)용 선택 패널로, `Lds03Node` 가 내는 라이다의 `diagnostics` 상태를 보여 준다: 레벨과 메시지, **scan 수, 잘못된 패킷 수, scan 경과 시간**, 포트. Qt 와 웹 패널은 최신 `scan` 을 작은 극좌표 그래프로도 그리고, 웹 플러그인은 뷰어의 2D / 3D 지도 위에도 scan 점을 그린다 (`Laser scan` 표시 · `Scan` 버튼). 3초 동안 아무것도 오지 않으면 "no data" 로 표시한다. 패널은 토픽만 읽고 장치에는 손대지 않으므로, 다른 머신의 뷰어에서도 동작한다.

| 뷰어 | 라이브러리 (`viz/`) | 뷰어 main 에서 등록 | Plugin id |
|---|---|---|---|
| Qt | `lds03_srf::viz_qt` (`viz/qt/lds03_srf_qt_plugin.hpp`) | `lds03_srf::viz::register_qt_plugin(registry);` | `lds03` (dock "LDS-03") |
| 터미널 | `lds03_srf::viz_tui` (`viz/tui/lds03_plugin.hpp`) | `registry.add("lds03", [] { return std::make_unique<lds03_srf::viz::Lds03TuiPlugin>(); });` | `lds03` (메인 메뉴 → "LDS-03 (라이다)" 화면) |
| 웹 | `lds03_srf::viz_web` (`viz/web/lds03_srf_web_plugin.hpp`) | `lds03_srf::viz::register_web_plugin(registry);` | `lds03` (panel "LDS-03") |

각 `register_*_plugin` 은 상태 이름을 선택 인자로 받는다 — 노드의 `diagnostics_name` 이며 기본값은 `"LDS-03"` 이다. 웹 플러그인은 `srf_viz::web::VizWebPlugin` 이다: `configure()` 가 이 저장소의 `artifacts/viz/web` (`viz/web/front/*.ts` 로 지은 `lds03_srf.js` 가 들어 있음)를 gateway 의 정적 폴더에 추가하고 `scan` 을 전달하므로, 앱에 JS 를 복사할 필요가 없다.

각 라이브러리는 해당 srf-viz target (`srf_viz::qt`, `srf_viz::tui`, `srf_viz::web`)이 있을 때만 빌드된다. 뷰어 앱은 srf-viz 빌드 안에서 빌드되는데 srf-viz 는 이 드라이버를 추가하지 않으므로, 앱 뷰어가 직접 `viz/` 를 추가한다 — 여러 번 추가해도 안전하다:

```cmake
add_subdirectory(<path>/lds03-srf/viz ${CMAKE_CURRENT_BINARY_DIR}/lds03_srf_viz)
target_link_libraries(my_viz_web PRIVATE lds03_srf::viz_web)   # 또는 lds03_srf::viz_qt · lds03_srf::viz_tui
```

이 저장소의 `CMakeLists.txt` 도 마지막에 `add_subdirectory(viz)` 가 있어서, srf-viz 가 드라이버보다 먼저 추가돼 있으면 플러그인을 빌드한다. 예: srf-examples 의 `recycling-ws/viz/web`, `default-ws/viz/web`, `default-ws/viz/qt`.

## 시뮬레이터

시뮬레이터의 ray caster 로 `lds03_srf::LdsBaseHardware` 를 구현하고, 그 참조를 같은 `Lds03Node` 에 넘긴다 (`Lds03Node node(context, my_sim_lidar);` — 빌려 쓰는 것이지 소유하지 않음). 나머지 로봇 코드는 차이를 알 수 없다.

`simulator/` 에 [srf-simulator](https://github.com/dooboostore-robotics/srf-simulator) 용으로 그런 라이다가 있다: `lds03_srf::simulator::SimulatedLdsHardware` (`lds03_srf/simulator/hardware/simulated_lds_hardware.hpp`), 로봇의 `LidarMount` 를 읽는 시뮬레이터 플러그인이다.

```cmake
add_subdirectory(<path>/lds03-srf/simulator ${CMAKE_CURRENT_BINARY_DIR}/lds03_srf_simulator)  # srf-simulator 뒤에
target_link_libraries(my_simulator PRIVATE lds03_srf::simulator)
```

| `SimulatedLdsOptions` | 기본값 | 의미 |
|---|---|---|
| `noisy` | `true` | `false`: 아래 넷 없이 참값 그대로 |
| `seed` | `42` | 잡음의 씨앗 |
| `range_sigma` | `0.003` m | 빔마다의 거리 잡음 (σ) |
| `dropout` | `0.006` | 빔이 비는 비율 |
| `blocked_sectors` | `{}` | 로봇 몸체에 늘 가리는 구간 [부터, 까지], `scan` 프레임의 도 (Waffle Pi 뒤쪽은 135–204°) |

## 잰 값

로봇에서 아직 재지 않았다: CPU, 실제로 나오는 주기, 측정부터 `scan` 까지의 늦음, 자와 견준 거리의 정확도, 뽑았다 꽂은 뒤 돌아오는 시간.

## 디렉터리 구조

```
include/lds03_srf/   nodes/lds03_node.hpp  hardware/lds_base_hardware.hpp  hardware/lds03_hardware.hpp  devices/sensor/lds03_sensor.hpp
src/                 nodes/lds03_node.cpp  hardware/lds03_hardware.cpp  devices/sensor/lds03_sensor.cpp
tests/               test_lds03_parser.cpp  test_lds03_node.cpp
udev/                99-tb3-lidar.rules
docs/                architecture.md  messages.md
simulator/                 srf-simulator 용 시뮬 LDS-03 — "시뮬레이터" 참고
viz/                 viewer plugins: core/ (공통) qt/ tui/ web/ tests/ — see "Viewer plugins"
```

## 라이선스

MIT — [LICENSE](LICENSE) 참고.

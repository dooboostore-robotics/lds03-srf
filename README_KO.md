[English](README.md) · 한국어

# lds03-srf

ROS 2 스타일의 C++ 로보틱스 프레임워크 [srf](https://github.com/dooboostore-robotics/srf) 용 ROBOTIS **LDS-03** 2D 라이다 (COIN-D4 모듈, TurtleBot3 라이다) 드라이버입니다.

로봇에서 필요한 두 계층을 모두 담고 있습니다:

| 계층 | 클래스 | 하는 일 |
|---|---|---|
| **Node** | `lds03_srf::Lds03Node` | **직접 만드는 건 이것 하나뿐입니다.** 라이다를 시작하고, 아래의 sensor 를 만들어 `context.sensors()` 에 등록하며, 소멸될 때 등록을 해제합니다. srf parameter 로 설정합니다. |
| Device | `lds03_srf::Lds03Device` | USB2LDS 시리얼 포트를 열고 (230400 baud, 10 Hz), 모터를 돌리고, 읽기 스레드에서 패킷을 파싱하며, 케이블이 빠지면 다시 연결합니다. |
| Device interface | `lds03_srf::LdsDevice` | sensor node 가 대화하는 상대입니다. 이걸 구현하면 시뮬레이터 대역을 끼울 수 있습니다. |
| 패킷 파서 | `lds03_srf::LdsParser` | 순수 파서 (시리얼 없음): 바이트를 넣으면 360 빔 한 바퀴가 나옵니다. 단위 테스트가 있습니다. |
| Sensor node | `lds03_srf::Lds03Sensor` | `srf_engine::msgs::LaserScan` 을 publish 하는 `srf_engine::sensor::Sensor`. |

## Topic

| Topic (기본값) | 타입 | Frame | 주기 |
|---|---|---|---|
| `scan` | `LaserScan` (360 빔, 0.05–12 m) | `base_scan` | 10 Hz |

topic 과 frame 은 `Lds03Sensor` 생성자 인자입니다.

## 시작하기

블록을 순서대로 복사해 실행하세요. 각 블록은 macOS 와 깨끗한 Ubuntu 24.04, 26.04 머신에서 적힌 그대로 실행해 확인했습니다 — 라이다는 없어도 됩니다.

### 1. 준비물

CMake 3.25 이상, C++20 컴파일러, git, zlib · zstd (srf-engine 용). 드라이버 자체는 POSIX 시리얼 호출만 씁니다.

**macOS** — Xcode Command Line Tools (컴파일러, git, zlib) 와 CMake 용 [Homebrew](https://brew.sh):

```bash
xcode-select --install
brew install cmake zstd
```

**Ubuntu 24.04 / 26.04**:

```bash
sudo apt update && sudo apt install -y build-essential cmake git zlib1g-dev libzstd-dev
```

macOS 에서는 Apple Clang 21 (Xcode 27) + CMake 3.28, Ubuntu 24.04 에서는 GCC 13 + CMake 3.28, Ubuntu 26.04 에서는 GCC 15 + CMake 4.2 로 테스트했습니다.

### 2. 소스 받기

```bash
git clone https://github.com/dooboostore-robotics/lds03-srf.git && cd lds03-srf
```

### 3. 구성 (configure)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

이 드라이버는 [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 이 필요합니다. 이 저장소 옆에 체크아웃이 있으면 (`../srf-engine`, 또는 `-DSRF_ENGINE_DIR=/path`) 그걸 쓰고, 없으면 첫 configure 때 GitHub 에서 받아오므로 (`-DSRF_ENGINE_GIT_TAG=main`) 네트워크 연결이 필요합니다. 빌드를 빠르게 하려면 `-G Ninja` 를 붙이세요 (`brew install ninja` / `sudo apt install ninja-build`).

### 4. 빌드

```bash
cmake --build build -j 4
```

### 5. 테스트

```bash
ctest --test-dir build --output-on-failure
```

`100% tests passed, 0 tests failed out of 1` 이 나와야 합니다 (`lds03_srf_tests`: 패킷 파서, 체크섬, 각도 매핑, node).

### 6. 실행해 보기

```bash
SRF_TEST_FILTER=lds03_node ./build/lds03_srf_tests
```

`Lds03Node` 를 메모리 안의 가짜 라이다 ([tests/test_lds03_node.cpp](tests/test_lds03_node.cpp) 의 `FakeLds`)에 연결해 돌립니다 — 시뮬레이터가 끼워지는 방식과 같습니다. 그리고 장치를 시작하는지, 360 레이 `scan` 메시지를 publish 하는지, 로봇 몸체를 걸러내는지, 소멸될 때 등록을 해제하는지 확인합니다. `[ OK ] lds03_node_registers_publishes_and_unregisters`, `[ OK ] lds03_node_body_filter_from_parameters`, `all tests passed (2 ran)` 이 나와야 합니다. 실제 로봇에서는 LDS-03 을 꽂고, [udev 규칙](#고정-장치-이름-udev)을 설정한 뒤, [srf 프로젝트에서 사용하기](#srf-프로젝트에서-사용하기)에 나온 대로 `Lds03Device` 로 node 를 만드세요.

### 7. 내 프로젝트에서 사용하기

CMake FetchContent 를 쓰면 손으로 clone 할 것이 없습니다 (프로젝트에 이미 `srf_engine::srf_engine` 이 없으면 srf-engine 도 함께 받아옵니다):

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

또는 `libs/` 아래 git submodule 로 넣을 수도 있습니다 ([srf-examples](https://github.com/dooboostore-robotics/srf-examples) 가 쓰는 방식). engine 을 먼저 넣으세요:

```bash
git submodule add https://github.com/dooboostore-robotics/srf-engine.git libs/srf-engine
git submodule add https://github.com/dooboostore-robotics/lds03-srf.git libs/lds03-srf
```

```cmake
add_subdirectory(libs/srf-engine)
add_subdirectory(libs/lds03-srf)
target_link_libraries(my_robot PRIVATE lds03_srf::lds03_srf)
```

`GIT_TAG main` 은 최신 커밋을 따라갑니다. 재현 가능한 빌드가 필요하면 커밋 해시로 고정하세요. node 를 만드는 코드는 다음 섹션에 있습니다.

### 8. 문제 해결

- **`CMake 3.25 or higher is required`** — CMake 가 너무 오래됐습니다 (Ubuntu 22.04 기본은 3.22). [Kitware APT 저장소](https://apt.kitware.com/)나 `pip install cmake` 로 새 버전을 설치하세요.
- **첫 configure 가 `srf_engine` 에서 멈추거나 실패함** — GitHub 에서 srf-engine 을 clone 하는 중입니다. 네트워크/프록시를 확인하거나, 이 저장소 옆에 직접 clone 한 뒤 (`git clone https://github.com/dooboostore-robotics/srf-engine.git ../srf-engine`) 다시 configure 하세요.
- **Linux 에서 `/dev/ttyUSB0` 을 열 때 `Permission denied`** — 자신을 `dialout` 그룹에 추가하거나 (`sudo usermod -aG dialout $USER` 후 다시 로그인) [udev 규칙](#고정-장치-이름-udev)을 설치하세요.
- **scan 이 안 나오고 `bad_packets` 가 계속 오름** — 포트가 틀렸거나 다른 프로그램이 포트를 열고 있습니다. `diagnostics` topic 을 확인하세요 (`srf topic echo diagnostics`).
- **컴파일러나 CMake 버전을 바꾼 뒤 이상한 오류가 남** — 새 빌드 디렉터리로 configure 하거나 `build/` 를 지우세요.
- **빌드 중 머신이 극도로 느려지거나 컴파일러가 강제 종료됨** — 기본 Makefile 생성기에서 숫자 없이 `-j` 를 쓰면 모든 컴파일 작업을 한꺼번에 시작합니다. 그래서 여기 빌드 명령은 `-j 4` 로 적혀 있습니다. 코어와 RAM 이 더 많으면 숫자를 올리거나 (작업당 약 1 GB), 알아서 적당한 수를 고르는 `-G Ninja` 로 configure 하세요.

## srf 프로젝트에서 사용하기

[시작하기 › 7](#7-내-프로젝트에서-사용하기) 처럼 라이브러리를 빌드에 추가한 뒤 node 를 만듭니다:

```cpp
#include "lds03_srf/lds03_device.hpp"
#include "lds03_srf/nodes/lds03_node.hpp"

lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Device>(""));  // "" = /dev/tb3_lidar, 없으면 /dev/ttyUSB0
// ...다른 node 들을 만든 뒤, 하드웨어 루프를 한 번 시작:
context.sensors().start();
```

| Node parameter | 기본값 | 의미 |
|---|---|---|
| `topic` / `frame_id` / `period` | `scan` / `base_scan` / `0.1` s | scan topic, 그 frame (둘 다 읽기 전용), 새 한 바퀴를 가져오는 간격 |
| `body_filter` | `false` | 로봇 자기 몸체에 맞은 측정값을 버림. 실행 중 변경 가능 |
| `body_box` | `[]` | `base_link` 기준 몸체 박스: `[x_min, x_max, y_min, y_max]` m. 실행 중 변경 가능 |
| `mount_x` | `0.0` | body filter 용, `base_link` 에서 라이다까지의 x 오프셋 [m]. 실행 중 변경 가능 |
| `diagnostics_period` / `data_timeout` | `1.0` / `2.0` s | 상태 보고 간격. 이보다 오래된 scan 은 "stale" |
| `diagnostics_name` / `hardware_id` | `LDS-03` / `""` (= 포트) | `diagnostics` 상태에 쓰이는 이름과 id |
| `enable_scan` | `true` | scan 을 낸다. 실행 중에 바꿀 수 있다. 끄면 충돌 감시가 로봇을 세운다 |

실행 중 변경은 node 의 표준 parameter service(`<name>/set_parameters`, 예를 들어 웹 뷰어의 parameter 패널)로 합니다. TurtleBot3 Waffle Pi 예시:

```cpp
lds03_srf::Lds03Node lidar(context, std::make_unique<lds03_srf::Lds03Device>(""), "lds03",
                           {{"body_filter", true}, {"body_box", std::vector<double>{-0.21, 0.075, -0.17, 0.17}}, {"mount_x", 0.060}});
```

node 는 자기 상태를 1초마다 `diagnostics` 로 publish 합니다: connected, port, scans, bad_packets, scan_age.

`Lds03Device(port, reverse, baud)`:

| 인자 | 기본값 | 의미 |
|---|---|---|
| `port` | — | 시리얼 포트. 비우면 `/dev/tb3_lidar`, 그다음 `/dev/ttyUSB0` 을 고릅니다. |
| `reverse` | `true` | LDS-03 은 시계 방향으로 돕니다. `true` 면 ROS 의 반시계 방향 규약으로 뒤집습니다. |
| `baud` | `230400` | |

## 고정 장치 이름 (udev)

```bash
sudo cp udev/99-tb3-lidar.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger   # → /dev/tb3_lidar
```

## 뷰어 플러그인

[srf-viz](https://github.com/dooboostore-robotics/srf-viz) 뷰어(Qt, 터미널, 웹)용 선택 패널로, `Lds03Node` 가 내는 라이다의 `diagnostics` 상태를 보여 줍니다: 레벨과 메시지, **scan 수, 잘못된 패킷 수, scan 경과 시간**, 포트. Qt 와 웹 패널은 최신 `scan` 을 작은 극좌표 그래프로도 그리고, 웹 플러그인은 뷰어의 2D / 3D 지도 위에도 scan 점을 그립니다 (`Laser scan` 표시 · `Scan` 버튼). 3초 동안 아무것도 오지 않으면 "no data" 로 표시합니다. 패널은 topic 만 읽고 장치에는 손대지 않으므로, 다른 머신의 뷰어에서도 동작합니다.

| 뷰어 | 라이브러리 (`viz/`) | 뷰어 main 에서 등록 | Plugin id |
|---|---|---|---|
| Qt | `lds03_srf::viz_qt` (`viz/qt/lds03_srf_qt_plugin.hpp`) | `lds03_srf::viz::register_qt_plugin(registry);` | `lds03` (dock "LDS-03") |
| 터미널 | `lds03_srf::viz_tui` (`viz/tui/lds03_plugin.hpp`) | `registry.add("lds03", [] { return std::make_unique<lds03_srf::viz::Lds03TuiPlugin>(); });` | `lds03` (메인 메뉴 → "LDS-03" 화면) |
| 웹 | `lds03_srf::viz_web` (`viz/web/lds03_srf_web_plugin.hpp`) | `lds03_srf::viz::register_web_plugin(registry);` | `lds03` (panel "LDS-03") |

각 `register_*_plugin` 은 상태 이름을 선택 인자로 받습니다 — node 의 `diagnostics_name` 이며 기본값은 `"LDS-03"` 입니다. 웹 플러그인은 `srf_viz::web::VizWebPlugin` 입니다: `configure()` 가 이 저장소의 `viz/web/www` (`plugins/lds03.js` 가 들어 있음)를 gateway 의 정적 폴더에 추가하고 `scan` 을 전달하므로, 앱에 JS 를 복사할 필요가 없습니다.

각 라이브러리는 해당 srf-viz target (`srf_viz::qt`, `srf_viz::tui`, `srf_viz::web`)이 있을 때만 빌드됩니다. 뷰어 앱은 srf-viz 빌드 안에서 빌드되는데 srf-viz 는 이 드라이버를 추가하지 않으므로, 앱 뷰어가 직접 `viz/` 를 추가합니다 — 여러 번 추가해도 안전합니다:

```cmake
add_subdirectory(<path>/lds03-srf/viz ${CMAKE_CURRENT_BINARY_DIR}/lds03_srf_viz)
target_link_libraries(my_viz_web PRIVATE lds03_srf::viz_web)   # 또는 lds03_srf::viz_qt · lds03_srf::viz_tui
```

이 저장소의 `CMakeLists.txt` 도 마지막에 `add_subdirectory(viz)` 가 있어서, srf-viz 가 드라이버보다 먼저 추가돼 있으면 플러그인을 빌드합니다. 예: srf-examples 의 `recycling-ws/viz/web`, `default-ws/viz/web`, `default-ws/viz/qt`.

## 시뮬레이터

시뮬레이터의 ray caster 로 `lds03_srf::LdsDevice` 를 구현하고, 그 참조를 같은 `Lds03Node` 에 넘기세요 (`Lds03Node node(context, my_sim_lidar);` — 빌려 쓰는 것이지 소유하지 않음). 나머지 로봇 코드는 차이를 알 수 없습니다.

## 디렉터리 구조

```
include/lds03_srf/   nodes/lds03_node.hpp  lds_device.hpp  lds03_device.hpp  lds03_sensor.hpp
src/                 nodes/lds03_node.cpp  lds03_device.cpp  lds03_sensor.cpp
tests/               test_lds03_parser.cpp  test_lds03_node.cpp
udev/                99-tb3-lidar.rules
viz/                 viewer plugins: qt/ tui/ web/ (+ web/www/plugins/lds03.js) — see "Viewer plugins"
```

## 라이선스

MIT — [LICENSE](LICENSE) 참고.

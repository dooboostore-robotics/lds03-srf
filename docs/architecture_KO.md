[English](architecture.md) · 한국어

# 구조

> **요약**: `Lds03Node` 가 라이다 하나를 돌린다. `Lds03Hardware` 는 자기 스레드에서 시리얼 포트를 읽어 패킷을 빔 360 개짜리 한 바퀴로 맞추고, `Lds03Sensor` 는 그 바퀴를 가져와 로봇 자신의 몸을 빼고 `scan` 을 낸다. 뽑힌 뒤에는 장치가 스스로 포트를 다시 연다. 토픽과 파라미터는 [README](../README_KO.md), 패킷의 바이트는 [메시지](messages_KO.md) 에 있다.

## 부분

```mermaid
flowchart LR
    LID["LDS-03"] <-->|바이트| DEV
    subgraph N["Lds03Node"]
        subgraph D["Lds03Hardware"]
            DEV["읽기 스레드"] --> PAR["LdsParser<br/>가장 새 바퀴"]
        end
        PAR --> SEN["Lds03Sensor<br/>몸 빼기"]
        TIM["진단<br/>타이머"]
    end
    SIM["SimulatedLdsHardware"] -.-> SEN
    SEN --> OUT["scan"]
    SEN -.->|필터가 있으면| RAW["scan_raw"]
    TIM --> DIA["diagnostics"]
```

| 부분 | 코드 | 하는 일 |
|---|---|---|
| 노드 | `Lds03Node` | 파라미터, 장치 시작, 센서 등록, `diagnostics` |
| 센서 | `Lds03Sensor` | 다 된 바퀴를 가져와 로봇 자신을 빼고 (`ScanFilter`: TF 와 상자) 낸다 |
| 인터페이스 | `LdsBaseHardware` | 센서가 말을 거는 상대 |
| 장치 | `Lds03Hardware` | 시리얼 포트, 모터 시작과 멈춤, 다시 잇기 |
| 파서 | `LdsParser` | 바이트 → 패킷 → 한 바퀴. 시리얼 포트가 없어 따로 시험한다 |
| 대역 | `lds03_srf::simulator::SimulatedLdsHardware` | 같은 인터페이스. srf-simulator 가 값을 준다 |

## 스레드

| 스레드 | 도는 것 | 참고 |
|---|---|---|
| 읽기 | `Lds03Hardware::reader_loop` | 바이트를 최대 100 ms 기다려 해석하고, 포트를 다시 연다 |
| 센서 루프 | `context.devices()` → `Lds03Sensor::read` | 앱의 모든 센서에 스레드 하나, `period` 마다. 시뮬레이션 시각에서는 이 스레드가 없다: 시각을 움직이는 스레드가 부른다 |
| 노드 콜백 | 노드의 strand | 진단 타이머와 파라미터 바꾸기 |

## 흐름

한 바퀴, 그다음 뽑혔을 때:

```mermaid
sequenceDiagram
    participant L as LDS-03
    participant D as Lds03Hardware
    participant S as Lds03Sensor
    participant V as SLAM, 뷰어
    D->>L: 포트 열기, DTR low, 100 ms, START
    loop 도는 동안
        L->>D: 패킷
        alt checksum 과 각도가 맞음
            Note over D: 샘플을 모은다
        else
            Note over D: bad_packets + 1
        end
        Note over D: 다음 바퀴의 첫 패킷이<br/>이 바퀴를 끝낸다
        S->>D: take_scan, period 마다
        D->>S: 빔 360 개, 저마다 가장 가까운 반사
        S->>V: 로봇의 몸을 뺀 scan
    end
    opt 3 초 동안 바이트 없음
        D->>L: START 다시
    end
    L--xD: 뽑힘
    Note over D: 포트를 닫는다
    S->>V: scan 없음
    Note over V: diagnostics: not connected
    loop 열릴 때까지 1 초쯤마다
        D->>L: 포트 열기
    end
    D->>L: START
```

- 다 된 바퀴는 가장 새것만 갖는다: 제때 아무도 가져가지 않은 것은 새것으로 바뀐다.
- 스탬프는 센서가 스캔을 가져갈 때 찍는다. 그래서 잰 때보다 한 바퀴 도는 시간에 최대 `period` 하나를 더한 만큼 늦다.
- `stop()` 은 STOP 을 보내고, 읽기 스레드를 끝낸 다음에야 포트를 닫는다. `disconnect()` 는 STOP 을 보내고 포트를 닫는다. 그러면 스레드는 기다리고, `connect()` 를 부르면 포트를 다시 연다.

노드는 `LifecycleNode` 다: 연결되어 스캔이 처음 오면 `active`, 연결이 없으면 `inactive`, 사람이 끄면 켤 때까지 `inactive`. 연결은 있는데 조용해지면 `active` 그대로이고 `diagnostics` 가 경고한다.

`diagnostics` 는 매번 새로 정한다:

| Level | 글 | 언제 |
|---|---|---|
| 0 정상 | `ok` | |
| 1 경고 | `scan is stale` | 포트는 열렸는데 마지막 스캔이 `data_timeout` 보다 오래됐다 (또는 아직 없다) |
| 2 오류 | `not connected` | 포트가 안 열려 있다 |

## 메시지

이 저장소는 ROS 메시지를 정의하지 않는다. [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 의 `sensor_msgs/LaserScan` 과 `diagnostic_msgs/DiagnosticArray` (`srf_engine/msgs.hpp`) 를 쓰고, 필드는 ROS 2 메시지와 같다 (`LaserScan` 에는 `time_increment` 와 `scan_time` 이 없다). 시리얼 패킷과 그것이 `LaserScan` 이 되는 방법은 [메시지](messages_KO.md) 에 있다.

English · [한국어](architecture_KO.md)

# Architecture

> **Summary**: `Lds03Node` runs one lidar. `Lds03Hardware` reads the serial port on its own thread and puts the packets together to one ring of 360 beams; `Lds03Sensor` picks the ring up, drops the robot's own body and publishes `scan`. After an unplug the device opens the port again by itself. Topics and parameters are in the [README](../README.md), the packet bytes in [messages](messages.md).

## Parts

```mermaid
flowchart LR
    LID["LDS-03"] <-->|bytes| DEV
    subgraph N["Lds03Node"]
        subgraph D["Lds03Hardware"]
            DEV["reader thread"] --> PAR["LdsParser<br/>newest ring"]
        end
        PAR --> SEN["Lds03Sensor<br/>scan filter"]
        TIM["diagnostics<br/>timer"]
    end
    SIM["SimulatedLdsHardware"] -.-> SEN
    SEN --> OUT["scan"]
    SEN -.->|with a filter| RAW["scan_raw"]
    TIM --> DIA["diagnostics"]
```

| Part | Code | What it does |
|---|---|---|
| node | `Lds03Node` | Parameters, starts the device, registers the sensor, `diagnostics` |
| sensor | `Lds03Sensor` | Takes a finished ring, leaves out the robot itself (`ScanFilter`: TF and boxes), publishes |
| interface | `LdsBaseHardware` | What the sensor talks to |
| device | `Lds03Hardware` | Serial port, motor start and stop, reconnecting |
| parser | `LdsParser` | Bytes → packets → one ring; no serial port, so it is tested alone |
| stand-in | `lds03_srf::simulator::SimulatedLdsHardware` | The same interface, fed by srf-simulator |

## Threads

| Thread | Runs | Notes |
|---|---|---|
| reader | `Lds03Hardware::reader_loop` | Waits at most 100 ms for bytes, parses, opens the port again |
| sensor loop | `context.devices()` → `Lds03Sensor::read` | One thread for all sensors of the app, every `period`. With simulated time there is no such thread: the thread that moves the time calls it |
| node callbacks | the strand of the node | The diagnostics timer and parameter changes |

## Flow

One ring, then an unplug:

```mermaid
sequenceDiagram
    participant L as LDS-03
    participant D as Lds03Hardware
    participant S as Lds03Sensor
    participant V as SLAM, viewer
    D->>L: open the port, DTR low, 100 ms, START
    loop while it turns
        L->>D: packets
        alt checksum and angles are right
            Note over D: collect the samples
        else
            Note over D: bad_packets + 1
        end
        Note over D: the first packet of the next ring<br/>finishes this one
        S->>D: take_scan, every period
        D->>S: 360 beams, nearest return in each
        S->>V: scan without the robot's body
    end
    opt no bytes for 3 s
        D->>L: START again
    end
    L--xD: unplugged
    Note over D: closes the port
    S->>V: no scan
    Note over V: diagnostics: not connected
    loop about every second until it opens
        D->>L: open the port
    end
    D->>L: START
```

- Only the newest finished ring is kept: one that nobody took in time is replaced.
- The scan is stamped when the sensor takes it, so the stamp is later than the measurement by the time of the ring plus up to one `period`.
- `stop()` sends STOP, ends the reader thread and only then closes the port. `disconnect()` sends STOP and closes the port; the thread then waits, and `connect()` lets it open the port again.

The node itself is a `LifecycleNode`: `active` from the first scan on a connection, `inactive` while there is no connection, and `inactive` for as long as a person switched it off. A connection that falls silent stays `active`; `diagnostics` warns.

`diagnostics` is worked out anew each time:

| Level | Message | When |
|---|---|---|
| 0 ok | `ok` | |
| 1 warning | `scan is stale` | the port is open, the last scan is older than `data_timeout` (or there was none) |
| 2 error | `not connected` | the port is not open |

## Messages

This repository defines no ROS message. It uses `sensor_msgs/LaserScan` and `diagnostic_msgs/DiagnosticArray` of [srf-engine](https://github.com/dooboostore-robotics/srf-engine) (`srf_engine/msgs.hpp`), which have the fields of the ROS 2 messages (`LaserScan` without `time_increment` and `scan_time`). The serial packets and how they become a `LaserScan` are in [messages](messages.md).

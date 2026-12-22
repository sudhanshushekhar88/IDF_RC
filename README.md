# IDF FLY RC — Version 1

Cross-platform ground-station foundation for non-weaponized telemetry monitoring, diagnostics and situational awareness.

## Current capabilities
- Qt 6 / QML / C++17 desktop application foundation.
- Official generated MAVLink common-dialect parser for MAVLink v1/v2 framing and CRC-extra validation.
- UDP telemetry receive path (default local port 14550).
- TCP client telemetry receive path with configurable host/port (common MAVLink TCP endpoint default 5760); both transports feed the same incremental CRC-validating parser.
- Typed decoding for HEARTBEAT, GPS_RAW_INT, GLOBAL_POSITION_INT, VFR_HUD, ATTITUDE, RADIO_STATUS, SYS_STATUS and BATTERY_STATUS.
- Vehicle dashboard for GPS coordinates/fix, battery, altitude, ground speed, heading, link quality, heartbeat and advisory warnings.
- Live freshness indicators (3-second stale threshold); missing or stale telemetry is explicitly unknown.
- Compass/magnetometer health derived from SYS_STATUS sensor present/enabled/health bitmasks.
- Guided GPS/GNSS and compass checklists connected to read-only live sensor status.
- RTSP preview wiring via Qt Multimedia.
- Append-only JSON Lines telemetry log in the platform application-data directory.
- MAVLink parser CI tests for valid v1/v2 heartbeat, corrupted checksum rejection and parser recovery.
- Windows and macOS desktop packaging workflows upload deployable application archives when builds succeed.

## Vehicle dashboard telemetry
The new read-only dashboard consumes existing GPS/position/battery telemetry plus:
- Heading: GLOBAL_POSITION_INT heading, GPS_RAW_INT course-over-ground, VFR_HUD heading or ATTITUDE yaw.
- Link: RADIO_STATUS RSSI/noise values and remote RSSI.
- Warnings: stale heartbeat/GPS/position/battery/heading/link, GPS fix below 3D, low reported battery (15% or less), weak/critical radio-link heuristic and controller-reported compass health.

The RADIO_STATUS link percentage is a simple RSSI-minus-noise heuristic, not a calibrated end-to-end link metric. Course-over-ground may not represent vehicle yaw at low speed. Warnings are advisory; verify flight-controller failsafe configuration and physical behavior before operation.

## Android release verification
The Android ARM64 workflow builds an unsigned release APK and uploads it as a 14-day Actions artifact after output validation. The unsigned APK is for test installation only; a production release requires signing and on-device validation.

## Build locally
Requires Qt 6.5+, CMake 3.21+ and C++17. Install Qt modules Quick, QuickControls2, Network and Multimedia, then select the correct kit in Qt Creator.
```bash
cmake -S . -B build
cmake --build build --config Release
```

Run protocol tests independently:
```bash
cmake -S tests -B build-parser
cmake --build build-parser --config Release
ctest --test-dir build-parser -C Release --output-on-failure
```

## Telemetry freshness
Only complete frames accepted by the generated MAVLink parser are decoded. Every live measurement has a 3-second freshness threshold. A stale or missing message is shown as stale/unknown, not healthy.

## Flight logs
Every CRC-valid MAVLink message appends a timestamped telemetry snapshot to `flight-log.jsonl` under the application's platform-specific AppDataLocation. This is local append-only persistence, not a signed or tamper-evident flight recorder.

## Scope
Non-weaponized telemetry monitoring, testing and situational awareness. No targeting, weapon release, autonomous attack or weaponized mission execution.

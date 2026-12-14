# IDF FLY RC — Version 1

Cross-platform ground-station foundation for non-weaponized telemetry monitoring, diagnostics and situational awareness.

## Current capabilities
- Qt 6 / QML / C++17 desktop application foundation.
- Official generated MAVLink common-dialect parser for MAVLink v1/v2 framing and CRC-extra validation.
- UDP telemetry receive path (default local port 14550).
- Typed decoding for HEARTBEAT, GPS_RAW_INT, GLOBAL_POSITION_INT, SYS_STATUS and BATTERY_STATUS.
- Live freshness indicators (3-second stale threshold) for heartbeat, GPS, global position and battery data.
- GPS fix/satellite display and compass/magnetometer status derived from SYS_STATUS sensor present/enabled/health bitmasks.
- Battery voltage/current/remaining telemetry where provided by the controller.
- Guided GPS/GNSS and compass checklists connected to read-only live sensor status.
- RTSP preview wiring via Qt Multimedia.
- Append-only JSON Lines telemetry log in the platform application-data directory.
- MAVLink parser CI tests for valid v1/v2 heartbeat, corrupted checksum rejection and parser recovery.
- Windows and macOS desktop packaging workflows upload deployable application archives when builds succeed.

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

## Telemetry and sensor semantics
Only complete frames accepted by the generated MAVLink parser are decoded. The application currently reads:
- HEARTBEAT: vehicle identity/type and heartbeat freshness.
- GPS_RAW_INT: fix type, satellite count and GPS-derived position/speed where supplied.
- GLOBAL_POSITION_INT: latitude, longitude, absolute/relative altitude and horizontal ground speed.
- SYS_STATUS: sensor present/enabled/health masks plus battery fields.
- BATTERY_STATUS: battery voltage/current/remaining where reported.

A stale or missing message is shown as stale/unknown, not healthy. Compass health is inferred only from the controller's magnetometer SYS_STATUS bit. MAVLink does not provide a universal calibration-complete flag; the UI does not claim calibration completion. Follow the flight-controller manufacturer's procedure and verify its own status before operation.

## Flight logs
Every CRC-valid MAVLink message appends a timestamped telemetry snapshot to `flight-log.jsonl` under the application's platform-specific AppDataLocation. This is local append-only persistence, not a signed or tamper-evident flight recorder. Export, retention limits and log integrity controls remain future work.

## Offline mapping and physical validation
Offline map support is not yet included. It requires a selected tile/data provider, a legally usable offline dataset or MBTiles package, attribution and cache/retention policy. The public OpenStreetMap tile service must not be treated as a bulk offline tile-download source.
RTSP playback and hardware sensor status must be validated with the target flight controller and physical Windows/Android/iOS devices. CI compilation is not a substitute for device testing.

## Release artifacts
Successful Windows/macOS packaging workflows upload ZIP artifacts to the GitHub Actions run. These artifacts are CI build outputs; they are not code-signed installers. Android APK signing and iOS provisioning/signing require platform-specific packaging configuration and credentials.

## Scope
Non-weaponized telemetry monitoring, testing and situational awareness. No targeting, weapon release, autonomous attack or weaponized mission execution.

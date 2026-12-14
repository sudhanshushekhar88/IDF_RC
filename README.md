# IDF FLY RC — Version 1

Cross-platform ground-station foundation for Windows, Android and iOS.

## Baseline
- Qt 6 / QML / C++17
- Official generated MAVLink C library common dialect for MAVLink v1/v2 framing and CRC-extra validation
- UDP telemetry receive path
- RTSP preview wiring via Qt Multimedia
- Guided GPS/GNSS and compass calibration checklist UI (operator acknowledgement only)
- Parser unit-test target and CI workflow across Ubuntu, Windows and macOS

## Build
Requires Qt 6.5+, CMake 3.21+ and C++17. Select the target platform kit in Qt Creator.
```bash
cmake -S . -B build
cmake --build build
```

Run protocol tests independently:
```bash
cmake -S tests -B build-parser
cmake --build build-parser
ctest --test-dir build-parser --output-on-failure
```

## Calibration UI limitations
The GPS and compass screens provide animated visual guidance and operator checklists. They do not issue calibration commands, read calibration completion state, or simulate hardware success. A future device integration must surface authoritative controller status and manufacturer-approved calibration workflow.

## Parser status
The UDP receive path now routes bytes through the generated MAVLink parser. Only complete frames accepted by that parser are counted as valid. The CI smoke test exercises a valid heartbeat, a checksum-corrupted frame and recovery with a subsequent valid frame. Platform/hardware validation remains necessary.

## Scope
Non-weaponized monitoring, testing and situational awareness. No targeting, weapon release, autonomous attack or weaponized mission execution.

# IDF FLY RC — Version 1

Cross-platform ground-station foundation for Windows, Android and iOS.

## Product baseline
- Qt 6 / QML / C++17
- MAVLink v1/v2 telemetry ingestion (receive-only foundation)
- RTSP video preview
- Offline-capable map and position-display architecture
- Flight-session logging and diagnostics
- CI build matrix for Windows, Android and iOS

## Current maturity
This is a starter foundation, not flight-ready software. UDP is receive-only and does not yet decode MAVLink. Do not label telemetry live until frame framing, CRC validation and freshness checks pass. Platform RTSP support and CI build kits require validation.

This release excludes targeting, weapon release, autonomous attack and weaponized mission execution. Intended scope is lawful non-weaponized monitoring, testing and situational awareness.

## Build prerequisites
Qt 6.5+, CMake 3.21+, C++17 compiler, Qt Quick/Network/Multimedia. Use Qt Creator kits for Windows, Android or iOS. iOS builds require macOS/Xcode and signing.

```bash
cmake -S . -B build
cmake --build build
```

See [architecture](docs/ARCHITECTURE.md) and [roadmap](docs/ROADMAP.md).

The repository includes GPL-3.0. Review Qt module and third-party licensing before distributing binaries.

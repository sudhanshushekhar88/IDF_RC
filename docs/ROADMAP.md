# Version 1 Engineering Roadmap

## Implemented in this branch
- [x] Integrate generated MAVLink C library common dialect.
- [x] Route UDP bytes through MAVLink parser and validate CRC-extra.
- [x] Add TCP client transport; stream data uses shared incremental MAVLink parser and CRC-extra validation.
- [x] Decode HEARTBEAT, GPS_RAW_INT, GLOBAL_POSITION_INT, SYS_STATUS and BATTERY_STATUS.
- [x] Add per-message freshness states and stale-data display.
- [x] Derive read-only GPS and magnetometer health from controller-reported fields.
- [x] Add guided calibration screens without sending calibration commands or asserting calibration success.
- [x] Persist CRC-valid telemetry snapshots to local JSONL.
- [x] Add MAVLink v1/v2 CRC tests and cross-platform parser CI.
- [x] Add Windows/macOS desktop deployment and artifact workflows.

## Remaining release gates
1. Verify decoded fields against the specific flight-controller firmware/dialect and real UDP captures.
2. Validate calibration status against the controller manufacturer's documented procedure. SYS_STATUS magnetometer health is not a universal calibration-complete signal.
3. Run RTSP playback and reconnect tests on physical Windows, Android and iOS devices using the target camera/encoder.
4. Select an offline map data provider and region package; implement licensed tile storage, attribution, prefetch/import and offline rendering.
5. Add log export, retention/rotation, disk-full handling and integrity controls.
6. Complete Android APK signing, device install/launch and lifecycle validation; CI now builds and uploads an unsigned ARM64 APK artifact.
7. Pin the MAVLink generated-library dependency to an immutable upstream commit before production release.

## Calibration integration gate
The current calibration UI is guidance-only and reads sensor health fields. It does not start calibration, and a healthy SYS_STATUS magnetometer bit does not prove that a calibration procedure is complete. Any future calibration workflow must use the controller manufacturer's documented process, require explicit operator action, and read back authoritative controller status.

## Parser acceptance
Test valid v1/v2 frames, CRC failures, truncated frames, unknown message IDs and parser recovery. Never display telemetry as live until the relevant decoded message is fresh.

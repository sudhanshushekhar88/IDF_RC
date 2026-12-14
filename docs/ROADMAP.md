# Version 1 Engineering Roadmap

## Completed in this branch
- [x] Integrate generated MAVLink C library common dialect.
- [x] Route UDP bytes through MAVLink frame parser.
- [x] Add CRC parser smoke test and cross-platform CI workflow.
- [x] Add animated GPS/GNSS and compass operator-guidance checklists.

## Remaining engineering work
1. Add typed, CRC-validated decoders for approved telemetry messages (heartbeat, GPS, global position, battery).
2. Add per-field timestamps, source IDs and stale-data handling.
3. Validate RTSP codecs/backends on physical Windows, Android and iOS devices.
4. Add offline map cache/provider with licensing review.
5. Add versioned flight logs, export and diagnostic metrics.
6. Verify Windows/Android/iOS package pipelines, signing and device smoke tests.

## Calibration integration gate
The current calibration UI is guidance-only. Any future hardware integration must use the flight-controller manufacturer's documented process, require explicit operator action, read back authoritative completion/error status and never infer success from elapsed animation time.

## Parser acceptance
Test valid v1/v2 frames, CRC failures, truncated frames, unknown message IDs and parser recovery. Do not display telemetry as live until decoding and freshness checks pass.

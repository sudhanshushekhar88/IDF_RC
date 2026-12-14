# Version 1 Engineering Roadmap

## 1. Protocol correctness
- [ ] Integrate official MAVLink generated C headers and dialect.
- [ ] Implement MAVLink v1/v2 framing and CRC-extra validation.
- [ ] Optional signature verification.
- [ ] Unit tests: valid, bad CRC, truncated, unknown ID, mixed streams.
- [ ] Parser/packet counters and source-system identification.

## 2. Telemetry models
- [ ] Heartbeat and vehicle identity/status.
- [ ] GPS/global position, altitude and ground speed.
- [ ] Battery voltage/current/remaining where reported.
- [ ] Receive timestamps and stale-data state.
- [ ] Explicit units and unavailable values.

## 3. RTSP cross-platform validation
- [ ] Windows: transport, codec, reconnect, long playback.
- [ ] Android: network permissions and codec/backend matrix.
- [ ] iOS: network permissions, compatibility and platform constraints.
- [ ] Document supported stream formats and limitations.

## 4. Offline maps
- [ ] Select tile format/provider and licensing.
- [ ] Offline package import/cache.
- [ ] Render position only from fresh valid telemetry.
- [ ] Show cache coverage and stale-position warning.

## 5. Logs and diagnostics
- [ ] Versioned bounded local log format.
- [ ] Session and diagnostic export.
- [ ] Packet rate, parser error and data-age dashboard.
- [ ] RTSP state and reconnect diagnostics.

## 6. Build/release pipelines
- [ ] Windows CI build/package.
- [ ] Android CI build and signed-release configuration.
- [ ] iOS CI build on macOS with signing configuration.
- [ ] Dependency/license scan and unit tests.
- [ ] Physical-device smoke tests.

Acceptance: no telemetry value is labelled live before CRC and freshness validation; RTSP verified on real devices per platform; map licensing reviewed.

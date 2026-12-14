# Architecture

- Presentation: QML screens and reusable controls.
- Application services: session state, stale-data policy and logging orchestration.
- Protocol adapter: UDP transport, MAVLink v1/v2 framing and CRC validation.
- Telemetry domain: typed GPS, position, speed, altitude and battery models.
- Media adapter: RTSP playback through Qt Multimedia.
- Map adapter: offline tile/cache provider and position rendering.
- Persistence: flight-session records and diagnostics.
- Platform adapter: permissions, app lifecycle and packaging.

## MAVLink receive pipeline
UDP -> MAVLink v1/v2 frame parser -> CRC-extra validation using generated dialect metadata -> optional signature verification -> message decoder -> typed telemetry -> freshness monitor -> UI.

Use official generated MAVLink headers and dialect metadata. Reject malformed/truncated frames and CRC failures. Test unknown message IDs and mixed v1/v2 frames.

## Telemetry freshness
Keep timestamp and source system/component per measurement. Display stale/unknown if data ages beyond its configured threshold. Never retain an old value with a live status.

## RTSP
Verify platform codecs/backends independently on Windows, Android and iOS. Add timeout, connection state and reconnect handling; do not assume identical support.

## Offline maps
Use pre-provisioned offline tile packages/cache with licensing review. Render position only from recent, valid telemetry and show cache coverage and data age.

## Logging
Record timestamped telemetry and parser/transport/media diagnostics. Use bounded storage, versioned schema and user-controlled export/retention.

## Scope
Lawful non-weaponized monitoring, testing and situational awareness only. No targeting, weapon release, autonomous attack or weaponized mission execution.

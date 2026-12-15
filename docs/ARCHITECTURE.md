# Architecture

- Presentation: QML screens and reusable controls.
- Application services: session state, stale-data policy and logging orchestration.
- Protocol adapter: UDP transport, MAVLink v1/v2 framing and CRC validation.
- Telemetry domain: typed GPS, position, speed, altitude, heading, radio-link and battery models.
- Media adapter: RTSP playback through Qt Multimedia.
- Map adapter: offline tile/cache provider and position rendering.
- Persistence: append-only telemetry snapshots and diagnostics.
- Platform adapter: permissions, app lifecycle and packaging.

## Vehicle dashboard telemetry

The dashboard is read-only and displays the latest accepted MAVLink telemetry. It consumes GPS_RAW_INT, GLOBAL_POSITION_INT, VFR_HUD, ATTITUDE, RADIO_STATUS, SYS_STATUS, BATTERY_STATUS and HEARTBEAT. Heading precedence is GLOBAL_POSITION_INT / GPS_RAW_INT course-over-ground / VFR_HUD / ATTITUDE according to message arrival; freshness is tracked independently. Course-over-ground is not a substitute for true vehicle yaw at low speed.

RADIO_STATUS RSSI and noise fields are radio diagnostics, not a calibrated end-to-end link percentage. The displayed quality indicator is a bounded RSSI-minus-noise heuristic and must be interpreted as a relative link indicator. A missing RADIO_STATUS packet is UNKNOWN, not 0% or healthy.

Warnings identify stale telemetry, GPS fix below 3D, battery remaining at or below 15%, weak/critical reported radio quality and controller-reported compass health. They are advisory indications; flight-controller failsafe configuration and physical validation remain authoritative.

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

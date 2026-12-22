#include "TelemetryClient.h"
#include <QDateTime>
#include <QHostAddress>
#include <QStandardPaths>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <QStringList>

namespace {
QString fixName(int fix) {
    switch (fix) {
    case GPS_FIX_TYPE_NO_GPS: return "No GPS";
    case GPS_FIX_TYPE_NO_FIX: return "No fix";
    case GPS_FIX_TYPE_2D_FIX: return "2D fix";
    case GPS_FIX_TYPE_3D_FIX: return "3D fix";
    case GPS_FIX_TYPE_DGPS: return "DGPS";
    case GPS_FIX_TYPE_RTK_FLOAT: return "RTK float";
    case GPS_FIX_TYPE_RTK_FIXED: return "RTK fixed";
    default: return "Unknown fix";
    }
}
QString autopilotName(uint8_t autopilot) {
    // MAV_AUTOPILOT enum values from the MAVLink common dialect.
    switch (autopilot) {
    case 3: return "ArduPilot";
    case 12: return "PX4";
    default: return QString("Other / unsupported autopilot (%1)").arg(autopilot);
    }
}
QString vehicleTypeName(uint8_t type) {
    // MAV_TYPE enum values from the MAVLink common dialect.
    switch (type) {
    case 1: return "Fixed-wing";
    case 2: return "Quadrotor";
    case 3: return "Coaxial";
    case 4: return "Helicopter";
    case 13: return "Hexarotor";
    case 14: return "Octorotor";
    case 15: return "Tricopter";
    case 19: return "VTOL duorotor";
    case 20: return "VTOL quadrotor";
    case 21: return "VTOL tiltrotor";
    case 22: return "VTOL reserved type 2";
    case 23: return "VTOL reserved type 3";
    case 24: return "VTOL reserved type 4";
    case 25: return "VTOL reserved type 5";
    case 29: return "Dodecarotor";
    case 35: return "Decarotor";
    case 43: return "Generic multirotor";
    default: return QString("Unknown MAV_TYPE (%1)").arg(type);
    }
}
QString vehicleClassName(uint8_t type) {
    switch (type) {
    case 1: return "Fixed-wing";
    case 19: case 20: case 21: case 22: case 23: case 24: case 25:
        return "VTOL";
    case 2: case 13: case 14: case 15: case 29: case 35: case 43:
        return "Multicopter";
    case 3: case 4:
        return "Rotorcraft";
    default:
        return "Other / unknown vehicle class";
    }
}
double normalizeHeading(double degrees) {
    degrees = std::fmod(degrees, 360.0);
    return degrees < 0.0 ? degrees + 360.0 : degrees;
}
}

TelemetryClient::TelemetryClient(QObject *parent) : QObject(parent) {
    connect(&m_socket, &QUdpSocket::readyRead, this, &TelemetryClient::readPendingDatagrams);
    m_logPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/flight-log.jsonl";
    QDir().mkpath(QFileInfo(m_logPath).absolutePath());
    connect(&m_freshnessTimer, &QTimer::timeout, this, &TelemetryClient::refreshFreshness);
    m_freshnessTimer.start(500);
}
bool TelemetryClient::listen(quint16 port) {
    if (m_socket.state() == QAbstractSocket::BoundState) m_socket.close();
    const bool ok = m_socket.bind(QHostAddress::AnyIPv4, port,
                                  QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    if (!ok) { setStatus(QString("UDP bind failed: %1").arg(m_socket.errorString())); return false; }
    setStatus(QString("Listening on UDP %1; waiting for CRC-valid MAVLink").arg(port));
    return true;
}
void TelemetryClient::stop() {
    m_socket.close();
    if (m_receiving) { m_receiving = false; emit receivingChanged(); }
    setStatus("Stopped");
}
bool TelemetryClient::fresh(qint64 timestamp) const {
    return timestamp > 0 && (QDateTime::currentMSecsSinceEpoch() - timestamp) <= 3000;
}
QString TelemetryClient::gpsStatus() const {
    if (!gpsFresh()) return "STALE / NO GPS DATA";
    return QString("%1 · %2 satellites").arg(fixName(m_gpsFixType)).arg(m_satellites);
}
bool TelemetryClient::compassHealthy() const {
    if (!fresh(m_systemStatusAt)) return false;
    const uint32_t bit = MAV_SYS_STATUS_SENSOR_3D_MAG;
    return (m_sensorPresent & bit) && (m_sensorEnabled & bit) && (m_sensorHealth & bit);
}
QString TelemetryClient::compassStatus() const {
    if (!fresh(m_systemStatusAt)) return "STALE / NO SYS_STATUS";
    const uint32_t bit = MAV_SYS_STATUS_SENSOR_3D_MAG;
    if (!(m_sensorPresent & bit)) return "NOT REPORTED by controller";
    if (!(m_sensorEnabled & bit)) return "DISABLED";
    return (m_sensorHealth & bit) ? "HEALTHY (controller status)" : "UNHEALTHY · check controller";
}
QString TelemetryClient::heartbeatStatus() const {
    if (!heartbeatFresh()) return "STALE / DISCONNECTED";
    return QString("ONLINE · sys %1 comp %2 · %3 · %4")
        .arg(m_systemId).arg(m_componentId).arg(m_autopilotName).arg(m_vehicleClassName);
}
QString TelemetryClient::batteryStatus() const {
    if (!batteryFresh()) return "STALE / NO BATTERY DATA";
    if (m_batteryRemaining < 0)
        return QString("%1 V · %2 A").arg(m_batteryVoltage, 0, 'f', 2).arg(m_batteryCurrent, 0, 'f', 1);
    return QString("%1 V · %2 A · %3%").arg(m_batteryVoltage, 0, 'f', 2)
        .arg(m_batteryCurrent, 0, 'f', 1).arg(m_batteryRemaining);
}
QString TelemetryClient::linkStatus() const {
    if (!linkFresh()) return "STALE / NO RADIO_STATUS";
    return QString("%1% quality · local RSSI %2 · remote RSSI %3")
        .arg(m_linkQuality).arg(m_linkRssi).arg(m_linkRemoteRssi);
}
QString TelemetryClient::warningSummary() const {
    QStringList warnings;
    if (!heartbeatFresh()) warnings << "Heartbeat lost or stale";
    if (!gpsFresh()) warnings << "GPS telemetry stale";
    else if (m_gpsFixType < GPS_FIX_TYPE_3D_FIX) warnings << "GPS fix below 3D";
    if (!positionFresh()) warnings << "Position / altitude stale";
    if (!batteryFresh()) warnings << "Battery telemetry unavailable";
    else if (m_batteryRemaining >= 0 && m_batteryRemaining <= 15) warnings << "Low battery: " + QString::number(m_batteryRemaining) + "%";
    if (!headingFresh()) warnings << "Heading unavailable";
    if (!linkFresh()) warnings << "Radio link quality unavailable";
    else if (m_linkQuality < 30) warnings << "Critical radio link quality";
    else if (m_linkQuality < 60) warnings << "Weak radio link quality";
    if (fresh(m_systemStatusAt) && !compassHealthy()) warnings << "Compass not reported healthy by controller";
    return warnings.isEmpty() ? "No active telemetry warnings" : warnings.join("  •  ");
}
void TelemetryClient::readPendingDatagrams() {
    while (m_socket.hasPendingDatagrams()) {
        QByteArray packet; packet.resize(int(m_socket.pendingDatagramSize()));
        QHostAddress sender; quint16 senderPort = 0;
        const auto count = m_socket.readDatagram(packet.data(), packet.size(), &sender, &senderPort);
        if (count < 0) continue;
        unsigned accepted = 0;
        for (int i = 0; i < count; ++i) {
            const auto parsed = m_parser.feed(static_cast<uint8_t>(packet.at(i)));
            if (parsed.complete) { ++accepted; decode(parsed.message); appendLog(parsed.message); }
        }
        emit parserStatsChanged();
        if (accepted > 0) {
            if (!m_receiving) { m_receiving = true; emit receivingChanged(); }
            m_lastPacket = QString("%1 validated frame(s) from %2:%3 at %4")
                .arg(accepted).arg(sender.toString()).arg(senderPort)
                .arg(QDateTime::currentDateTime().toString("HH:mm:ss"));
            emit lastPacketChanged(); setStatus("CRC-valid MAVLink telemetry received");
        } else setStatus("UDP data received; no complete CRC-valid MAVLink frame");
    }
}
void TelemetryClient::decode(const mavlink_message_t &msg) {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_systemId = msg.sysid; m_componentId = msg.compid;
    switch (msg.msgid) {
    case MAVLINK_MSG_ID_HEARTBEAT: {
        mavlink_heartbeat_t d{}; mavlink_msg_heartbeat_decode(&msg, &d);
        m_heartbeatAt = now;
        m_autopilotName = ::autopilotName(d.autopilot);
        m_vehicleClassName = ::vehicleClassName(d.type);
        m_vehicleTypeName = ::vehicleTypeName(d.type);
        break;
    }
    case MAVLINK_MSG_ID_GPS_RAW_INT: {
        mavlink_gps_raw_int_t d{}; mavlink_msg_gps_raw_int_decode(&msg, &d);
        m_gpsAt = now; m_gpsFixType = d.fix_type; m_satellites = d.satellites_visible;
        if (d.fix_type >= GPS_FIX_TYPE_2D_FIX) {
            m_latitude = d.lat / 1e7;
            m_longitude = d.lon / 1e7;
            m_altitude = d.alt / 1000.0;
            m_positionAt = now;
        }
        if (d.vel != UINT16_MAX) m_groundSpeed = d.vel / 100.0;
        if (d.cog != UINT16_MAX) { m_heading = normalizeHeading(d.cog / 100.0); m_headingAt = now; }
        break;
    }
    case MAVLINK_MSG_ID_GLOBAL_POSITION_INT: {
        mavlink_global_position_int_t d{}; mavlink_msg_global_position_int_decode(&msg, &d);
        m_positionAt = now; m_latitude = d.lat / 1e7; m_longitude = d.lon / 1e7;
        m_altitude = d.alt / 1000.0; m_relativeAltitude = d.relative_alt / 1000.0;
        m_groundSpeed = qSqrt(double(d.vx) * d.vx + double(d.vy) * d.vy) / 100.0;
        if (d.hdg != UINT16_MAX) { m_heading = normalizeHeading(d.hdg / 100.0); m_headingAt = now; }
        break;
    }
    case MAVLINK_MSG_ID_VFR_HUD: {
        mavlink_vfr_hud_t d{}; mavlink_msg_vfr_hud_decode(&msg, &d);
        m_groundSpeed = d.groundspeed;
        m_heading = normalizeHeading(d.heading);
        m_headingAt = now;
        break;
    }
    case MAVLINK_MSG_ID_ATTITUDE: {
        mavlink_attitude_t d{}; mavlink_msg_attitude_decode(&msg, &d);
        m_heading = normalizeHeading(qRadiansToDegrees(double(d.yaw)));
        m_headingAt = now;
        break;
    }
    case MAVLINK_MSG_ID_RADIO_STATUS: {
        mavlink_radio_status_t d{}; mavlink_msg_radio_status_decode(&msg, &d);
        // MAVLink RADIO_STATUS RSSI values are encoded in 0..254 with 255 unknown.
        m_linkRssi = d.rssi == UINT8_MAX ? -1 : d.rssi;
        m_linkRemoteRssi = d.remrssi == UINT8_MAX ? -1 : d.remrssi;
        m_linkQuality = (d.rssi == UINT8_MAX || d.noise == UINT8_MAX) ? -1
            : std::clamp(int(d.rssi) - int(d.noise), 0, 100);
        m_linkAt = now;
        break;
    }
    case MAVLINK_MSG_ID_SYS_STATUS: {
        mavlink_sys_status_t d{}; mavlink_msg_sys_status_decode(&msg, &d);
        m_sensorPresent = d.onboard_control_sensors_present; m_sensorEnabled = d.onboard_control_sensors_enabled;
        m_sensorHealth = d.onboard_control_sensors_health; m_systemStatusAt = now;
        if (d.voltage_battery != UINT16_MAX) m_batteryVoltage = d.voltage_battery / 1000.0;
        if (d.current_battery != -1) m_batteryCurrent = d.current_battery / 100.0;
        if (d.battery_remaining >= 0) m_batteryRemaining = d.battery_remaining;
        m_batteryAt = now;
        break;
    }
    case MAVLINK_MSG_ID_BATTERY_STATUS: {
        mavlink_battery_status_t d{}; mavlink_msg_battery_status_decode(&msg, &d);
        uint32_t totalMv = 0;
        for (int i = 0; i < MAVLINK_MSG_BATTERY_STATUS_FIELD_VOLTAGES_LEN; ++i) {
            const uint16_t mv = d.voltages[i];
            if (mv != UINT16_MAX) totalMv += mv;
        }
        if (totalMv > 0) m_batteryVoltage = totalMv / 1000.0;
        if (d.current_battery >= 0) m_batteryCurrent = d.current_battery / 100.0;
        if (d.battery_remaining >= 0) m_batteryRemaining = d.battery_remaining;
        m_batteryAt = now;
        break;
    }
    default: break;
    }
    emit telemetryChanged();
}
void TelemetryClient::appendLog(const mavlink_message_t &msg) {
    QFile file(m_logPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;
    QJsonObject row{
        {"timestamp_utc", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
        {"system_id", int(msg.sysid)}, {"component_id", int(msg.compid)}, {"message_id", int(msg.msgid)},
        {"autopilot", m_autopilotName}, {"vehicle_class", m_vehicleClassName},
        {"vehicle_type", m_vehicleTypeName},
        {"latitude", m_latitude}, {"longitude", m_longitude}, {"altitude_m", m_altitude},
        {"relative_altitude_m", m_relativeAltitude}, {"ground_speed_mps", m_groundSpeed},
        {"heading_deg", m_heading}, {"heading_fresh", headingFresh()},
        {"gps_fix_type", m_gpsFixType}, {"satellites", m_satellites},
        {"battery_voltage_v", m_batteryVoltage}, {"battery_current_a", m_batteryCurrent},
        {"battery_remaining_pct", m_batteryRemaining}, {"link_quality_pct", m_linkQuality},
        {"link_rssi", m_linkRssi}, {"link_remote_rssi", m_linkRemoteRssi}
    };
    file.write(QJsonDocument(row).toJson(QJsonDocument::Compact)); file.write("\n");
}
void TelemetryClient::refreshFreshness() {
    const bool online = heartbeatFresh() || gpsFresh() || positionFresh() || batteryFresh();
    if (m_receiving != online) { m_receiving = online; emit receivingChanged(); }
    emit telemetryChanged();
}
void TelemetryClient::setStatus(const QString &value) {
    if (m_status == value) return;
    m_status = value; emit statusChanged();
}

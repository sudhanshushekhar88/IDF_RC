#include "TelemetryClient.h"
#include <QDateTime>
#include <QHostAddress>
#include <QStandardPaths>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFileInfo>
#include <QtMath>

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
    if (!ok) {
        setStatus(QString("UDP bind failed: %1").arg(m_socket.errorString()));
        return false;
    }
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
    return (m_sensorHealth & bit) ? "HEALTHY (controller status)" : "UNHEALTHY · check interference";
}

QString TelemetryClient::heartbeatStatus() const {
    if (!heartbeatFresh()) return "STALE / DISCONNECTED";
    return QString("ONLINE · sys %1 comp %2 · %3").arg(m_systemId).arg(m_componentId).arg(m_vehicleType);
}

QString TelemetryClient::batteryStatus() const {
    if (!batteryFresh()) return "STALE / NO BATTERY DATA";
    if (m_batteryRemaining < 0) return QString("%1 V · %2 A").arg(m_batteryVoltage, 0, 'f', 2).arg(m_batteryCurrent, 0, 'f', 1);
    return QString("%1 V · %2 A · %3%").arg(m_batteryVoltage, 0, 'f', 2).arg(m_batteryCurrent, 0, 'f', 1).arg(m_batteryRemaining);
}

void TelemetryClient::readPendingDatagrams() {
    while (m_socket.hasPendingDatagrams()) {
        QByteArray packet;
        packet.resize(int(m_socket.pendingDatagramSize()));
        QHostAddress sender;
        quint16 senderPort = 0;
        const auto count = m_socket.readDatagram(packet.data(), packet.size(), &sender, &senderPort);
        if (count < 0) continue;
        unsigned accepted = 0;
        for (int i = 0; i < count; ++i) {
            const auto parsed = m_parser.feed(static_cast<uint8_t>(packet.at(i)));
            if (parsed.complete) {
                ++accepted;
                decode(parsed.message);
                appendLog(parsed.message);
            }
        }
        emit parserStatsChanged();
        if (accepted > 0) {
            if (!m_receiving) { m_receiving = true; emit receivingChanged(); }
            m_lastPacket = QString("%1 validated frame(s) from %2:%3 at %4")
                .arg(accepted).arg(sender.toString()).arg(senderPort)
                .arg(QDateTime::currentDateTime().toString("HH:mm:ss"));
            emit lastPacketChanged();
            setStatus("CRC-valid MAVLink telemetry received");
        } else {
            setStatus("UDP data received; no complete CRC-valid MAVLink frame");
        }
    }
}

void TelemetryClient::decode(const mavlink_message_t &msg) {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_systemId = msg.sysid;
    m_componentId = msg.compid;
    switch (msg.msgid) {
    case MAVLINK_MSG_ID_HEARTBEAT: {
        mavlink_heartbeat_t data{};
        mavlink_msg_heartbeat_decode(&msg, &data);
        m_heartbeatAt = now;
        m_vehicleType = QString("type %1 · autopilot %2 · state %3")
            .arg(data.type).arg(data.autopilot).arg(data.system_status);
        break;
    }
    case MAVLINK_MSG_ID_GPS_RAW_INT: {
        mavlink_gps_raw_int_t data{};
        mavlink_msg_gps_raw_int_decode(&msg, &data);
        m_gpsAt = now;
        m_gpsFixType = data.fix_type;
        m_satellites = data.satellites_visible;
        if (data.lat != 0 || data.lon != 0) {
            m_latitude = data.lat / 1e7;
            m_longitude = data.lon / 1e7;
            m_altitude = data.alt / 1000.0;
        }
        if (data.vel != UINT16_MAX) m_groundSpeed = data.vel / 100.0;
        break;
    }
    case MAVLINK_MSG_ID_GLOBAL_POSITION_INT: {
        mavlink_global_position_int_t data{};
        mavlink_msg_global_position_int_decode(&msg, &data);
        m_positionAt = now;
        m_latitude = data.lat / 1e7;
        m_longitude = data.lon / 1e7;
        m_altitude = data.alt / 1000.0;
        m_relativeAltitude = data.relative_alt / 1000.0;
        m_groundSpeed = qSqrt(double(data.vx) * data.vx + double(data.vy) * data.vy) / 100.0;
        break;
    }
    case MAVLINK_MSG_ID_SYS_STATUS: {
        mavlink_sys_status_t data{};
        mavlink_msg_sys_status_decode(&msg, &data);
        m_sensorPresent = data.onboard_control_sensors_present;
        m_sensorEnabled = data.onboard_control_sensors_enabled;
        m_sensorHealth = data.onboard_control_sensors_health;
        m_systemStatusAt = now;
        if (data.voltage_battery != UINT16_MAX) m_batteryVoltage = data.voltage_battery / 1000.0;
        if (data.current_battery != -1) m_batteryCurrent = data.current_battery / 100.0;
        if (data.battery_remaining >= 0) m_batteryRemaining = data.battery_remaining;
        m_batteryAt = now;
        break;
    }
    case MAVLINK_MSG_ID_BATTERY_STATUS: {
        mavlink_battery_status_t data{};
        mavlink_msg_battery_status_decode(&msg, &data);
        uint32_t totalMv = 0;
        for (const auto mv : data.voltages) if (mv != UINT16_MAX) totalMv += mv;
        if (totalMv > 0) m_batteryVoltage = totalMv / 1000.0;
        if (data.current_battery >= 0) m_batteryCurrent = data.current_battery / 100.0;
        if (data.battery_remaining >= 0) m_batteryRemaining = data.battery_remaining;
        m_batteryAt = now;
        break;
    }
    default:
        break;
    }
    emit telemetryChanged();
}

void TelemetryClient::appendLog(const mavlink_message_t &msg) {
    QFile file(m_logPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;
    QJsonObject row{
        {"timestamp_utc", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
        {"system_id", int(msg.sysid)},
        {"component_id", int(msg.compid)},
        {"message_id", int(msg.msgid)},
        {"latitude", m_latitude},
        {"longitude", m_longitude},
        {"altitude_m", m_altitude},
        {"relative_altitude_m", m_relativeAltitude},
        {"ground_speed_mps", m_groundSpeed},
        {"gps_fix_type", m_gpsFixType},
        {"satellites", m_satellites},
        {"battery_voltage_v", m_batteryVoltage},
        {"battery_current_a", m_batteryCurrent},
        {"battery_remaining_pct", m_batteryRemaining}
    };
    file.write(QJsonDocument(row).toJson(QJsonDocument::Compact));
    file.write("\n");
}

void TelemetryClient::refreshFreshness() {
    const bool online = heartbeatFresh() || gpsFresh() || positionFresh() || batteryFresh();
    if (m_receiving != online) { m_receiving = online; emit receivingChanged(); }
    emit telemetryChanged();
}

void TelemetryClient::setStatus(const QString &value) {
    if (m_status == value) return;
    m_status = value;
    emit statusChanged();
}

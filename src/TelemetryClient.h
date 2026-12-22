#pragma once
#include <QObject>
#include <QUdpSocket>
#include <QTimer>
#include <QFile>
#include "MavlinkFrameParser.h"

class TelemetryClient final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool receiving READ receiving NOTIFY receivingChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString lastPacket READ lastPacket NOTIFY lastPacketChanged)
    Q_PROPERTY(qulonglong validFrames READ validFrames NOTIFY parserStatsChanged)
    Q_PROPERTY(qulonglong rejectedFrames READ rejectedFrames NOTIFY parserStatsChanged)
    Q_PROPERTY(bool heartbeatFresh READ heartbeatFresh NOTIFY telemetryChanged)
    Q_PROPERTY(bool gpsFresh READ gpsFresh NOTIFY telemetryChanged)
    Q_PROPERTY(bool positionFresh READ positionFresh NOTIFY telemetryChanged)
    Q_PROPERTY(bool batteryFresh READ batteryFresh NOTIFY telemetryChanged)
    Q_PROPERTY(bool headingFresh READ headingFresh NOTIFY telemetryChanged)
    Q_PROPERTY(bool linkFresh READ linkFresh NOTIFY telemetryChanged)
    Q_PROPERTY(bool heartbeatHealthy READ heartbeatHealthy NOTIFY telemetryChanged)
    Q_PROPERTY(bool gpsHealthy READ gpsHealthy NOTIFY telemetryChanged)
    Q_PROPERTY(bool compassHealthy READ compassHealthy NOTIFY telemetryChanged)
    Q_PROPERTY(bool batteryHealthy READ batteryHealthy NOTIFY telemetryChanged)
    Q_PROPERTY(QString gpsStatus READ gpsStatus NOTIFY telemetryChanged)
    Q_PROPERTY(QString compassStatus READ compassStatus NOTIFY telemetryChanged)
    Q_PROPERTY(QString heartbeatStatus READ heartbeatStatus NOTIFY telemetryChanged)
    Q_PROPERTY(QString autopilotName READ autopilotName NOTIFY telemetryChanged)
    Q_PROPERTY(QString vehicleClassName READ vehicleClassName NOTIFY telemetryChanged)
    Q_PROPERTY(QString vehicleTypeName READ vehicleTypeName NOTIFY telemetryChanged)
    Q_PROPERTY(QString batteryStatus READ batteryStatus NOTIFY telemetryChanged)
    Q_PROPERTY(QString linkStatus READ linkStatus NOTIFY telemetryChanged)
    Q_PROPERTY(QString warningSummary READ warningSummary NOTIFY telemetryChanged)
    Q_PROPERTY(double latitude READ latitude NOTIFY telemetryChanged)
    Q_PROPERTY(double longitude READ longitude NOTIFY telemetryChanged)
    Q_PROPERTY(double altitude READ altitude NOTIFY telemetryChanged)
    Q_PROPERTY(double relativeAltitude READ relativeAltitude NOTIFY telemetryChanged)
    Q_PROPERTY(double groundSpeed READ groundSpeed NOTIFY telemetryChanged)
    Q_PROPERTY(double heading READ heading NOTIFY telemetryChanged)
    Q_PROPERTY(double batteryVoltage READ batteryVoltage NOTIFY telemetryChanged)
    Q_PROPERTY(double batteryCurrent READ batteryCurrent NOTIFY telemetryChanged)
    Q_PROPERTY(int batteryRemaining READ batteryRemaining NOTIFY telemetryChanged)
    Q_PROPERTY(int gpsFixType READ gpsFixType NOTIFY telemetryChanged)
    Q_PROPERTY(int satellites READ satellites NOTIFY telemetryChanged)
    Q_PROPERTY(int linkQuality READ linkQuality NOTIFY telemetryChanged)
    Q_PROPERTY(int linkRssi READ linkRssi NOTIFY telemetryChanged)
    Q_PROPERTY(int linkRemoteRssi READ linkRemoteRssi NOTIFY telemetryChanged)
    Q_PROPERTY(QString logPath READ logPath CONSTANT)
public:
    explicit TelemetryClient(QObject *parent = nullptr);
    bool receiving() const { return m_receiving; }
    QString status() const { return m_status; }
    QString lastPacket() const { return m_lastPacket; }
    qulonglong validFrames() const { return m_parser.validFrames(); }
    qulonglong rejectedFrames() const { return m_parser.rejectedFrames(); }
    bool heartbeatFresh() const { return fresh(m_heartbeatAt); }
    bool gpsFresh() const { return fresh(m_gpsAt); }
    bool positionFresh() const { return fresh(m_positionAt); }
    bool batteryFresh() const { return fresh(m_batteryAt); }
    bool headingFresh() const { return fresh(m_headingAt); }
    bool linkFresh() const { return fresh(m_linkAt); }
    bool heartbeatHealthy() const { return heartbeatFresh(); }
    bool gpsHealthy() const { return gpsFresh() && m_gpsFixType >= GPS_FIX_TYPE_3D_FIX; }
    bool compassHealthy() const;
    bool batteryHealthy() const { return batteryFresh() && (m_batteryRemaining < 0 || m_batteryRemaining > 15); }
    QString gpsStatus() const;
    QString compassStatus() const;
    QString heartbeatStatus() const;
    QString autopilotName() const { return m_autopilotName; }
    QString vehicleClassName() const { return m_vehicleClassName; }
    QString vehicleTypeName() const { return m_vehicleTypeName; }
    QString batteryStatus() const;
    QString linkStatus() const;
    QString warningSummary() const;
    double latitude() const { return m_latitude; }
    double longitude() const { return m_longitude; }
    double altitude() const { return m_altitude; }
    double relativeAltitude() const { return m_relativeAltitude; }
    double groundSpeed() const { return m_groundSpeed; }
    double heading() const { return m_heading; }
    double batteryVoltage() const { return m_batteryVoltage; }
    double batteryCurrent() const { return m_batteryCurrent; }
    int batteryRemaining() const { return m_batteryRemaining; }
    int gpsFixType() const { return m_gpsFixType; }
    int satellites() const { return m_satellites; }
    int linkQuality() const { return m_linkQuality; }
    int linkRssi() const { return m_linkRssi; }
    int linkRemoteRssi() const { return m_linkRemoteRssi; }
    QString logPath() const { return m_logPath; }
    Q_INVOKABLE bool listen(quint16 localPort = 14550);
    Q_INVOKABLE void stop();
signals:
    void receivingChanged();
    void statusChanged();
    void lastPacketChanged();
    void parserStatsChanged();
    void telemetryChanged();
private slots:
    void readPendingDatagrams();
    void refreshFreshness();
private:
    bool fresh(qint64 timestamp) const;
    void decode(const mavlink_message_t &message);
    void appendLog(const mavlink_message_t &message);
    void setStatus(const QString &value);
    QUdpSocket m_socket;
    QTimer m_freshnessTimer;
    MavlinkFrameParser m_parser;
    bool m_receiving = false;
    QString m_status = "Not connected";
    QString m_lastPacket = "No valid MAVLink frames received";
    QString m_logPath;
    qint64 m_heartbeatAt = 0, m_gpsAt = 0, m_positionAt = 0, m_batteryAt = 0;
    qint64 m_systemStatusAt = 0, m_headingAt = 0, m_linkAt = 0;
    double m_latitude = 0.0, m_longitude = 0.0, m_altitude = 0.0;
    double m_relativeAltitude = 0.0, m_groundSpeed = 0.0, m_heading = 0.0;
    double m_batteryVoltage = 0.0, m_batteryCurrent = 0.0;
    int m_batteryRemaining = -1, m_gpsFixType = 0, m_satellites = 0;
    int m_linkQuality = -1, m_linkRssi = -1, m_linkRemoteRssi = -1;
    uint32_t m_sensorPresent = 0, m_sensorEnabled = 0, m_sensorHealth = 0;
    uint8_t m_systemId = 0, m_componentId = 0;
    QString m_autopilotName = "Unknown autopilot";
    QString m_vehicleClassName = "Unknown vehicle class";
    QString m_vehicleTypeName = "Unknown vehicle type";
};

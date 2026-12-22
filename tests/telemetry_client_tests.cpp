#include "TelemetryClient.h"

#include <QSignalSpy>
#include <QTest>
#include <QUdpSocket>

namespace {
QByteArray mavlinkFrame(const mavlink_message_t &message) {
    QByteArray bytes(MAVLINK_MAX_PACKET_LEN, Qt::Uninitialized);
    const auto length = mavlink_msg_to_send_buffer(
        reinterpret_cast<uint8_t *>(bytes.data()), &message);
    bytes.resize(static_cast<qsizetype>(length));
    return bytes;
}

quint16 unusedUdpPort() {
    QUdpSocket socket;
    if (!socket.bind(QHostAddress::LocalHost, 0))
        return 0;
    return socket.localPort();
}

bool sendFrame(quint16 port, const QByteArray &frame) {
    QUdpSocket sender;
    return sender.writeDatagram(frame, QHostAddress::LocalHost, port) == frame.size();
}

mavlink_message_t heartbeatMessage(uint8_t vehicleType = MAV_TYPE_QUADROTOR,
                                   uint8_t autopilot = MAV_AUTOPILOT_ARDUPILOTMEGA) {
    mavlink_message_t message{};
    mavlink_msg_heartbeat_pack_chan(
        42, 17, MAVLINK_COMM_1, &message, vehicleType,
        autopilot, MAV_MODE_FLAG_CUSTOM_MODE_ENABLED,
        0, MAV_STATE_ACTIVE);
    return message;
}

mavlink_message_t gpsMessage() {
    mavlink_message_t message{};
    mavlink_msg_gps_raw_int_pack_chan(
        42, 17, MAVLINK_COMM_1, &message, 1700000000000ULL,
        GPS_FIX_TYPE_3D_FIX, 283456789, 773456789, 245000,
        120, 450, 900, 0, 12, 0, 0, 0, 0, 0, 0);
    return message;
}

mavlink_message_t sysStatusMessage() {
    mavlink_message_t message{};
    mavlink_msg_sys_status_pack_chan(
        42, 17, MAVLINK_COMM_1, &message,
        MAV_SYS_STATUS_SENSOR_3D_MAG,
        MAV_SYS_STATUS_SENSOR_3D_MAG,
        MAV_SYS_STATUS_SENSOR_3D_MAG,
        0, 11800, 250, 76, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    return message;
}
} // namespace

class TelemetryClientTests final : public QObject {
    Q_OBJECT

private slots:
    void receivesHeartbeatAndUpdatesVehicleState() {
        TelemetryClient client;
        const quint16 port = unusedUdpPort();
        QVERIFY(port != 0);
        QVERIFY(client.listen(port));
        QVERIFY(sendFrame(port, mavlinkFrame(heartbeatMessage())));

        QTRY_VERIFY_WITH_TIMEOUT(client.heartbeatFresh(), 2000);
        QVERIFY(client.receiving());
        QVERIFY(client.heartbeatHealthy());
        QVERIFY(client.heartbeatStatus().contains("sys 42"));
        QCOMPARE(client.validFrames(), qulonglong(1));
    }

    void identifiesArduPilotPx4AndVehicleClasses() {
        TelemetryClient client;
        const quint16 port = unusedUdpPort();
        QVERIFY(port != 0);
        QVERIFY(client.listen(port));

        QVERIFY(sendFrame(port, mavlinkFrame(
            heartbeatMessage(MAV_TYPE_QUADROTOR, MAV_AUTOPILOT_ARDUPILOTMEGA))));
        QTRY_VERIFY_WITH_TIMEOUT(client.heartbeatFresh(), 2000);
        QCOMPARE(client.autopilotName(), QString("ArduPilot"));
        QCOMPARE(client.vehicleClassName(), QString("Multicopter"));
        QCOMPARE(client.vehicleTypeName(), QString("Quadrotor"));

        QVERIFY(sendFrame(port, mavlinkFrame(
            heartbeatMessage(MAV_TYPE_FIXED_WING, MAV_AUTOPILOT_PX4))));
        QTRY_COMPARE_WITH_TIMEOUT(client.autopilotName(), QString("PX4"), 2000);
        QCOMPARE(client.vehicleClassName(), QString("Fixed-wing"));
        QCOMPARE(client.vehicleTypeName(), QString("Fixed-wing"));

        QVERIFY(sendFrame(port, mavlinkFrame(
            heartbeatMessage(MAV_TYPE_VTOL_TILTROTOR, MAV_AUTOPILOT_PX4))));
        QTRY_COMPARE_WITH_TIMEOUT(client.vehicleClassName(), QString("VTOL"), 2000);
        QCOMPARE(client.vehicleTypeName(), QString("VTOL tiltrotor"));
    }

    void decodesGpsPositionAndFixQuality() {
        TelemetryClient client;
        const quint16 port = unusedUdpPort();
        QVERIFY(port != 0);
        QVERIFY(client.listen(port));
        QVERIFY(sendFrame(port, mavlinkFrame(gpsMessage())));

        QTRY_VERIFY_WITH_TIMEOUT(client.gpsFresh(), 2000);
        QVERIFY(client.gpsHealthy());
        QCOMPARE(client.gpsFixType(), int(GPS_FIX_TYPE_3D_FIX));
        QCOMPARE(client.satellites(), 12);
        QVERIFY(qAbs(client.latitude() - 28.3456789) < 0.000001);
        QVERIFY(qAbs(client.longitude() - 77.3456789) < 0.000001);
        QVERIFY(qAbs(client.altitude() - 245.0) < 0.001);
    }

    void decodesSystemSensorHealthAndBattery() {
        TelemetryClient client;
        const quint16 port = unusedUdpPort();
        QVERIFY(port != 0);
        QVERIFY(client.listen(port));
        QVERIFY(sendFrame(port, mavlinkFrame(sysStatusMessage())));

        QTRY_VERIFY_WITH_TIMEOUT(client.batteryFresh(), 2000);
        QVERIFY(client.compassHealthy());
        QVERIFY(client.batteryHealthy());
        QCOMPARE(client.batteryRemaining(), 76);
        QVERIFY(qAbs(client.batteryVoltage() - 11.8) < 0.001);
        QVERIFY(qAbs(client.batteryCurrent() - 2.5) < 0.001);
    }

    void rejectsCorruptFrameAndKeepsListening() {
        TelemetryClient client;
        const quint16 port = unusedUdpPort();
        QVERIFY(port != 0);
        QVERIFY(client.listen(port));

        QByteArray corrupt = mavlinkFrame(heartbeatMessage());
        QVERIFY(corrupt.size() > 8);
        corrupt[corrupt.size() - 1] = char(corrupt.back() ^ 0x5a);
        QVERIFY(sendFrame(port, corrupt));

        QTRY_VERIFY_WITH_TIMEOUT(client.rejectedFrames() > 0, 2000);
        QCOMPARE(client.validFrames(), qulonglong(0));

        QVERIFY(sendFrame(port, mavlinkFrame(heartbeatMessage())));
        QTRY_VERIFY_WITH_TIMEOUT(client.heartbeatFresh(), 2000);
        QCOMPARE(client.validFrames(), qulonglong(1));
    }

    void stopClosesReceiverAndClearsReceivingState() {
        TelemetryClient client;
        const quint16 port = unusedUdpPort();
        QVERIFY(port != 0);
        QVERIFY(client.listen(port));
        QVERIFY(sendFrame(port, mavlinkFrame(heartbeatMessage())));
        QTRY_VERIFY_WITH_TIMEOUT(client.receiving(), 2000);

        client.stop();
        QVERIFY(!client.receiving());
        QCOMPARE(client.status(), QString("Stopped"));
    }
};

QTEST_GUILESS_MAIN(TelemetryClientTests)
#include "telemetry_client_tests.moc"

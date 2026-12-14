#include "TelemetryClient.h"
#include <QDateTime>
#include <QHostAddress>
TelemetryClient::TelemetryClient(QObject *parent) : QObject(parent) {
    connect(&m_socket, &QUdpSocket::readyRead, this, &TelemetryClient::readPendingDatagrams);
}
bool TelemetryClient::listen(quint16 localPort) {
    if (m_socket.state() == QAbstractSocket::BoundState) m_socket.close();
    const bool ok = m_socket.bind(QHostAddress::AnyIPv4, localPort,
        QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint);
    if (!ok) { setStatus(QString("UDP bind failed: %1").arg(m_socket.errorString())); return false; }
    setStatus(QString("Listening on UDP %1; awaiting telemetry").arg(localPort));
    return true;
}
void TelemetryClient::stop() {
    m_socket.close();
    if (m_receiving) { m_receiving = false; emit receivingChanged(); }
    setStatus("Stopped");
}
void TelemetryClient::readPendingDatagrams() {
    while (m_socket.hasPendingDatagrams()) {
        QByteArray packet; packet.resize(int(m_socket.pendingDatagramSize()));
        QHostAddress sender; quint16 senderPort = 0;
        const auto count = m_socket.readDatagram(packet.data(), packet.size(), &sender, &senderPort);
        if (count < 0) continue;
        if (!m_receiving) { m_receiving = true; emit receivingChanged(); }
        m_lastPacket = QString("%1 bytes from %2:%3 at %4").arg(count).arg(sender.toString())
            .arg(senderPort).arg(QDateTime::currentDateTime().toString("HH:mm:ss"));
        emit lastPacketChanged();
        setStatus("UDP datagrams received (not yet MAVLink-validated)");
    }
}
void TelemetryClient::setStatus(const QString &value) {
    if (m_status == value) return;
    m_status = value; emit statusChanged();
}

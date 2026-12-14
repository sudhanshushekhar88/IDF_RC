#pragma once
#include <QObject>
#include <QUdpSocket>
#include "MavlinkFrameParser.h"
class TelemetryClient final : public QObject {
 Q_OBJECT
 Q_PROPERTY(bool receiving READ receiving NOTIFY receivingChanged)
 Q_PROPERTY(QString status READ status NOTIFY statusChanged)
 Q_PROPERTY(QString lastPacket READ lastPacket NOTIFY lastPacketChanged)
 Q_PROPERTY(qulonglong validFrames READ validFrames NOTIFY parserStatsChanged)
 Q_PROPERTY(qulonglong rejectedFrames READ rejectedFrames NOTIFY parserStatsChanged)
public:
 explicit TelemetryClient(QObject *parent=nullptr);
 bool receiving() const { return m_receiving; }
 QString status() const { return m_status; }
 QString lastPacket() const { return m_lastPacket; }
 qulonglong validFrames() const { return m_parser.validFrames(); }
 qulonglong rejectedFrames() const { return m_parser.rejectedFrames(); }
 Q_INVOKABLE bool listen(quint16 localPort=14550);
 Q_INVOKABLE void stop();
signals:
 void receivingChanged();
 void statusChanged();
 void lastPacketChanged();
 void parserStatsChanged();
private slots:
 void readPendingDatagrams();
private:
 void setStatus(const QString &value);
 QUdpSocket m_socket;
 MavlinkFrameParser m_parser;
 bool m_receiving=false;
 QString m_status="Not connected";
 QString m_lastPacket="No valid MAVLink frames received";
};

#include "TelemetryClient.h"
#include <QDateTime>
#include <QHostAddress>
TelemetryClient::TelemetryClient(QObject *parent):QObject(parent) {
 connect(&m_socket,&QUdpSocket::readyRead,this,&TelemetryClient::readPendingDatagrams);
}
bool TelemetryClient::listen(quint16 port) {
 if(m_socket.state()==QAbstractSocket::BoundState) m_socket.close();
 const bool ok=m_socket.bind(QHostAddress::AnyIPv4,port,QUdpSocket::ShareAddress|QUdpSocket::ReuseAddressHint);
 if(!ok){setStatus(QString("UDP bind failed: %1").arg(m_socket.errorString()));return false;}
 setStatus(QString("Listening on UDP %1; waiting for CRC-validated MAVLink").arg(port));
 return true;
}
void TelemetryClient::stop() {
 m_socket.close();
 if(m_receiving){m_receiving=false;emit receivingChanged();}
 setStatus("Stopped");
}
void TelemetryClient::readPendingDatagrams() {
 while(m_socket.hasPendingDatagrams()) {
  QByteArray packet; packet.resize(int(m_socket.pendingDatagramSize()));
  QHostAddress sender; quint16 senderPort=0;
  const auto count=m_socket.readDatagram(packet.data(),packet.size(),&sender,&senderPort);
  if(count<0) continue;
  unsigned accepted=0;
  for(int i=0;i<count;++i) if(m_parser.feed(static_cast<uint8_t>(packet.at(i))).complete) ++accepted;
  emit parserStatsChanged();
  if(accepted>0) {
   if(!m_receiving){m_receiving=true;emit receivingChanged();}
   m_lastPacket=QString("%1 validated MAVLink frame(s) from %2:%3 at %4")
    .arg(accepted).arg(sender.toString()).arg(senderPort)
    .arg(QDateTime::currentDateTime().toString("HH:mm:ss"));
   emit lastPacketChanged();
   setStatus("CRC-validated MAVLink frames received");
  } else {
   setStatus("UDP data received; no complete CRC-valid MAVLink frame in datagram");
  }
 }
}
void TelemetryClient::setStatus(const QString &value) {
 if(m_status==value)return;
 m_status=value;emit statusChanged();
}

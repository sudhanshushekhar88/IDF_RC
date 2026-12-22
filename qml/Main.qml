import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

ApplicationWindow {
    visible: true
    width: 1360
    height: 850
    minimumWidth: 900
    minimumHeight: 600
    title: "IDF FLY RC"
    color: "#0b121a"
    property color panel: "#15212d"
    property color muted: "#91a4b7"
    property color accent: "#ef4444"

    header: ToolBar {
        background: Rectangle { color: "#101a24" }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            Label { text: "IDF"; color: accent; font.pixelSize: 24; font.bold: true }
            Label { text: "FLY RC"; color: "white"; font.pixelSize: 20; font.bold: true }
            Label { text: "GROUND STATION / V1"; color: muted; font.pixelSize: 10 }
            Item { Layout.fillWidth: true }
            Label {
                text: telemetry.heartbeatFresh ? "● HEARTBEAT LIVE" : "● TELEMETRY STALE"
                color: telemetry.heartbeatFresh ? accent : "#e4b66b"
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 14
        Rectangle {
            Layout.preferredWidth: 190
            Layout.fillHeight: true
            color: panel
            radius: 12
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                Label { text: "FLIGHT SYSTEM"; color: muted; font.bold: true }
                Button { text: "Vehicle Dashboard"; Layout.fillWidth: true; onClicked: pages.currentIndex = 0 }
                Button { text: "Overview"; Layout.fillWidth: true; onClicked: pages.currentIndex = 1 }
                Button { text: "Sensor Health"; Layout.fillWidth: true; onClicked: pages.currentIndex = 2 }
                Button { text: "Calibration Guide"; Layout.fillWidth: true; onClicked: pages.currentIndex = 3 }
                Button { text: "Diagnostics & Logs"; Layout.fillWidth: true; onClicked: pages.currentIndex = 4 }
                Item { Layout.fillHeight: true }
                Label { text: "INDIAN DRONE FACTORY"; color: muted; font.pixelSize: 9 }
            }
        }
        StackLayout {
            id: pages
            Layout.fillWidth: true
            Layout.fillHeight: true

            // Vehicle dashboard: telemetry-only, no control or command surfaces.
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 12
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: "VEHICLE DASHBOARD"; color: "white"; font.pixelSize: 22; font.bold: true }
                    Item { Layout.fillWidth: true }
                    Label { text: telemetry.heartbeatFresh ? "● VEHICLE ONLINE" : "● LINK / HEARTBEAT UNKNOWN"; color: telemetry.heartbeatFresh ? "#58d68d" : "#e5b76b"; font.bold: true }
                }
                GridLayout {
                    Layout.fillWidth: true
                    columns: 4
                    rowSpacing: 10
                    columnSpacing: 10
                    Repeater {
                        model: [
                            {name: "GPS POSITION", value: telemetry.gpsFresh && telemetry.positionFresh ? telemetry.latitude.toFixed(6) + "°, " + telemetry.longitude.toFixed(6) + "°" : "STALE / UNKNOWN", hint: telemetry.gpsFresh ? telemetry.gpsStatus : "Awaiting GPS"},
                            {name: "BATTERY", value: telemetry.batteryFresh ? telemetry.batteryVoltage.toFixed(2) + " V" : "STALE / UNKNOWN", hint: telemetry.batteryFresh ? (telemetry.batteryRemaining >= 0 ? telemetry.batteryRemaining + "% remaining" : telemetry.batteryCurrent.toFixed(1) + " A") : "Awaiting battery"},
                            {name: "ALTITUDE", value: telemetry.positionFresh ? telemetry.altitude.toFixed(1) + " m" : "STALE / UNKNOWN", hint: telemetry.positionFresh ? "Relative " + telemetry.relativeAltitude.toFixed(1) + " m" : "Awaiting position"},
                            {name: "GROUND SPEED", value: telemetry.positionFresh || telemetry.gpsFresh ? telemetry.groundSpeed.toFixed(1) + " m/s" : "STALE / UNKNOWN", hint: "GPS / global position"},
                            {name: "HEADING", value: telemetry.headingFresh ? telemetry.heading.toFixed(0) + "°" : "UNKNOWN", hint: telemetry.headingFresh ? "0° = North" : "No heading source"},
                            {name: "LINK QUALITY", value: telemetry.linkFresh && telemetry.linkQuality >= 0 ? telemetry.linkQuality + "%" : "UNKNOWN", hint: telemetry.linkFresh ? "Radio status" : "Awaiting RADIO_STATUS"},
                            {name: "GPS FIX", value: telemetry.gpsFresh ? telemetry.gpsFixType.toString() : "UNKNOWN", hint: telemetry.gpsFresh ? telemetry.satellites + " satellites" : "No GPS telemetry"},
                            {name: "HEARTBEAT", value: telemetry.heartbeatFresh ? "LIVE" : "STALE", hint: telemetry.heartbeatStatus}
                        ]
                        delegate: Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 104
                            color: panel
                            radius: 10
                            border.color: "#263747"
                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 12
                                Label { text: modelData.name; color: muted; font.pixelSize: 10; font.bold: true }
                                Label { text: modelData.value; color: "white"; font.pixelSize: 19; font.bold: true; elide: Text.ElideRight; Layout.fillWidth: true }
                                Label { text: modelData.hint; color: muted; font.pixelSize: 10; elide: Text.ElideRight; Layout.fillWidth: true }
                            }
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: "#101a24"
                        radius: 12
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 14
                            Label { text: "VEHICLE STATUS"; color: "white"; font.bold: true; font.pixelSize: 16 }
                            Label { text: telemetry.heartbeatStatus; color: telemetry.heartbeatFresh ? "#58d68d" : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "GPS: " + telemetry.gpsStatus; color: telemetry.gpsHealthy ? "#58d68d" : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "Compass: " + telemetry.compassStatus; color: telemetry.compassHealthy ? "#58d68d" : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "Battery: " + telemetry.batteryStatus; color: telemetry.batteryHealthy ? "#58d68d" : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "Radio: " + telemetry.linkStatus; color: telemetry.linkFresh && telemetry.linkQuality >= 60 ? "#58d68d" : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Item { Layout.fillHeight: true }
                            Label { text: "Valid frames: " + telemetry.validFrames + " · Rejected: " + telemetry.rejectedFrames; color: muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            RowLayout {
                                TextField { id: tcpHostField; Layout.preferredWidth: 150; placeholderText: "TCP host" }
                                TextField { id: tcpPortField; Layout.preferredWidth: 75; text: "5760"; validator: IntValidator { bottom: 1; top: 65535 } }
                                Button { text: "Connect TCP"; enabled: tcpHostField.text.trim().length > 0 && tcpPortField.acceptableInput; onClicked: telemetry.connectTcp(tcpHostField.text, Number(tcpPortField.text)) }
                                Button { text: "Listen UDP :14550"; onClicked: telemetry.listen(14550) }
                                Button { text: "Stop"; onClicked: telemetry.stop() }
                            }
                        }
                    }
                    Rectangle {
                        Layout.preferredWidth: 380
                        Layout.fillHeight: true
                        color: "#241d18"
                        radius: 12
                        border.color: "#684a2d"
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 14
                            Label { text: "WARNINGS"; color: "#f0c27b"; font.bold: true; font.pixelSize: 16 }
                            Label {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                text: telemetry.warningSummary
                                color: "#f2d5aa"
                                wrapMode: Text.Wrap
                                verticalAlignment: Text.AlignTop
                            }
                            Label { text: "Read-only telemetry indicators. Verify controller status before flight."; color: "#c6a98a"; font.pixelSize: 10; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Label { text: "FLIGHT OVERVIEW"; color: "white"; font.pixelSize: 21; font.bold: true }
                GridLayout {
                    Layout.fillWidth: true
                    columns: 4
                    Repeater {
                        model: [["GPS FIX", telemetry.gpsFresh ? telemetry.gpsStatus : "STALE"], ["ALTITUDE", telemetry.positionFresh ? telemetry.altitude.toFixed(1) + " m" : "—"], ["GROUND SPEED", telemetry.positionFresh ? telemetry.groundSpeed.toFixed(1) + " m/s" : "—"], ["BATTERY", telemetry.batteryFresh ? telemetry.batteryVoltage.toFixed(2) + " V" : "—"]]
                        delegate: Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 86
                            radius: 10
                            color: panel
                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                Label { text: modelData[0]; color: muted; font.pixelSize: 10 }
                                Label { text: modelData[1]; color: "white"; font.pixelSize: 17; font.bold: true }
                            }
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 12
                        color: "#070d13"
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            Label { text: "RTSP VIDEO PREVIEW"; color: muted; font.bold: true }
                            VideoOutput { id: videoOutput; Layout.fillWidth: true; Layout.fillHeight: true }
                            RowLayout {
                                Layout.fillWidth: true
                                TextField { id: streamUrl; Layout.fillWidth: true; placeholderText: "rtsp://host:port/path" }
                                Button { text: "Play"; onClicked: { player.source = streamUrl.text; player.play() } }
                                Button { text: "Stop"; onClicked: player.stop() }
                            }
                        }
                    }
                    Rectangle {
                        Layout.preferredWidth: 330
                        Layout.fillHeight: true
                        radius: 12
                        color: panel
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 14
                            Label { text: "FLIGHT CONTROLLER"; color: "white"; font.bold: true; font.pixelSize: 16 }
                            Label { text: telemetry.heartbeatStatus; color: telemetry.heartbeatHealthy ? accent : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "GPS: " + telemetry.gpsStatus; color: telemetry.gpsHealthy ? accent : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "Compass: " + telemetry.compassStatus; color: telemetry.compassHealthy ? accent : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "Battery: " + telemetry.batteryStatus; color: telemetry.batteryHealthy ? accent : "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "Position: " + (telemetry.positionFresh ? telemetry.latitude.toFixed(6) + ", " + telemetry.longitude.toFixed(6) : "stale"); color: "white"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            Label { text: "Valid frames: " + telemetry.validFrames + " · Rejected: " + telemetry.rejectedFrames; color: muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
                            RowLayout {
                                TextField { id: tcpHostField2; Layout.preferredWidth: 130; placeholderText: "TCP host" }
                                TextField { id: tcpPortField2; Layout.preferredWidth: 70; text: "5760"; validator: IntValidator { bottom: 1; top: 65535 } }
                                Button { text: "Connect TCP"; enabled: tcpHostField2.text.trim().length > 0 && tcpPortField2.acceptableInput; onClicked: telemetry.connectTcp(tcpHostField2.text, Number(tcpPortField2.text)) }
                                Button { text: "Listen UDP :14550"; onClicked: telemetry.listen(14550) }
                                Button { text: "Stop"; onClicked: telemetry.stop() }
                            }
                        }
                    }
                }
            }
            Rectangle {
                color: panel
                radius: 12
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    Label { text: "LIVE SENSOR HEALTH"; color: "white"; font.pixelSize: 22; font.bold: true }
                    Label { text: "Status is derived only from CRC-validated MAVLink messages. Missing or stale fields are never shown as healthy."; color: "#e5b76b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    Label { text: "GNSS"; color: muted; font.bold: true }
                    Label { text: telemetry.gpsStatus; color: telemetry.gpsHealthy ? accent : "#e5b76b"; font.pixelSize: 20 }
                    Label { text: "Fix type: " + telemetry.gpsFixType + " · Satellites: " + telemetry.satellites; color: "white" }
                    Label { text: "Compass / magnetometer"; color: muted; font.bold: true }
                    Label { text: telemetry.compassStatus; color: telemetry.compassHealthy ? accent : "#e5b76b"; font.pixelSize: 20; wrapMode: Text.Wrap }
                    Label { text: "Controller heartbeat"; color: muted; font.bold: true }
                    Label { text: telemetry.heartbeatStatus; color: telemetry.heartbeatHealthy ? accent : "#e5b76b"; font.pixelSize: 18; wrapMode: Text.Wrap }
                    Label { text: "Battery"; color: muted; font.bold: true }
                    Label { text: telemetry.batteryStatus; color: telemetry.batteryHealthy ? accent : "#e5b76b"; font.pixelSize: 18 }
                    Item { Layout.fillHeight: true }
                }
            }
            Loader { Layout.fillWidth: true; Layout.fillHeight: true; source: "qrc:/qml/SensorCalibration.qml" }
            Rectangle {
                color: panel
                radius: 12
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    Label { text: "DIAGNOSTICS & FLIGHT LOG"; color: "white"; font.pixelSize: 22; font.bold: true }
                    Label { text: telemetry.status; color: accent; wrapMode: Text.Wrap }
                    Label { text: telemetry.lastPacket; color: "white"; wrapMode: Text.Wrap }
                    Label { text: "Valid MAVLink frames: " + telemetry.validFrames; color: accent }
                    Label { text: "Rejected MAVLink frames: " + telemetry.rejectedFrames; color: "#e5b76b" }
                    Label { text: "JSONL log file"; color: muted; font.bold: true }
                    TextArea { text: telemetry.logPath; readOnly: true; selectByMouse: true; Layout.fillWidth: true; wrapMode: Text.Wrap }
                    Label { text: "Each CRC-valid MAVLink message appends a timestamped telemetry snapshot. The log remains on this device."; color: muted; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
    MediaPlayer { id: player; videoOutput: videoOutput; audioOutput: AudioOutput {} }
}

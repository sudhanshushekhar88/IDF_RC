import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
ApplicationWindow {
    visible: true; width: 1360; height: 850; minimumWidth: 900; minimumHeight: 600
    title: "IDF FLY RC"; color: "#0b121a"
    property color panel: "#15212d"
    property color muted: "#91a4b7"
    property color accent: "#39d6a2"
    header: ToolBar {
        background: Rectangle { color: "#101a24" }
        RowLayout {
            anchors.fill: parent; anchors.leftMargin: 18; anchors.rightMargin: 18
            Label { text: "IDF"; color: accent; font.pixelSize: 24; font.bold: true }
            Label { text: "FLY RC"; color: "white"; font.pixelSize: 20; font.bold: true }
            Label { text: "GROUND STATION / V1"; color: muted; font.pixelSize: 10 }
            Item { Layout.fillWidth: true }
            Label { text: telemetry.receiving ? "● UDP DATA RECEIVED" : "● OFFLINE"; color: telemetry.receiving ? accent : "#e4b66b" }
        }
    }
    RowLayout {
        anchors.fill: parent; anchors.margins: 14; spacing: 14
        Rectangle {
            Layout.preferredWidth: 190; Layout.fillHeight: true; color: panel; radius: 12
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 12
                Label { text: "FLIGHT SYSTEM"; color: muted; font.bold: true }
                Repeater {
                    model: ["Overview","Live Video","Map","Telemetry","Flight Logs","Diagnostics"]
                    delegate: Button { Layout.fillWidth: true; text: modelData; flat: true }
                }
                Item { Layout.fillHeight: true }
                Label { text: "INDIAN DRONE FACTORY"; color: muted; font.pixelSize: 9 }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true
            Label { text: "FLIGHT OVERVIEW"; color: "white"; font.pixelSize: 21; font.bold: true }
            GridLayout {
                Layout.fillWidth: true; columns: 4
                Repeater {
                    model: [["GPS FIX","—"],["ALTITUDE","—"],["GROUND SPEED","—"],["BATTERY","—"]]
                    delegate: Rectangle {
                        Layout.fillWidth: true; Layout.preferredHeight: 86; radius: 10; color: panel
                        Column { anchors.fill: parent; anchors.margins: 12
                            Label { text: modelData[0]; color: muted; font.pixelSize: 10 }
                            Label { text: modelData[1]; color: "white"; font.pixelSize: 24; font.bold: true }
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true; Layout.fillHeight: true
                Rectangle {
                    Layout.fillWidth: true; Layout.fillHeight: true; radius: 12; color: "#070d13"
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 12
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
                    Layout.preferredWidth: 290; Layout.fillHeight: true; radius: 12; color: panel
                    ColumnLayout {
                        anchors.fill: parent; anchors.margins: 14
                        Label { text: "CONNECTION"; color: "white"; font.bold: true; font.pixelSize: 16 }
                        Label { text: telemetry.status; color: accent; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        Label { text: telemetry.lastPacket; color: "white"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                        RowLayout {
                            Button { text: "Listen :14550"; onClicked: telemetry.listen(14550) }
                            Button { text: "Stop"; onClicked: telemetry.stop() }
                        }
                        Item { Layout.fillHeight: true }
                        Label { text: "STARTER BUILD — datagram monitor only. No decoded telemetry is displayed as live."; color: "#e4b66b"; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    }
                }
            }
        }
    }
    MediaPlayer { id: player; videoOutput: videoOutput; audioOutput: AudioOutput {} }
}

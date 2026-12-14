import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia

ApplicationWindow {
 visible:true; width:1360; height:850; minimumWidth:900; minimumHeight:600
 title:"IDF FLY RC"; color:"#0b121a"
 property color panel:"#15212d"
 property color muted:"#91a4b7"
 property color accent:"#39d6a2"
 header:ToolBar {
  background:Rectangle{color:"#101a24"}
  RowLayout {
   anchors.fill:parent; anchors.leftMargin:18; anchors.rightMargin:18
   Label{text:"IDF";color:accent;font.pixelSize:24;font.bold:true}
   Label{text:"FLY RC";color:"white";font.pixelSize:20;font.bold:true}
   Label{text:"GROUND STATION / V1";color:muted;font.pixelSize:10}
   Item{Layout.fillWidth:true}
   Label{text:telemetry.heartbeatFresh?"● HEARTBEAT LIVE":"● TELEMETRY STALE";color:telemetry.heartbeatFresh?accent:"#e4b66b"}
  }
 }
 RowLayout {
  anchors.fill:parent; anchors.margins:14; spacing:14
  Rectangle {
   Layout.preferredWidth:190; Layout.fillHeight:true; color:panel; radius:12
   ColumnLayout {
    anchors.fill:parent; anchors.margins:12
    Label{text:"FLIGHT SYSTEM";color:muted;font.bold:true}
    Button{text:"Overview";Layout.fillWidth:true;onClicked:pages.currentIndex=0}
    Button{text:"Sensor Health";Layout.fillWidth:true;onClicked:pages.currentIndex=1}
    Button{text:"Calibration Guide";Layout.fillWidth:true;onClicked:pages.currentIndex=2}
    Button{text:"Diagnostics & Logs";Layout.fillWidth:true;onClicked:pages.currentIndex=3}
    Item{Layout.fillHeight:true}
    Label{text:"INDIAN DRONE FACTORY";color:muted;font.pixelSize:9}
   }
  }
  StackLayout {
   id:pages; Layout.fillWidth:true; Layout.fillHeight:true
   ColumnLayout {
    Layout.fillWidth:true; Layout.fillHeight:true
    Label{text:"FLIGHT OVERVIEW";color:"white";font.pixelSize:21;font.bold:true}
    GridLayout {
     Layout.fillWidth:true; columns:4
     Repeater {
      model:[["GPS FIX",telemetry.gpsFresh?telemetry.gpsStatus:"STALE"],["ALTITUDE",telemetry.positionFresh?telemetry.altitude.toFixed(1)+" m":"—"],["GROUND SPEED",telemetry.positionFresh?telemetry.groundSpeed.toFixed(1)+" m/s":"—"],["BATTERY",telemetry.batteryFresh?telemetry.batteryVoltage.toFixed(2)+" V":"—"]]
      delegate:Rectangle {
       Layout.fillWidth:true; Layout.preferredHeight:86; radius:10; color:panel
       Column{anchors.fill:parent;anchors.margins:12
        Label{text:modelData[0];color:muted;font.pixelSize:10}
        Label{text:modelData[1];color:"white";font.pixelSize:17;font.bold:true}
       }
      }
     }
    }
    RowLayout {
     Layout.fillWidth:true; Layout.fillHeight:true
     Rectangle {
      Layout.fillWidth:true; Layout.fillHeight:true; radius:12; color:"#070d13"
      ColumnLayout {
       anchors.fill:parent; anchors.margins:12
       Label{text:"RTSP VIDEO PREVIEW";color:muted;font.bold:true}
       VideoOutput{id:videoOutput;Layout.fillWidth:true;Layout.fillHeight:true}
       RowLayout {
        Layout.fillWidth:true
        TextField{id:streamUrl;Layout.fillWidth:true;placeholderText:"rtsp://host:port/path"}
        Button{text:"Play";onClicked:{player.source=streamUrl.text;player.play()}}
        Button{text:"Stop";onClicked:player.stop()}
       }
      }
     }
     Rectangle {
      Layout.preferredWidth:330; Layout.fillHeight:true; radius:12; color:panel
      ColumnLayout {
       anchors.fill:parent; anchors.margins:14
       Label{text:"FLIGHT CONTROLLER";color:"white";font.bold:true;font.pixelSize:16}
       Label{text:telemetry.heartbeatStatus;color:telemetry.heartbeatFresh?accent:"#e5b76b";wrapMode:Text.Wrap;Layout.fillWidth:true}
       Label{text:"GPS: "+telemetry.gpsStatus;color:telemetry.gpsFresh?accent:"#e5b76b";wrapMode:Text.Wrap;Layout.fillWidth:true}
       Label{text:"Compass: "+telemetry.compassStatus;color:telemetry.compassStatus.indexOf("HEALTHY")>=0?accent:"#e5b76b";wrapMode:Text.Wrap;Layout.fillWidth:true}
       Label{text:"Battery: "+telemetry.batteryStatus;color:telemetry.batteryFresh?accent:"#e5b76b";wrapMode:Text.Wrap;Layout.fillWidth:true}
       Label{text:"Position: "+(telemetry.positionFresh?telemetry.latitude.toFixed(6)+", "+telemetry.longitude.toFixed(6):"stale");color:"white";wrapMode:Text.Wrap;Layout.fillWidth:true}
       Label{text:"Valid frames: "+telemetry.validFrames+" · Rejected: "+telemetry.rejectedFrames;color:muted;wrapMode:Text.Wrap;Layout.fillWidth:true}
       RowLayout {
        Button{text:"Listen :14550";onClicked:telemetry.listen(14550)}
        Button{text:"Stop";onClicked:telemetry.stop()}
       }
      }
     }
    }
   }
   Rectangle {
    color:panel;radius:12
    ColumnLayout {
     anchors.fill:parent;anchors.margins:20
     Label{text:"LIVE SENSOR HEALTH";color:"white";font.pixelSize:22;font.bold:true}
     Label{text:"Status is derived only from CRC-validated MAVLink messages. Missing or stale fields are never shown as healthy.";color:"#e5b76b";wrapMode:Text.Wrap;Layout.fillWidth:true}
     Label{text:"GNSS";color:muted;font.bold:true}
     Label{text:telemetry.gpsStatus;color:telemetry.gpsFresh?accent:"#e5b76b";font.pixelSize:20}
     Label{text:"Fix type: "+telemetry.gpsFixType+" · Satellites: "+telemetry.satellites;color:"white"}
     Label{text:"Compass / magnetometer";color:muted;font.bold:true}
     Label{text:telemetry.compassStatus;color:telemetry.compassStatus.indexOf("HEALTHY")>=0?accent:"#e5b76b";font.pixelSize:20;wrapMode:Text.Wrap}
     Label{text:"Controller heartbeat";color:muted;font.bold:true}
     Label{text:telemetry.heartbeatStatus;color:telemetry.heartbeatFresh?accent:"#e5b76b";font.pixelSize:18;wrapMode:Text.Wrap}
     Label{text:"Battery";color:muted;font.bold:true}
     Label{text:telemetry.batteryStatus;color:telemetry.batteryFresh?accent:"#e5b76b";font.pixelSize:18}
     Item{Layout.fillHeight:true}
    }
   }
   Loader { Layout.fillWidth:true; Layout.fillHeight:true; source:"qrc:/qml/SensorCalibration.qml" }
   Rectangle {
    color:panel;radius:12
    ColumnLayout {
     anchors.fill:parent;anchors.margins:20
     Label{text:"DIAGNOSTICS & FLIGHT LOG";color:"white";font.pixelSize:22;font.bold:true}
     Label{text:telemetry.status;color:accent;wrapMode:Text.Wrap}
     Label{text:telemetry.lastPacket;color:"white";wrapMode:Text.Wrap}
     Label{text:"Valid MAVLink frames: "+telemetry.validFrames;color:accent}
     Label{text:"Rejected MAVLink frames: "+telemetry.rejectedFrames;color:"#e5b76b"}
     Label{text:"JSONL log file";color:muted;font.bold:true}
     TextArea{text:telemetry.logPath;readOnly:true;selectByMouse:true;Layout.fillWidth:true;wrapMode:Text.Wrap}
     Label{text:"Each CRC-valid MAVLink message appends a timestamped telemetry snapshot. The log remains on this device.";color:muted;wrapMode:Text.Wrap;Layout.fillWidth:true}
     Item{Layout.fillHeight:true}
    }
   }
  }
 }
 MediaPlayer{id:player;videoOutput:videoOutput;audioOutput:AudioOutput{}}
}

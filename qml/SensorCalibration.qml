import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
 id: root
 color:"#101a24"; radius:12
 property int gpsStep:0
 property int compassStep:0
 property bool gpsConfirmed:false
 property bool compassConfirmed:false
 function gpsTitle(){return ["Prepare location","Acquire satellite fix","Check signal quality","Review readiness"][gpsStep]}
 function gpsText(){return [
  "Move outdoors to an open area with a clear view of the sky. Keep the aircraft stationary.",
  "Wait for the flight controller to report a GNSS fix. The screen reads live GPS_RAW_INT data when available.",
  "Review the controller's reported fix type and satellite count. A valid fix is not a substitute for a site-specific accuracy check.",
  "Proceed only when the controller reports a stable, valid position and no GNSS warning."
 ][gpsStep]}
 function compassTitle(){return ["Prepare the environment","Follow controller procedure","Check compass health","Review readiness"][compassStep]}
 function compassText(){return [
  "Move away from vehicles, steel structures, magnets, speakers and high-current wiring.",
  "If the flight controller requests calibration, follow its manufacturer-approved on-device procedure. This app does not initiate calibration.",
  "Review the controller's SYS_STATUS magnetometer present, enabled and health flags. These flags indicate reported health, not calibration completion.",
  "Proceed only when the controller reports healthy compass status and the manufacturer's calibration procedure is complete. Abort if interference persists."
 ][compassStep]}
 ColumnLayout {
  anchors.fill:parent; anchors.margins:22; spacing:14
  RowLayout {
   Layout.fillWidth:true
   Label{text:"SENSOR CALIBRATION";color:"white";font.pixelSize:22;font.bold:true}
   Item{Layout.fillWidth:true}
   Label{text:"LIVE STATUS + OPERATOR GUIDE";color:"#91a4b7";font.pixelSize:10}
  }
  Label {
   text:"Live status is read-only. Calibration is performed using the flight controller's documented procedure; no calibration command is sent by this application."
   color:"#e5b76b";wrapMode:Text.Wrap;Layout.fillWidth:true
  }
  TabBar {
   id:tabs;Layout.fillWidth:true
   TabButton{text:"GPS / GNSS"}
   TabButton{text:"Compass"}
  }
  StackLayout {
   Layout.fillWidth:true;Layout.fillHeight:true;currentIndex:tabs.currentIndex
   Rectangle {
    color:"#152431";radius:12
    RowLayout {
     anchors.fill:parent;anchors.margins:20;spacing:22
     ColumnLayout {
      Layout.preferredWidth:190
      Item {
       Layout.preferredWidth:170;Layout.preferredHeight:170
       Rectangle{anchors.centerIn:parent;width:150;height:150;radius:75;color:"transparent";border.color:"#29475a";border.width:2}
       Repeater {model:12;delegate:Rectangle{width:3;height:10;radius:2;color:"#ef4444";x:83+Math.cos(index*Math.PI/6)*69-width/2;y:83+Math.sin(index*Math.PI/6)*69-height/2}}
       Rectangle {
         width: 66; height: 66; radius: 33
         anchors.centerIn: parent
         color: "#3a2028"; border.color: "#ef4444"; border.width: 2
         Label { anchors.centerIn: parent; text: "GPS"; color: "white"; font.bold: true }
         RotationAnimation on rotation { from: 0; to: 360; duration: 6500; loops: Animation.Infinite }
        }
      }
      Label{text:"GNSS ACQUISITION";color:"#91a4b7";font.bold:true;Layout.alignment:Qt.AlignHCenter}
      Label{text:"Decorative animation";color:"#91a4b7";font.pixelSize:10;Layout.alignment:Qt.AlignHCenter}
     }
     ColumnLayout {
      Layout.fillWidth:true
      Label{text:"Live: "+telemetry.gpsStatus;color:telemetry.gpsHealthy?"#ef4444":"#e5b76b";font.bold:true;wrapMode:Text.Wrap;Layout.fillWidth:true}
      Label{text:"Step "+(gpsStep+1)+" of 4";color:"#ef4444";font.bold:true}
      Label{text:root.gpsTitle();color:"white";font.pixelSize:21;font.bold:true;wrapMode:Text.Wrap}
      Label{text:root.gpsText();color:"#c4d1dc";wrapMode:Text.Wrap;Layout.fillWidth:true}
      ProgressBar{Layout.fillWidth:true;from:0;to:4;value:gpsStep+1}
      RowLayout {
       Button{text:"Previous";enabled:gpsStep>0;onClicked:gpsStep--}
       Button{text:gpsStep===3?"Acknowledge guide":"Next step";onClicked:if(gpsStep<3)gpsStep++;else gpsConfirmed=true}
       Button{text:"Reset";onClicked:{gpsStep=0;gpsConfirmed=false}}
      }
      Label{visible:gpsConfirmed;text:"Guide acknowledged. Confirm actual readiness from controller telemetry and operating procedures.";color:"#e5b76b";wrapMode:Text.Wrap;Layout.fillWidth:true}
      Item{Layout.fillHeight:true}
     }
    }
   }
   Rectangle {
    color:"#152431";radius:12
    RowLayout {
     anchors.fill:parent;anchors.margins:20;spacing:22
     ColumnLayout {
      Layout.preferredWidth:190
      Item {
       Layout.preferredWidth:170;Layout.preferredHeight:170
       Rectangle{anchors.centerIn:parent;width:150;height:150;radius:75;color:"transparent";border.color:"#29475a";border.width:2}
       Label{text:"N";color:"#e5b76b";font.bold:true;anchors.horizontalCenter:parent.horizontalCenter;y:2}
       Rectangle {
         width: 8; height: 120; radius: 4
         anchors.centerIn: parent
         color: "transparent"
         Rectangle { width: 6; height: 56; radius: 3; anchors.horizontalCenter: parent.horizontalCenter; y: 2; color: "#e5b76b" }
         Rectangle { width: 6; height: 56; radius: 3; anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; color: "#ef4444" }
         RotationAnimation on rotation { from: 0; to: 360; duration: 9000; loops: Animation.Infinite }
        }
      }
      Label{text:"COMPASS ORIENTATION";color:"#91a4b7";font.bold:true;Layout.alignment:Qt.AlignHCenter}
      Label{text:"Illustrative animation";color:"#91a4b7";font.pixelSize:10;Layout.alignment:Qt.AlignHCenter}
     }
     ColumnLayout {
      Layout.fillWidth:true
      Label{text:"Live: "+telemetry.compassStatus;color:telemetry.compassHealthy?"#ef4444":"#e5b76b";font.bold:true;wrapMode:Text.Wrap;Layout.fillWidth:true}
      Label{text:"Step "+(compassStep+1)+" of 4";color:"#ef4444";font.bold:true}
      Label{text:root.compassTitle();color:"white";font.pixelSize:21;font.bold:true;wrapMode:Text.Wrap}
      Label{text:root.compassText();color:"#c4d1dc";wrapMode:Text.Wrap;Layout.fillWidth:true}
      ProgressBar{Layout.fillWidth:true;from:0;to:4;value:compassStep+1}
      RowLayout {
       Button{text:"Previous";enabled:compassStep>0;onClicked:compassStep--}
       Button{text:compassStep===3?"Acknowledge guide":"Next step";onClicked:if(compassStep<3)compassStep++;else compassConfirmed=true}
       Button{text:"Reset";onClicked:{compassStep=0;compassConfirmed=false}}
      }
      Label{visible:compassConfirmed;text:"Guide acknowledged. Controller health flags do not prove calibration completion.";color:"#e5b76b";wrapMode:Text.Wrap;Layout.fillWidth:true}
      Item{Layout.fillHeight:true}
     }
    }
   }
  }
 }
}

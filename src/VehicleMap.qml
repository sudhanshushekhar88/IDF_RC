import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property color panel: "#15212d"
    property color muted: "#91a4b7"
    property color accent: "#ef4444"
    property int zoomLevel: 14
    property real centerLatitude: mapController.homePointSet ? mapController.homeLatitude : (telemetry.positionFresh ? telemetry.latitude : 0.0)
    property real centerLongitude: mapController.homePointSet ? mapController.homeLongitude : (telemetry.positionFresh ? telemetry.longitude : 0.0)
    property bool followVehicle: true
    property var tileEntries: []

    function clamp(value, low, high) {
        return Math.max(low, Math.min(high, value))
    }

    function worldPixel(latitude, longitude, zoom) {
        var count = Math.pow(2, zoom)
        var lat = clamp(latitude, -85.05112878, 85.05112878)
        var sinLat = Math.sin(lat * Math.PI / 180.0)
        var worldSize = 256.0 * count
        return {
            x: (longitude + 180.0) / 360.0 * worldSize,
            y: (0.5 - Math.log((1.0 + sinLat) / (1.0 - sinLat)) / (4.0 * Math.PI)) * worldSize
        }
    }

    function coordinateFromWorld(x, y, zoom) {
        var worldSize = 256.0 * Math.pow(2, zoom)
        var wrappedX = ((x % worldSize) + worldSize) % worldSize
        var clippedY = clamp(y, 0, worldSize)
        return {
            latitude: Math.atan(Math.sinh(Math.PI * (1.0 - 2.0 * clippedY / worldSize))) * 180.0 / Math.PI,
            longitude: wrappedX / worldSize * 360.0 - 180.0
        }
    }

    function pixelForCoordinate(latitude, longitude) {
        var center = worldPixel(centerLatitude, centerLongitude, zoomLevel)
        var point = worldPixel(latitude, longitude, zoomLevel)
        var worldSize = 256.0 * Math.pow(2, zoomLevel)
        var dx = point.x - center.x
        if (dx > worldSize / 2.0) dx -= worldSize
        if (dx < -worldSize / 2.0) dx += worldSize
        return {
            x: mapViewport.width / 2.0 + dx,
            y: mapViewport.height / 2.0 + point.y - center.y
        }
    }

    function panBy(dx, dy) {
        var center = worldPixel(centerLatitude, centerLongitude, zoomLevel)
        var next = coordinateFromWorld(center.x - dx, center.y - dy, zoomLevel)
        followVehicle = false
        centerLatitude = next.latitude
        centerLongitude = next.longitude
    }

    function rebuildTiles() {
        if (mapViewport.width <= 0 || mapViewport.height <= 0 ||
                !mapController.offlineMapDirectory || mapController.offlineMapDirectory.length === 0) {
            tileEntries = []
            return
        }
        var count = Math.pow(2, zoomLevel)
        var center = worldPixel(centerLatitude, centerLongitude, zoomLevel)
        var firstX = Math.floor((center.x - mapViewport.width / 2.0) / 256.0)
        var firstY = Math.floor((center.y - mapViewport.height / 2.0) / 256.0)
        var columns = Math.ceil(mapViewport.width / 256.0) + 2
        var rows = Math.ceil(mapViewport.height / 256.0) + 2
        var entries = []
        for (var row = 0; row < rows; ++row) {
            var tileY = firstY + row
            if (tileY < 0 || tileY >= count) continue
            for (var column = 0; column < columns; ++column) {
                var displayX = firstX + column
                var requestX = ((displayX % count) + count) % count
                entries.push({
                    key: zoomLevel + "/" + requestX + "/" + tileY + "/" + displayX,
                    zoom: zoomLevel,
                    x: requestX,
                    y: tileY,
                    left: displayX * 256.0 - center.x + mapViewport.width / 2.0,
                    top: tileY * 256.0 - center.y + mapViewport.height / 2.0
                })
            }
        }
        tileEntries = entries
    }

    function centerOnVehicle() {
        if (!telemetry.positionFresh) return
        followVehicle = true
        centerLatitude = telemetry.latitude
        centerLongitude = telemetry.longitude
    }

    function centerOnHome() {
        if (!mapController.homePointSet) return
        followVehicle = false
        centerLatitude = mapController.homeLatitude
        centerLongitude = mapController.homeLongitude
    }

    onCenterLatitudeChanged: {
        rebuildTiles()
        trackCanvas.requestPaint()
    }
    onCenterLongitudeChanged: {
        rebuildTiles()
        trackCanvas.requestPaint()
    }
    onZoomLevelChanged: {
        rebuildTiles()
        trackCanvas.requestPaint()
    }
    onWidthChanged: rebuildTiles()
    onHeightChanged: rebuildTiles()

    Component.onCompleted: {
        if (mapController.homePointSet) {
            centerLatitude = mapController.homeLatitude
            centerLongitude = mapController.homeLongitude
        } else if (telemetry.positionFresh) {
            centerLatitude = telemetry.latitude
            centerLongitude = telemetry.longitude
        }
        rebuildTiles()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: "OFFLINE VEHICLE MAP"
                color: "white"
                font.pixelSize: 22
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            Button {
                text: followVehicle ? "FOLLOWING VEHICLE" : "FOLLOW VEHICLE"
                enabled: telemetry.positionFresh
                onClicked: root.centerOnVehicle()
            }
            Button {
                text: "−"
                onClicked: root.zoomLevel = Math.max(2, root.zoomLevel - 1)
            }
            Label {
                text: "Z" + root.zoomLevel
                color: "white"
                font.bold: true
            }
            Button {
                text: "+"
                onClicked: root.zoomLevel = Math.min(19, root.zoomLevel + 1)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: telemetry.positionFresh
                      ? "LIVE POSITION  " + telemetry.latitude.toFixed(6) + ", " + telemetry.longitude.toFixed(6)
                      : "LIVE POSITION  STALE / UNAVAILABLE"
                color: telemetry.positionFresh ? "#58d68d" : "#e5b76b"
                font.pixelSize: 11
                font.bold: true
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "SET HOME HERE"
                enabled: telemetry.positionFresh
                onClicked: {
                    if (mapController.setHomePoint(telemetry.latitude, telemetry.longitude))
                        root.centerOnHome()
                }
            }
            Button {
                text: "CENTER HOME"
                enabled: mapController.homePointSet
                onClicked: root.centerOnHome()
            }
            Button {
                text: "CLEAR HOME"
                enabled: mapController.homePointSet
                onClicked: mapController.clearHomePoint()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            TextField {
                id: directoryField
                Layout.fillWidth: true
                placeholderText: "Offline tiles folder path (XYZ layout: z/x/y.png, .jpg, .jpeg or .webp)"
                text: mapController.offlineMapDirectory
                selectByMouse: true
            }
            Button {
                text: "LOAD TILE FOLDER"
                onClicked: mapController.setOfflineMapDirectory(directoryField.text)
            }
            Button {
                text: "CLEAR TRACK"
                enabled: mapController.trackPointCount > 0
                onClicked: mapController.clearTrackHistory()
            }
        }

        Rectangle {
            id: mapViewport
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            color: "#09131d"
            border.color: "#304252"
            radius: 10

            Repeater {
                model: root.tileEntries
                delegate: Image {
                    required property var modelData
                    x: modelData.left
                    y: modelData.top
                    width: 256
                    height: 256
                    asynchronous: true
                    cache: false
                    smooth: false
                    fillMode: Image.Stretch
                    source: "image://offlineTiles/" + modelData.zoom + "/" +
                            modelData.x + "/" + modelData.y + "?revision=" + mapController.mapRevision
                }
            }

            Canvas {
                id: trackCanvas
                anchors.fill: parent
                renderStrategy: Canvas.Cooperative
                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    var points = mapController.trackPoints
                    var currentSession = ""
                    var pathOpen = false
                    ctx.lineWidth = 3
                    ctx.lineCap = "round"
                    ctx.lineJoin = "round"
                    ctx.strokeStyle = "#f2bc61"
                    for (var i = 0; i < points.length; ++i) {
                        var point = points[i]
                        var pixel = root.pixelForCoordinate(point.latitude, point.longitude)
                        var session = point.sessionId || "legacy"
                        if (!pathOpen || session !== currentSession) {
                            if (pathOpen) ctx.stroke()
                            ctx.beginPath()
                            ctx.moveTo(pixel.x, pixel.y)
                            currentSession = session
                            pathOpen = true
                        } else {
                            ctx.lineTo(pixel.x, pixel.y)
                        }
                    }
                    if (pathOpen) ctx.stroke()
                }
            }

            MouseArea {
                anchors.fill: parent
                z: 2
                preventStealing: true
                property real previousX: 0
                property real previousY: 0
                onPressed: function(mouse) {
                    previousX = mouse.x
                    previousY = mouse.y
                    root.followVehicle = false
                }
                onPositionChanged: function(mouse) {
                    if (!pressed) return
                    root.panBy(mouse.x - previousX, mouse.y - previousY)
                    previousX = mouse.x
                    previousY = mouse.y
                }
                onWheel: function(wheel) {
                    root.zoomLevel = wheel.angleDelta.y > 0
                            ? Math.min(19, root.zoomLevel + 1)
                            : Math.max(2, root.zoomLevel - 1)
                    wheel.accepted = true
                }
            }

            Rectangle {
                id: homeMarker
                width: 18
                height: 18
                radius: 9
                color: "#f2bc61"
                border.color: "#fff3d0"
                border.width: 2
                z: 3
                visible: mapController.homePointSet
                x: root.pixelForCoordinate(mapController.homeLatitude, mapController.homeLongitude).x - width / 2
                y: root.pixelForCoordinate(mapController.homeLatitude, mapController.homeLongitude).y - height / 2
                Label {
                    anchors.left: parent.right
                    anchors.leftMargin: 5
                    anchors.verticalCenter: parent.verticalCenter
                    text: "HOME"
                    color: "#f2bc61"
                    font.pixelSize: 10
                    font.bold: true
                }
            }

            Rectangle {
                id: vehicleMarker
                width: 20
                height: 20
                radius: 10
                color: "#42d392"
                border.color: "white"
                border.width: 2
                z: 4
                visible: telemetry.positionFresh
                x: root.pixelForCoordinate(telemetry.latitude, telemetry.longitude).x - width / 2
                y: root.pixelForCoordinate(telemetry.latitude, telemetry.longitude).y - height / 2
                Label {
                    anchors.left: parent.right
                    anchors.leftMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    text: "VEHICLE"
                    color: "#8af0bf"
                    font.pixelSize: 10
                    font.bold: true
                }
            }

            Column {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.margins: 10
                spacing: 4
                Rectangle {
                    width: 220
                    height: 28
                    radius: 5
                    color: "#d9111b25"
                    Label {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        verticalAlignment: Text.AlignVCenter
                        text: "TRACK POINTS  " + mapController.trackPointCount
                        color: "white"
                        font.pixelSize: 10
                    }
                }
                Rectangle {
                    width: 220
                    height: 28
                    radius: 5
                    color: "#d9111b25"
                    Label {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        verticalAlignment: Text.AlignVCenter
                        text: mapController.homePointSet
                              ? "HOME  " + mapController.homeLatitude.toFixed(5) + ", " + mapController.homeLongitude.toFixed(5)
                              : "HOME  NOT SET"
                        color: "#f2bc61"
                        font.pixelSize: 10
                    }
                }
            }

            Rectangle {
                anchors.centerIn: parent
                width: Math.min(parent.width - 40, 520)
                height: 88
                radius: 8
                color: "#e9121d29"
                visible: mapController.offlineMapDirectory.length === 0
                Column {
                    anchors.centerIn: parent
                    spacing: 6
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "NO OFFLINE MAP TILES LOADED"
                        color: "white"
                        font.bold: true
                    }
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Enter a folder containing XYZ raster tiles above. Online tile fetching is disabled."
                        color: "#c3d0dc"
                        wrapMode: Text.Wrap
                        width: 470
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: mapController.mapStatus
                color: "#c2cfdb"
                font.pixelSize: 10
                wrapMode: Text.Wrap
            }
            Label {
                text: mapController.trackHistoryPath
                color: muted
                font.pixelSize: 9
                elide: Text.ElideMiddle
                Layout.maximumWidth: 260
            }
        }
        Label {
            Layout.fillWidth: true
            text: "Local-only track history · no routes or target markers · use offline tile data only with its required licence and attribution."
            color: muted
            font.pixelSize: 9
            wrapMode: Text.Wrap
        }
    }

    Connections {
        target: telemetry
        function onTelemetryChanged() {
            if (root.followVehicle && telemetry.positionFresh) {
                root.centerLatitude = telemetry.latitude
                root.centerLongitude = telemetry.longitude
            }
            trackCanvas.requestPaint()
        }
    }

    Connections {
        target: mapController
        function onTrackChanged() { trackCanvas.requestPaint() }
        function onHomeChanged() { trackCanvas.requestPaint() }
        function onMapDirectoryChanged() { root.rebuildTiles() }
    }
}

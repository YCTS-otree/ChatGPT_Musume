import QtQuick

Image {
    id: pet
    width: 480
    height: width * 1024 / 1536
    source: "../assets/gpt.png"
    sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
    smooth: true

    // The screen corners are expressed in the original 1536 x 1024 image.
    Item {
        id: tablet
        objectName: "tablet"
        readonly property real factor: pet.width / 1536
        readonly property point topLeft: Qt.point(1060, 699)
        readonly property point topRight: Qt.point(1413, 644)
        readonly property point bottomLeft: Qt.point(1090, 889)
        // Image.mirror flips only the texture. Re-anchor text at the reflected top right.
        x: pet.mirror ? pet.width - topRight.x * factor : topLeft.x * factor
        y: (pet.mirror ? topRight.y : topLeft.y) * factor
        width: Math.hypot(topRight.x - topLeft.x, topRight.y - topLeft.y) * factor
        height: Math.hypot(bottomLeft.x - topLeft.x, bottomLeft.y - topLeft.y) * factor
        rotation: (pet.mirror ? -1 : 1) * Math.atan2(topRight.y - topLeft.y, topRight.x - topLeft.x) * 180 / Math.PI
        transformOrigin: Item.TopLeft
        property bool showDate: false
        property date now: new Date()
        Timer {
            interval: 1000
            repeat: true
            running: true
            onTriggered: tablet.now = new Date()
        }
        Column {
            anchors.centerIn: parent
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: tablet.showDate ? "TODAY" : "LOCAL TIME"
                font.family: "Segoe UI"
                font.pixelSize: Math.round(tablet.height * 0.16)
                font.weight: Font.Bold
                font.letterSpacing: 1.1
                color: "#86edd7"
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: tablet.showDate ? Qt.formatDate(tablet.now, "MM/dd") : Qt.formatTime(tablet.now, "HH:mm")
                font.family: "Segoe UI"
                font.pixelSize: Math.round(tablet.height * 0.43)
                font.weight: Font.DemiBold
                color: "#f3fffb"
            }
        }
    }
    TapHandler {
        onDoubleTapped: tablet.showDate = !tablet.showDate
    }
    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: pet.Window.window.close()
    }
    Shortcut { sequence: "Escape"; onActivated: pet.Window.window.close() }
}

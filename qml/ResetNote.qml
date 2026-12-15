import QtQuick

Item {
    id: badge
    width: 134
    height: 116
    property bool warning: false
    property bool predicted: false
    property bool fromSite: false
    property bool demo: false
    property bool confirmed: false
    property int banked: 0
    property double seconds: 0
    property real phase: 0
    function two(v) { return String(v).padStart(2, "0") }
    function clock(s) {
        if (s <= 0) return "PENDING"
        return two(Math.floor(s / 3600)) + ":" + two(Math.floor(s / 60) % 60) + ":" + two(s % 60)
    }
    SequentialAnimation on phase {
        running: badge.visible
        loops: Animation.Infinite
        NumberAnimation { from: 0; to: 1; duration: badge.warning ? 570 : 1430; easing.type: Easing.InOutSine }
        NumberAnimation { from: 1; to: 0; duration: badge.warning ? 570 : 1430; easing.type: Easing.InOutSine }
    }
    Item {
        anchors.horizontalCenter: parent.horizontalCenter
        y: (badge.fromSite ? 12 : 28) + badge.phase * 5
        width: 109
        height: 51
        rotation: -7 + badge.phase * 4
        opacity: badge.warning ? 0.52 + badge.phase * 0.48 : 1
        Repeater {
            model: 10
            Rectangle {
                required property int index
                anchors.fill: parent
                anchors.margins: -1 - index * 1.15
                radius: 7 + index * 1.3
                color: "#ffcb29"
                opacity: (1 - index / 12) * (0.09 + badge.phase * 0.14)
            }
        }
        Rectangle {
            anchors.fill: parent
            border.width: 2
            border.color: "#9c5315"
            radius: 6
            gradient: Gradient {
                GradientStop { position: 0; color: "#fff1a2" }
                GradientStop { position: 0.47; color: "#ffca3f" }
                GradientStop { position: 1; color: "#ec9322" }
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: 5
                color: "transparent"
                radius: 3
                border.color: "#fff9bb"
                border.width: 1.6
            }
            Repeater {
                model: 2
                Rectangle {
                    required property int index
                    anchors.verticalCenter: parent.verticalCenter
                    x: index ? parent.width - 18 : 10
                    width: 8; height: 8
                    rotation: 45
                    color: "#ffef96"
                    border.color: "#a1600c"
                }
            }
            Text {
                anchors.centerIn: parent
                font.family: "Georgia"
                font.bold: true
                font.italic: true
                font.pixelSize: 23
                text: "Reset"
                color: "#754209"
                style: Text.Raised
                styleColor: "#fffbcd"
            }
        }
        Repeater {
            model: 2
            Item {
                required property int index
                x: index ? parent.width - 13 : -8
                y: index ? -14 : parent.height - 21
                width: 20
                height: 24
                Rectangle {
                    anchors.centerIn: parent
                    width: 11; height: 11
                    rotation: 45
                    color: "#fffadb"
                    border.color: "#ffb10b"
                }
                Rectangle { anchors.centerIn: parent; width: 2; height: 20; color: "#fffadb" }
                Rectangle { anchors.centerIn: parent; width: 18; height: 2; color: "#fffadb" }
                scale: 0.64 + 0.50 * (index ? badge.phase : 1 - badge.phase)
            }
        }
    }
    Rectangle {
        visible: badge.fromSite || (!badge.confirmed && badge.banked > 0)
        anchors.horizontalCenter: parent.horizontalCenter
        y: badge.fromSite ? 73 : 88
        width: caption.implicitWidth + 16
        height: badge.fromSite ? 39 : 21
        radius: 9
        color: "#f02b2032"
        border.color: "#eab752"
        Column {
            id: caption
            anchors.centerIn: parent
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: badge.warning ? (badge.predicted ? "观察 " : "预计 ") + badge.clock(badge.seconds)
                     : badge.fromSite ? "全站公告" : "可用 × " + badge.banked
                font.family: "Microsoft YaHei UI"
                font.pixelSize: 12
                font.bold: true
                color: "#ffe8a0"
            }
            Text {
                visible: badge.fromSite
                anchors.horizontalCenter: parent.horizontalCenter
                text: badge.demo ? "DEMO" : "codex-resets.com"
                font.family: "Segoe UI"
                font.pixelSize: 11
                font.underline: !badge.demo
                color: "#fff5e0"
                TapHandler {
                    enabled: !badge.demo
                    gesturePolicy: TapHandler.ReleaseWithinBounds
                    onTapped: Qt.openUrlExternally("https://codex-resets.com/")
                }
            }
        }
    }
}

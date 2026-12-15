import QtQuick

Item {
    id: menu
    property bool petVisible: true
    property bool canHide: false
    property bool showDate: false
    property string stateLabel: "connecting"
    property int currentRow: -1
    signal activateAction(string action)
    readonly property var actions: ["refresh", "date", "demo", "visibility", "exit"]
    readonly property var labels: ["立即刷新额度", showDate ? "显示额度" : "显示日期", "演示咖啡掉落",
                                   petVisible ? "隐藏桌宠" : "显示桌宠", "退出"]
    readonly property int inset: 10
    readonly property int padding: 6
    width: 214 + inset * 2
    height: entries.height + 2 * (padding + inset)
    focus: true

    function available(i) {
        return (i !== 3 || canHide) && (i !== 0 || stateLabel !== "demo")
    }
    function move(direction) {
        let i = currentRow < 0 ? (direction > 0 ? -1 : 0) : currentRow
        do { i = (i + direction + actions.length) % actions.length } while (!available(i))
        currentRow = i
    }
    Keys.onUpPressed: move(-1)
    Keys.onDownPressed: move(1)
    Keys.onEscapePressed: activateAction("dismiss")
    Keys.onReturnPressed: if (currentRow >= 0 && available(currentRow)) activateAction(actions[currentRow])
    Keys.onEnterPressed: if (currentRow >= 0 && available(currentRow)) activateAction(actions[currentRow])

    Repeater {
        model: 8
        Rectangle {
            required property int index
            anchors.fill: panel
            anchors.margins: -index
            anchors.verticalCenterOffset: 0
            radius: panel.radius + index
            color: "#14264b"
            opacity: (8 - index) * 0.006
            transform: Translate { y: 2 }
        }
    }
    Rectangle {
        id: panel
        anchors.fill: parent
        anchors.margins: menu.inset
        radius: 11
        border.color: "#b7bfd9"
        color: "#ffffff"
        Column {
            id: entries
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: menu.padding
            Item {
                width: entries.width
                height: title.implicitHeight + 18
                Text {
                    id: title
                    anchors.left: parent.left
                    anchors.leftMargin: 11
                    anchors.verticalCenter: parent.verticalCenter
                    text: "ChatGPT Musume"
                    color: "#203170"
                    font.family: "Segoe UI"
                    font.pixelSize: 14
                    font.weight: Font.DemiBold
                }
                Row {
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 5
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 7; height: 7; radius: 4
                        color: menu.stateLabel === "online" ? "#1cb18f" :
                               menu.stateLabel === "stale" ? "#e4a036" : "#9fa9c4"
                    }
                    Text {
                        text: ({"online":"在线", "offline":"离线", "stale":"待更新", "demo":"演示"})[menu.stateLabel] || "连接中"
                        color: "#707d9f"
                        font.family: "Microsoft YaHei UI"
                        font.pixelSize: 11
                    }
                }
            }
            Repeater {
                model: menu.actions.length
                Column {
                    id: row
                    required property int index
                    width: entries.width
                    Item {
                        visible: row.index === 0 || row.index === 3
                        width: parent.width
                        height: 9
                        Rectangle {
                            anchors.centerIn: parent
                            width: parent.width - 10
                            height: 1
                            color: "#e2e6f2"
                        }
                    }
                    Rectangle {
                        id: button
                        objectName: "action_" + menu.actions[row.index]
                        readonly property bool danger: row.index === 4
                        readonly property color ink: danger ? "#b8455c" : "#203170"
                        width: parent.width
                        height: label.implicitHeight + 15
                        radius: 7
                        enabled: menu.available(row.index)
                        opacity: enabled ? 1 : 0.44
                        color: enabled && menu.currentRow === row.index ?
                                   (danger ? "#ffedf0" : "#edf0fa") : "transparent"
                        Canvas {
                            id: icon
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: 11
                            width: 18; height: 18
                            property bool hidden: !menu.petVisible
                            onHiddenChanged: requestPaint()
                            onPaint: {
                                const c = getContext("2d")
                                c.clearRect(0,0,width,height)
                                c.strokeStyle = button.ink
                                c.lineWidth = 1.45
                                c.lineJoin = "round"
                                c.lineCap = "round"
                                c.beginPath()
                                if (row.index === 0) {
                                    c.arc(9,9,6,0.45,5.85)
                                    c.moveTo(14.5,2); c.lineTo(14.5,6.5); c.lineTo(10,6.5)
                                } else if (row.index === 1) {
                                    c.roundedRect(2.5,4,13,11.5,2,2)
                                    c.moveTo(6,2); c.lineTo(6,6); c.moveTo(12,2); c.lineTo(12,6)
                                    c.moveTo(3,8.5); c.lineTo(15,8.5)
                                } else if (row.index === 2) {
                                    c.moveTo(2,6); c.lineTo(13,6); c.lineTo(13,10)
                                    c.bezierCurveTo(13,16,2,16,2,10); c.closePath()
                                    c.moveTo(13,7); c.bezierCurveTo(17,6,17,12,13,11)
                                    c.moveTo(5.5,2); c.lineTo(5.5,3.5); c.moveTo(9.5,2); c.lineTo(9.5,3.5)
                                } else if (row.index === 3) {
                                    c.moveTo(1,9); c.quadraticCurveTo(9,-2,17,9)
                                    c.quadraticCurveTo(9,20,1,9)
                                    c.moveTo(11,9); c.arc(9,9,2,0,2*Math.PI)
                                    if (!hidden) { c.moveTo(2,2); c.lineTo(16,16) }
                                } else {
                                    c.arc(9,9.5,6, -0.95, Math.PI + 0.95)
                                    c.moveTo(9,1.8); c.lineTo(9,8.5)
                                }
                                c.stroke()
                            }
                        }
                        Text {
                            id: label
                            anchors.left: icon.right
                            anchors.leftMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            font.family: "Microsoft YaHei UI"
                            font.pixelSize: 13
                            text: menu.labels[row.index]
                            color: button.ink
                        }
                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onEntered: menu.currentRow = row.index
                            onPositionChanged: menu.currentRow = row.index
                            onExited: if (menu.currentRow === row.index) menu.currentRow = -1
                            onClicked: menu.activateAction(menu.actions[row.index])
                        }
                    }
                }
            }
        }
    }
}

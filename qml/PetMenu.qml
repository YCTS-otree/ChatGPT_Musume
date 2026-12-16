import QtQuick

Item {
    id: menu
    property bool petVisible: true
    property bool canHide: false
    property bool showDate: false
    property bool soundEnabled: true
    property string stateLabel: "connecting"
    property int currentRow: -1
    signal activateAction(string action)
    signal resizeRequested(int height)
    property int preferredHeightPx
    property int actualHeightPx
    property int minHeightPx
    property int maxHeightPx
    property int defaultHeightPx
    readonly property var sizes: {
        const choices = [128, 192, 256, 384, 512].filter(h => h <= maxHeightPx)
        for (const h of [maxHeightPx, 320, 96, 160, 224, 112, 144]) {
            if (choices.length === 5) break
            if (h >= minHeightPx && h <= maxHeightPx && !choices.includes(h)) choices.push(h)
        }
        return choices.sort((a,b) => a-b)
    }
    function resetEditor() {
        custom.text = String(actualHeightPx)
        custom.deselect()
        // The first open populates the presets. Resolve their height before
        // DesktopControls clamps the popup against the work area.
        presets.forceLayout()
        sizePanel.forceLayout()
        entries.forceLayout()
    }
    readonly property var actions: ["refresh", "date", "demo", "hit", "sound", "visibility", "exit"]
    readonly property var labels: ["立即刷新额度", showDate ? "显示额度" : "显示日期", "演示咖啡掉落",
                                   "演示受击", soundEnabled ? "关闭音效" : "开启音效",
                                   petVisible ? "隐藏桌宠" : "显示桌宠", "退出"]
    readonly property int inset: 10
    readonly property int padding: 6
    width: 252 + inset * 2
    height: entries.height + 2 * (padding + inset)
    focus: true

    function available(i) {
        return (actions[i] !== "visibility" || canHide) && (actions[i] !== "refresh" || stateLabel !== "demo")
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
                Image {
                    id: logo
                    anchors.left: parent.left
                    anchors.leftMargin: 9
                    anchors.verticalCenter: parent.verticalCenter
                    width: 23; height: width
                    sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
                    source: "../assets/ChatGPT.png"
                }
                Text {
                    id: title
                    anchors.left: logo.right
                    anchors.leftMargin: 6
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
            Column {
                id: sizePanel
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - 20
                spacing: 7
                Item {
                    width: parent.width
                    height: sizeHeader.implicitHeight
                    Text {
                        id: sizeHeader
                        font.family: "Microsoft YaHei UI"
                        font.pixelSize: 12
                        color: "#53638a"
                        text: "桌宠高度 · " + menu.actualHeightPx + " px"
                    }
                    Text {
                        objectName: "action_defaultSize"
                        anchors.right: parent.right
                        text: "恢复默认"
                        color: restoreArea.containsMouse ? "#203170" : "#6475a7"
                        font.family: sizeHeader.font.family
                        font.pixelSize: sizeHeader.font.pixelSize
                        MouseArea {
                            id: restoreArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: menu.resizeRequested(menu.defaultHeightPx)
                        }
                    }
                }
                Row {
                    id: presets
                    width: parent.width
                    spacing: 5
                    Repeater {
                        model: menu.sizes
                        Rectangle {
                            required property int modelData
                            objectName: "action_size" + modelData
                            readonly property bool selected: menu.actualHeightPx === modelData
                            width: (presets.width - (menu.sizes.length - 1) * presets.spacing) / menu.sizes.length
                            height: 26
                            radius: height / 2
                            color: selected ? "#203170" : chipMouse.containsMouse ? "#eaf0ff" : "#f6f8ff"
                            border.color: selected ? "#203170" : "#d4dbee"
                            Text {
                                anchors.centerIn: parent
                                font.family: "Segoe UI"
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                text: parent.modelData
                                color: parent.selected ? "white" : "#203170"
                            }
                            MouseArea {
                                id: chipMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: menu.resizeRequested(parent.modelData)
                            }
                        }
                    }
                }
                Row {
                    width: parent.width
                    spacing: 8
                    Text {
                        id: customLabel
                        text: "自定义"
                        anchors.verticalCenter: parent.verticalCenter
                        color: "#203170"
                        font.family: sizeHeader.font.family
                        font.pixelSize: 13
                    }
                    Rectangle {
                        width: parent.width - customLabel.width - applyButton.width - parent.spacing * 2
                        height: 28
                        radius: 6
                        color: "#fbfcff"
                        border.color: !custom.validSize ? "#bd4660" : custom.activeFocus ? "#465fb1" : "#cbd4ec"
                        TextInput {
                            id: custom
                            objectName: "sizeInput"
                            anchors.left: parent.left
                            anchors.leftMargin: 10
                            anchors.right: suffix.left
                            anchors.verticalCenter: parent.verticalCenter
                            activeFocusOnTab: true
                            selectByMouse: true
                            color: "#203170"
                            font.family: "Segoe UI"
                            font.pixelSize: 14
                            maximumLength: 4
                            validator: RegularExpressionValidator { regularExpression: /[0-9]{0,4}/ }
                            readonly property bool validSize: text.length > 0 && Number(text) >= menu.minHeightPx && Number(text) <= menu.maxHeightPx
                            onActiveFocusChanged: if (activeFocus) menu.currentRow = -1
                            Keys.onReturnPressed: if (validSize) menu.resizeRequested(Number(text))
                            Keys.onEnterPressed: if (validSize) menu.resizeRequested(Number(text))
                        }
                        Text {
                            id: suffix
                            anchors.right: parent.right
                            anchors.rightMargin: 9
                            anchors.verticalCenter: parent.verticalCenter
                            text: "px"
                            color: "#707d9f"
                            font.pixelSize: 12
                        }
                    }
                    Rectangle {
                        id: applyButton
                        objectName: "action_applySize"
                        width: applyLabel.implicitWidth + 28
                        height: 28
                        radius: 6
                        enabled: custom.validSize
                        color: !enabled ? "#aeb6cf" : applyMouse.containsMouse ? "#354c98" : "#203170"
                        Text {
                            id: applyLabel
                            anchors.centerIn: parent
                            color: "white"
                            text: "应用"
                            font.family: sizeHeader.font.family
                            font.pixelSize: 12
                        }
                        MouseArea {
                            id: applyMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: menu.resizeRequested(Number(custom.text))
                        }
                    }
                }
                Text {
                    font.family: sizeHeader.font.family
                    font.pixelSize: 11
                    color: custom.validSize ? "#707d9f" : "#bd4660"
                    text: !custom.validSize ? "请输入 " + menu.minHeightPx + "–" + menu.maxHeightPx + " 的整数" :
                          menu.actualHeightPx < menu.preferredHeightPx ? "本屏上限 " + menu.maxHeightPx + " px · 原设 " + menu.preferredHeightPx + " px" :
                          menu.minHeightPx + "–" + menu.maxHeightPx + " px · 桌宠短边 ≤ 屏幕短边 25%"
                }
            }
            Repeater {
                model: menu.actions.length
                Column {
                    id: row
                    required property int index
                    readonly property string action: menu.actions[index]
                    width: entries.width
                    Item {
                        visible: row.action === "refresh" || row.action === "visibility"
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
                        readonly property bool danger: row.action === "exit"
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
                            property bool sound: menu.soundEnabled
                            onSoundChanged: requestPaint()
                            onHiddenChanged: requestPaint()
                            onPaint: {
                                const c = getContext("2d")
                                c.clearRect(0,0,width,height)
                                c.strokeStyle = button.ink
                                c.lineWidth = 1.45
                                c.lineJoin = "round"
                                c.lineCap = "round"
                                c.beginPath()
                                if (row.action === "refresh") {
                                    c.arc(9,9,6,0.45,5.85)
                                    c.moveTo(14.5,2); c.lineTo(14.5,6.5); c.lineTo(10,6.5)
                                } else if (row.action === "date") {
                                    c.roundedRect(2.5,4,13,11.5,2,2)
                                    c.moveTo(6,2); c.lineTo(6,6); c.moveTo(12,2); c.lineTo(12,6)
                                    c.moveTo(3,8.5); c.lineTo(15,8.5)
                                } else if (row.action === "demo") {
                                    c.moveTo(2,6); c.lineTo(13,6); c.lineTo(13,10)
                                    c.bezierCurveTo(13,16,2,16,2,10); c.closePath()
                                    c.moveTo(13,7); c.bezierCurveTo(17,6,17,12,13,11)
                                    c.moveTo(5.5,2); c.lineTo(5.5,3.5); c.moveTo(9.5,2); c.lineTo(9.5,3.5)
                                } else if (row.action === "hit") {
                                    c.moveTo(10,1.5); c.lineTo(3,10); c.lineTo(8,10)
                                    c.lineTo(7,16.5); c.lineTo(15,7); c.lineTo(10,7); c.closePath()
                                } else if (row.action === "sound") {
                                    c.moveTo(2,6); c.lineTo(5,6); c.lineTo(9,2.5)
                                    c.lineTo(9,15.5); c.lineTo(5,12); c.lineTo(2,12); c.closePath()
                                    if (sound) {
                                        c.moveTo(12,6); c.quadraticCurveTo(15,9,12,12)
                                        c.moveTo(14,3.5); c.quadraticCurveTo(19,9,14,14.5)
                                    } else {
                                        c.moveTo(12,7); c.lineTo(16,11); c.moveTo(16,7); c.lineTo(12,11)
                                    }
                                } else if (row.action === "visibility") {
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

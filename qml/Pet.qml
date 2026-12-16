import QtQuick

Item {
    id: pet
    width: 480
    height: width * 1024 / 1536
    readonly property real artScale: height / 320
    smooth: true
    property bool dockRight: false
    property bool animateFlip: false
    property real face: dockRight ? -1 : 1
    Behavior on face {
        enabled: pet.animateFlip
        NumberAnimation { id: turn; duration: 260; easing.type: Easing.InOutSine }
    }
    readonly property bool mirror: face < 0
    transform: Scale { origin.x: pet.width / 2; xScale: Math.abs(pet.face) }
    readonly property bool flipping: turn.running
    property var usageData: ({})
    property string usageState: "connecting"
    property var forecast: ({})
    property double nowSeconds: Math.floor(Date.now() / 1000)
    property bool localReset: false
    property bool news: false
    readonly property bool watchActive: forecast.kind === "watch" && forecast.until > nowSeconds
    readonly property bool scheduled: forecast.kind === "scheduled"
    readonly property bool external: !localReset && (scheduled || watchActive || news)
    readonly property bool hasNote: localReset || external || (usageData.banked || 0) > 0
    readonly property int maskState: flipping || patting || hits.active ? 8 :
                                     (mirror ? 1 : 0) + (hasNote ? 2 : 0) + (fall.running ? 4 : 0)
    property bool soundEnabled: true
    signal playEffect(string name)
    signal stopEffects()
    onSoundEnabledChanged: if (!soundEnabled) stopEffects()
    function cue(name) {
        if (soundEnabled && pet.Window.window.visible) playEffect(name)
    }
    function showHit(amount, credits) {
        if (pet.Window.window.visible) hits.start(amount, credits)
    }
    Connections {
        target: pet.Window.window
        function onVisibleChanged() {
            if (!pet.Window.window.visible) {
                hits.clear()
                pet.stopEffects()
            }
        }
    }
    property bool patting: false
    property int patFrame: 0
    onPattingChanged: patFrame = 0
    Timer {
        interval: 40
        running: pet.patting
        repeat: true
        onTriggered: pet.patFrame = (pet.patFrame + 1) % 5
    }
    readonly property string expression: patting ? "nervous" : usageData.empty ? "aloof" :
                                         hits.hurt ? "nervous" : fall.running ? "calm" : "happy"
    function dropCoffee() { fall.restart() }
    function showReset() { localReset = true; resetLifetime.restart() }
    function showNews() { news = true; newsLifetime.restart() }
    Timer { id: resetLifetime; interval: 18000; onTriggered: pet.localReset = false }
    Timer { id: newsLifetime; interval: 18000; onTriggered: pet.news = false }
    Timer {
        interval: 1000
        repeat: true
        running: true
        onTriggered: pet.nowSeconds = Math.floor(Date.now() / 1000)
    }

    Image {
        id: body
        anchors.fill: parent
        source: "../assets/gpt.png"
        sourceSize: Qt.size(Math.min(1536, width * Screen.devicePixelRatio),
                            Math.min(1024, height * Screen.devicePixelRatio))
        cache: false
        mirror: pet.mirror
        transform: [
            Scale {
                origin.x: body.width / 2; origin.y: body.height
                // The tail has only 21 source pixels of clearance inside this window.
                xScale: 1 + pet.patFrame * 0.00625
                yScale: 1 - pet.patFrame * 0.0625
            },
            Translate { x: hits.dx; y: hits.dy }
        ]
        Image {
            objectName: "facePatch"
            source: pet.expression === "happy" ? "" : "../assets/face-gpt-" + pet.expression + ".png"
            mirror: pet.mirror
            x: (mirror ? 1536 - 1010 - 330 : 1010) * body.width / 1536
            y: 330 * body.height / 1024
            width: 330 * body.width / 1536
            height: 300 * body.height / 1024
        }
        Image {
            objectName: "flash"
            anchors.fill: parent
            mirror: pet.mirror
            source: hits.hurt ? "image://flash/body" : ""
            sourceSize: body.sourceSize
            opacity: hits.tint
        }
    }
    // The screen corners are expressed in the original 1536 x 1024 image.
    Item {
        id: tablet
        parent: body
        objectName: "tablet"
        readonly property real factor: pet.width / 1536
        readonly property point topLeft: Qt.point(1060, 699)
        readonly property point topRight: Qt.point(1413, 644)
        readonly property point bottomLeft: Qt.point(1090, 889)
        // Image.mirror flips only the texture. Re-anchor text at the reflected top right.
        x: pet.mirror ? pet.width - topRight.x * factor : topLeft.x * factor
        y: (pet.mirror ? topRight.y : topLeft.y) * factor
        width: Math.hypot(topRight.x - topLeft.x, topRight.y - topLeft.y) * 320 / 1024
        height: Math.hypot(bottomLeft.x - topLeft.x, bottomLeft.y - topLeft.y) * 320 / 1024
        scale: pet.artScale
        rotation: (pet.mirror ? -1 : 1) * Math.atan2(topRight.y - topLeft.y, topRight.x - topLeft.x) * 180 / Math.PI
        transformOrigin: Item.TopLeft
        property bool showDate: false
        readonly property var dataView: pet.usageData
        readonly property bool hasUsage: !!dataView.plan
        readonly property bool credits: !!dataView.exhausted
        readonly property var rows: dataView.rows || []
        readonly property date now: new Date(pet.nowSeconds * 1000)
        readonly property string heading: {
            if (showDate) return "TODAY"
            if (!hasUsage) return pet.usageState === "connecting" ? "CODEX" : "OFFLINE"
            return (pet.usageState === "stale" ? "~ " : "") + dataView.plan + (credits ? " · Credits" : "")
        }
        Column {
            anchors.centerIn: parent
            width: parent.width * 0.87
            spacing: 1
            Text {
                width: parent.width
                height: tablet.height * 0.29
                text: tablet.heading
                textFormat: Text.PlainText
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.family: "Segoe UI"
                font.pixelSize: 13
                font.weight: Font.Bold
                fontSizeMode: Text.Fit
                minimumPixelSize: 8
                color: pet.usageState === "stale" ? "#ffd77e" : "#86edd7"
            }
            Text {
                visible: tablet.showDate || tablet.credits || !tablet.hasUsage
                width: parent.width
                height: tablet.height * 0.49
                text: tablet.showDate ? Qt.formatDate(tablet.now, "MM/dd") :
                      tablet.credits ? tablet.dataView.credits : pet.usageState === "connecting" ? "···" : "--"
                textFormat: Text.PlainText
                font.family: "Segoe UI"
                font.pixelSize: 23
                font.weight: Font.DemiBold
                fontSizeMode: Text.Fit
                minimumPixelSize: 8
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: "#f3fffb"
            }
            Repeater {
                model: tablet.showDate || tablet.credits ? [] : tablet.rows
                delegate: Text {
                    required property var modelData
                    width: parent.width
                    height: tablet.height * (tablet.rows.length === 1 ? 0.46 : 0.26)
                    text: (modelData.label ? modelData.label + "  " : "") + modelData.value
                    font.family: "Segoe UI"
                    font.pixelSize: tablet.rows.length === 1 ? 22 : 14
                    font.weight: Font.DemiBold
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 9
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: "#f3fffb"
                }
            }
        }
    }
    Image {
        id: hand
        objectName: "palm"
        visible: pet.patting
        mirror: pet.mirror
        source: visible ? "../assets/pat_hand_" + pet.patFrame + ".png" : ""
        // Keep VK-1's horizontal contact points. Fit the palm between the horn
        // and the upper edge of the face patch as the body compresses.
        readonly property real k: pet.height / 1024
        readonly property real palmX: [0.319, 0.356, 0.318, 0.425, 0.298][pet.patFrame] + 0.393
        readonly property real palmBottom: [293, 352, 392, 385, 339][pet.patFrame]
        readonly property real palmLeft: pet.width - 0.33 * pet.height - palmX * width
        width: 446 * k
        height: 392 * k
        x: mirror ? pet.width - palmLeft - width : palmLeft
        y: (330 + (1024 - 330) * pet.patFrame * 0.0625 - palmBottom) * k
    }
    HitEffect {
        id: hits
        objectName: "hits"
        anchors.fill: parent
        mirror: pet.mirror
        onTick: pet.cue("hit")
    }
    // The empty area between horn and tail spans x=60..200, y=0..130 at this scale.
    Item {
        id: gap
        objectName: "gap"
        width: pet.width * 140 / 480
        height: pet.height * 130 / 320
        x: pet.mirror ? pet.width - width - pet.width / 8 : pet.width / 8
        ResetNote {
            id: note
            objectName: "resetNote"
            anchors.centerIn: parent
            scale: pet.artScale
            visible: pet.hasNote
            warning: pet.external && (pet.scheduled || pet.watchActive)
            predicted: pet.watchActive && !pet.scheduled
            fromSite: pet.external
            demo: pet.usageState === "demo"
            seconds: (pet.forecast.until || 0) - pet.nowSeconds
            banked: pet.usageData.banked || 0
            confirmed: pet.localReset
        }
    }
    Image {
        id: coffee
        objectName: "coffee"
        visible: fall.running
        source: visible ? "../assets/coffee.png" : ""
        sourceSize: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
        width: gap.width * 0.58
        height: width
        x: gap.x + (gap.width - width) / 2
        property real progress: 0
        y: progress * pet.height - height
        cache: false
        SequentialAnimation {
            id: fall
            PropertyAction { target: coffee; property: "opacity"; value: 1 }
            NumberAnimation { target: coffee; property: "progress"; from: 0; to: 1; duration: 1050; easing.type: Easing.OutBounce }
            ScriptAction { script: pet.cue("feed") }
            PauseAnimation { duration: 1900 }
            NumberAnimation { target: coffee; property: "opacity"; to: 0; duration: 450 }
        }
    }
    TapHandler {
        onDoubleTapped: tablet.showDate = !tablet.showDate
    }
    Shortcut { sequence: "Escape"; onActivated: pet.Window.window.close() }
}

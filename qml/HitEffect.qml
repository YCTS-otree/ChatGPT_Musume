import QtQuick

// One tick per percentage point or 0.01 Credit. Merge any overflow into the
// final number so a large change never plays more than 40 consecutive cues.
Item {
    id: fx
    required property bool mirror
    signal tick()
    property real remaining: 0
    property bool credits: false
    property int ticksLeft: 0
    property real clock: 0
    property real dx: 0
    property real dy: 0
    property real tint: 0
    property bool hurt: false
    readonly property bool active: numbers.count > 0
    readonly property real em: Math.max(13, 34 * height / 1024)
    readonly property real maxTint: Math.max(0.30, 0.64 - height / 1024 * 0.75)
    ListModel { id: numbers }

    function clear() {
        gap.stop()
        ticksLeft = 0
        numbers.clear()
        hurt = false
        dx = dy = tint = clock = 0
    }
    function start(amount, inCredits) {
        if (!isFinite(amount) || amount < 0.00005) return
        credits = inCredits
        remaining = amount
        ticksLeft = Math.min(40, Math.ceil(amount / (credits ? 0.01 : 1) - 1e-8))
        strike()
    }
    function strike() {
        const part = ticksLeft === 1 ? remaining : (credits ? 0.01 : 1)
        remaining -= part
        --ticksLeft
        const label = "−" + Number(part.toFixed(4)) + (credits ? "" : "%")
        numbers.append({born: clock, label: label})
        hurt = true
        tint = maxTint
        gap.stop()
        if (ticksLeft > 0) gap.start()
        tick()
    }
    Timer { id: gap; interval: 200; onTriggered: fx.strike() }
    FrameAnimation {
        running: numbers.count > 0
        onTriggered: {
            fx.clock += frameTime
            let x = 0, y = 0, flash = 0, shaking = false
            for (let i = numbers.count - 1; i >= 0; --i) {
                const t = fx.clock - numbers.get(i).born
                if (t >= 1.05) { numbers.remove(i); continue }
                if (t >= 0.55) continue
                shaking = true
                const decay = 1 - t / 0.55
                x += Math.sin(t * 24) * 3.2 * decay
                y += Math.cos(t * 19) * 2.8 * decay
                const tail = 1 - (t - 0.2) / 0.35
                flash = Math.max(flash, t < 0.2 ? 1 : Math.sin((t - 0.2) * 26) * 0.55 * tail * tail)
            }
            fx.hurt = shaking || fx.ticksLeft > 0
            fx.tint = fx.maxTint * flash
            fx.dx = Math.round(x)
            fx.dy = Math.round(y)
        }
    }
    Repeater {
        model: numbers
        Text {
            required property real born
            required property string label
            readonly property real t: (fx.clock - born) / 1.05
            readonly property real head: fx.mirror ? 0.33 * fx.height : fx.width - 0.33 * fx.height
            text: label
            color: "#ff483c"
            style: Text.Outline
            styleColor: "#5c0808"
            font.family: "Arial"
            font.bold: true
            font.pixelSize: fx.em
            scale: Math.min(1, 0.62 + 0.38 * t / 0.18)
            opacity: Math.max(0, Math.min(1, (1 - t) / 0.45, y / height))
            x: Math.max(2, Math.min(fx.width - width - 2,
                 head - width / 2 + 7 * fx.height / 1024 * Math.sin(t * 9)))
            // At 200 ms between ticks, leave at least one line between labels.
            y: fx.height * 0.36 - t * Math.max(fx.height * 0.31, fx.em * 7.5)
        }
    }
}

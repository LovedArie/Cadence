import QtQuick

// This cycle as a ring, one segment per day. Shapes carry the meaning:
// solid = period, dashed outline = next period may start, dot = possible
// fertile day, thick outline = today, small circle outside = ovulation.
Canvas {
    id: ring
    property var days: []
    property int ovulationIndex: -1
    property bool ovulationConfirmed: false
    property int cycleDay: 0
    property string spoken

    implicitWidth: 280
    implicitHeight: 280
    Accessible.role: Accessible.Graphic
    Accessible.name: spoken

    onDaysChanged: requestPaint()
    onOvulationIndexChanged: requestPaint()
    onOvulationConfirmedChanged: requestPaint()
    Connections {
        target: Theme
        function onDarkChanged() { ring.requestPaint() }
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const n = days.length
        if (n === 0)
            return
        const cx = width / 2, cy = height / 2
        const ro = Math.min(width, height) / 2 - 16, ri = ro - 24, mid = (ro + ri) / 2
        for (let i = 0; i < n; ++i) {
            const a0 = (i / n) * 2 * Math.PI - Math.PI / 2 + 0.014
            const a1 = ((i + 1) / n) * 2 * Math.PI - Math.PI / 2 - 0.014
            const kind = days[i].kind
            ctx.beginPath()
            ctx.arc(cx, cy, ro, a0, a1, false)
            ctx.arc(cx, cy, ri, a1, a0, true)
            ctx.closePath()
            ctx.fillStyle = kind === "bleed" ? Theme.madder
                          : (kind === "spot" || kind === "range") ? Theme.madderSoft
                          : kind === "fertile" ? Theme.accentSoft : Theme.sunk
            ctx.fill()
            if (kind === "range") {
                ctx.setLineDash([3, 2])
                ctx.lineWidth = 1.4
                ctx.strokeStyle = Theme.madder
                ctx.stroke()
                ctx.setLineDash([])
            }
            if (kind === "fertile") {
                const am = (a0 + a1) / 2
                ctx.beginPath()
                ctx.arc(cx + mid * Math.cos(am), cy + mid * Math.sin(am), 2.6, 0, 2 * Math.PI)
                ctx.fillStyle = Theme.accent
                ctx.fill()
            }
            if (days[i].today) {
                ctx.beginPath()
                ctx.arc(cx, cy, ro, a0, a1, false)
                ctx.arc(cx, cy, ri, a1, a0, true)
                ctx.closePath()
                ctx.lineWidth = 3
                ctx.strokeStyle = Theme.ink
                ctx.stroke()
            }
        }
        if (ovulationIndex >= 0 && ovulationIndex < n) {
            const a = ((ovulationIndex + 0.5) / n) * 2 * Math.PI - Math.PI / 2
            ctx.beginPath()
            ctx.arc(cx + (ro + 9) * Math.cos(a), cy + (ro + 9) * Math.sin(a), 5, 0, 2 * Math.PI)
            ctx.fillStyle = ovulationConfirmed ? Theme.ochre : Theme.paper
            ctx.fill()
            ctx.lineWidth = 2.5
            ctx.strokeStyle = Theme.ochre
            ctx.stroke()
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 0
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Cycle day"
            color: Theme.ink2
            font.pixelSize: 15
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: ring.cycleDay
            color: Theme.ink
            font.family: Theme.display
            font.pixelSize: 52
            font.weight: Font.DemiBold
        }
    }
}

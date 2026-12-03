import QtQuick

// The four hormones across the atlas's 28-day model, each drawn against
// its own peak (not a shared scale, not a blood level). Each line has its
// own dash pattern and a label, so colour is never the only cue.
Canvas {
    id: chart
    /// {estradiol: [28], lh: [28], fsh: [28], progesterone: [28]}
    property var series: ({})
    property int day: 0
    property string spoken

    readonly property var lines: [
        { key: "estradiol", label: "Estradiol", color: Theme.accent, dash: [] },
        { key: "lh", label: "LH", color: Theme.ochre, dash: [6, 3] },
        { key: "fsh", label: "FSH", color: Theme.ink2, dash: [2, 3] },
        { key: "progesterone", label: "Progesterone", color: Theme.indigo, dash: [9, 3, 2, 3] }
    ]

    implicitWidth: 320
    implicitHeight: 200
    Accessible.role: Accessible.Graphic
    Accessible.name: spoken

    onSeriesChanged: requestPaint()
    onDayChanged: requestPaint()
    onWidthChanged: requestPaint()
    Connections {
        target: Theme
        function onDarkChanged() { chart.requestPaint() }
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const x0 = 8, x1 = width - 8, y0 = 34, y1 = height - 26
        const xOf = (i) => x0 + (x1 - x0) * i / 27
        const yOf = (v) => y1 - (y1 - y0) * v / 100

        // Legend: a sample of each line's dash pattern beside its name.
        ctx.font = "12px sans-serif"
        ctx.textBaseline = "middle"
        let lx = x0
        for (const l of lines) {
            ctx.strokeStyle = l.color; ctx.lineWidth = 2.5; ctx.setLineDash(l.dash)
            ctx.beginPath(); ctx.moveTo(lx, 12); ctx.lineTo(lx + 22, 12); ctx.stroke()
            ctx.setLineDash([])
            ctx.fillStyle = Theme.ink; ctx.textAlign = "left"
            ctx.fillText(l.label, lx + 27, 12)
            lx += 27 + ctx.measureText(l.label).width + 12
        }

        ctx.strokeStyle = Theme.line; ctx.lineWidth = 1
        ctx.beginPath(); ctx.moveTo(x0, y1); ctx.lineTo(x1, y1); ctx.stroke()
        ctx.fillStyle = Theme.ink2; ctx.textBaseline = "alphabetic"
        for (const d of [1, 7, 14, 21, 28]) {
            ctx.textAlign = d === 1 ? "left" : d === 28 ? "right" : "center"
            ctx.fillText("day " + d, xOf(d - 1), height - 8)
        }

        for (const l of lines) {
            const values = series[l.key]
            if (!values || values.length < 28)
                continue
            ctx.strokeStyle = l.color; ctx.lineWidth = 2.5; ctx.lineJoin = "round"
            ctx.setLineDash(l.dash)
            ctx.beginPath()
            for (let i = 0; i < 28; ++i) {
                if (i === 0) ctx.moveTo(xOf(i), yOf(values[i]))
                else ctx.lineTo(xOf(i), yOf(values[i]))
            }
            ctx.stroke()
            ctx.setLineDash([])
        }

        if (day >= 1 && day <= 28) {       // her day on the model
            const x = xOf(day - 1)
            ctx.strokeStyle = Theme.ink; ctx.lineWidth = 1.5
            ctx.beginPath(); ctx.moveTo(x, y0 - 6); ctx.lineTo(x, y1); ctx.stroke()
            for (const l of lines) {
                const values = series[l.key]
                if (!values || values.length < 28)
                    continue
                ctx.beginPath(); ctx.arc(x, yOf(values[day - 1]), 4, 0, 2 * Math.PI)
                ctx.fillStyle = l.color; ctx.fill()
                ctx.strokeStyle = Theme.surface; ctx.lineWidth = 1.5; ctx.stroke()
            }
        }
    }
}

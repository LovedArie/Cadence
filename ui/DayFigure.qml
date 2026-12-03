import QtQuick

// One of the atlas's three day-linked drawings, for a day of its 28-day
// model: "ovary", "lining" or "mucus". Schematic: a shape, not a
// measurement. The caption beside it says the same thing in words.
Canvas {
    id: figure
    property string kind: "ovary"
    property int day: 1
    property real liningMm: 4
    property string spoken

    implicitWidth: 220
    implicitHeight: 180
    Accessible.role: Accessible.Graphic
    Accessible.name: spoken

    onKindChanged: requestPaint()
    onDayChanged: requestPaint()
    onLiningMmChanged: requestPaint()
    Connections {
        target: Theme
        function onDarkChanged() { figure.requestPaint() }
    }

    function label(ctx, text, x, y, strong) {
        ctx.font = (strong ? "600 " : "") + "12px sans-serif"
        ctx.textAlign = "center"
        ctx.fillStyle = strong ? Theme.ink : Theme.ink2
        ctx.fillText(text, x, y)
    }
    function disc(ctx, x, y, r, fill, stroke, width) {
        ctx.beginPath()
        ctx.arc(x, y, r, 0, 2 * Math.PI)
        if (fill) { ctx.fillStyle = fill; ctx.fill() }
        if (stroke) { ctx.strokeStyle = stroke; ctx.lineWidth = width || 1.5; ctx.stroke() }
    }
    function line(ctx, x0, y0, x1, y1) {
        ctx.beginPath(); ctx.moveTo(x0, y0); ctx.lineTo(x1, y1); ctx.stroke()
    }

    function paintOvary(ctx) {
        const d = day
        ctx.save()
        ctx.translate(110, 86); ctx.scale(92, 60)
        ctx.beginPath(); ctx.arc(0, 0, 1, 0, 2 * Math.PI)
        ctx.restore()
        ctx.fillStyle = Theme.sunk; ctx.fill()
        ctx.strokeStyle = Theme.line; ctx.lineWidth = 1; ctx.stroke()
        if (d <= 4) {                      // resting follicles
            disc(ctx, 110, 86, 9, Theme.surface, Theme.line)
            disc(ctx, 110, 86, 4, Theme.accent)
        } else if (d <= 13) {              // the dominant follicle grows
            const r = 9 + (d - 4) * 2.1
            disc(ctx, 110, 86, r, Theme.accentSoft, Theme.accent)
            disc(ctx, 110 + r * 0.4, 86, 6, Theme.accent)
        } else if (d <= 14) {              // ovulation: open follicle, egg outside
            ctx.setLineDash([5, 4])
            ctx.strokeStyle = Theme.accent; ctx.lineWidth = 2
            ctx.beginPath(); ctx.arc(108, 86, 28, -Math.PI / 2 + 0.25, Math.PI / 2 - 0.25, true); ctx.stroke()
            ctx.setLineDash([])
            disc(ctx, 152, 52, 8, Theme.accent)
            ctx.strokeStyle = Theme.ochre; ctx.lineWidth = 2.5; ctx.lineCap = "round"
            line(ctx, 126, 68, 142, 60); line(ctx, 128, 78, 146, 74); line(ctx, 126, 88, 142, 92)
        } else if (d <= 25) {              // corpus luteum
            disc(ctx, 110, 86, 23 - Math.max(0, d - 22) * 2.5, Theme.ochre, Theme.line)
        } else {
            disc(ctx, 110, 86, 11, Theme.line)
        }
        label(ctx, "ovary", 110, 166, false)
    }

    function paintLining(ctx) {
        const d = day, base = 142, h = liningMm * 6.6, w = 148, x = 36
        ctx.fillStyle = Theme.madderSoft; ctx.fillRect(x, base, w, 22)
        ctx.strokeStyle = Theme.madder; ctx.lineWidth = 1; ctx.strokeRect(x, base, w, 22)
        const col = d <= 5 ? Theme.madder : d <= 13 ? Theme.accent : d <= 15 ? Theme.ochre : Theme.indigo
        ctx.globalAlpha = 0.3; ctx.fillStyle = col; ctx.fillRect(x, base - h, w, h)
        ctx.globalAlpha = 1; ctx.strokeStyle = col; ctx.lineWidth = 1.5; ctx.strokeRect(x, base - h, w, h)
        ctx.lineWidth = 2
        for (let g = 0; g < 6; ++g) {      // glands: broken, straight, then coiled
            const gx = x + 16 + g * 23
            ctx.beginPath(); ctx.moveTo(gx, base)
            if (d <= 5) {
                ctx.setLineDash([3, 3]); ctx.lineTo(gx, base - Math.max(h - 3, 3))
            } else if (d <= 15) {
                ctx.lineTo(gx, base - (h - 5))
            } else {
                let y = base
                for (let k = 1; k <= 5; ++k) {
                    ctx.quadraticCurveTo(gx + (k % 2 ? 6 : -6), y - h / 6, gx, y - h / 5)
                    y -= h / 5
                }
            }
            ctx.stroke(); ctx.setLineDash([])
        }
        if (d <= 5) {                      // shedding
            ctx.strokeStyle = Theme.madder
            line(ctx, 110, base - h - 6, 110, base - h - 26)
            ctx.beginPath(); ctx.moveTo(104, base - h - 22); ctx.lineTo(110, base - h - 30)
            ctx.lineTo(116, base - h - 22); ctx.stroke()
        }
        label(ctx, "about " + liningMm.toFixed(1) + " mm", 110, Math.max(14, base - h - 36), true)
        label(ctx, "muscle wall below", 110, base + 36, false)
    }

    function paintMucus(ctx) {
        const fertile = day >= 10 && day <= 15
        ctx.fillStyle = Theme.surface; ctx.fillRect(36, 18, 148, 128)
        ctx.strokeStyle = Theme.line; ctx.lineWidth = 1.5; ctx.strokeRect(36, 18, 148, 128)
        const col = fertile ? Theme.accent : Theme.ink2
        ctx.strokeStyle = col
        if (fertile) {                     // open channels
            ctx.lineWidth = 1.6; ctx.globalAlpha = 0.65
            for (let i = 0; i < 7; ++i) {
                const x = 48 + i * 19
                ctx.beginPath(); ctx.moveTo(x, 142); ctx.quadraticCurveTo(x + 4, 82, x, 22); ctx.stroke()
            }
            ctx.globalAlpha = 1
            for (const p of [[67, 112], [105, 96], [143, 118]]) {
                disc(ctx, p[0], p[1], 4.5, Theme.madder)
                ctx.strokeStyle = Theme.madder; ctx.lineWidth = 1.5
                ctx.beginPath(); ctx.moveTo(p[0], p[1] + 5)
                ctx.quadraticCurveTo(p[0] + 4, p[1] + 12, p[0] - 1, p[1] + 18); ctx.stroke()
            }
            label(ctx, "open channels — sperm pass", 110, 162, true)
        } else {                           // a dense mesh
            ctx.lineWidth = 1.4; ctx.globalAlpha = 0.5
            for (let j = 0; j < 8; ++j) {
                line(ctx, 36, 26 + j * 16, 184, 26 + j * 16)
                line(ctx, 42 + j * 18, 18, 42 + j * 18, 146)
            }
            ctx.globalAlpha = 0.8
            for (const p of [[70, 136], [108, 138], [146, 135]])
                disc(ctx, p[0], p[1], 4.5, Theme.madder)
            ctx.globalAlpha = 1
            label(ctx, "sperm cannot get through", 110, 162, false)
        }
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const s = Math.min(width / 220, height / 180)
        ctx.translate((width - 220 * s) / 2, (height - 180 * s) / 2)
        ctx.scale(s, s)
        if (kind === "lining") paintLining(ctx)
        else if (kind === "mucus") paintMucus(ctx)
        else paintOvary(ctx)
    }
}

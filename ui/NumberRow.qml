import QtQuick
import QtQuick.Layouts

// A labelled number with − and + buttons. `valueText` replaces the bare
// number when it needs a unit or another form ("20:00", "2 days").
RowLayout {
    id: numberRow
    property string label
    property int value: 0
    property int from: 0
    property int to: 99
    property int stepSize: 1
    property string valueText
    signal edited(int value)

    // Plain arithmetic: a hidden SpinBox ignored increase() on Android.
    function step(by) {
        const next = Math.max(from, Math.min(to, value + by * stepSize))
        if (next === value)
            return
        value = next
        edited(next)
    }

    Layout.fillWidth: true
    spacing: 8
    Body { text: numberRow.label }
    AppButton {
        text: "−"
        Accessible.name: numberRow.label + ": less"
        enabled: numberRow.value > numberRow.from
        autoRepeat: true
        onClicked: numberRow.step(-1)
    }
    Text {
        text: numberRow.valueText.length ? numberRow.valueText : numberRow.value
        color: Theme.ink
        font.pixelSize: Theme.body
        font.weight: Font.Medium
        horizontalAlignment: Text.AlignHCenter
        Layout.preferredWidth: 110
    }
    AppButton {
        text: "+"
        Accessible.name: numberRow.label + ": more"
        enabled: numberRow.value < numberRow.to
        autoRepeat: true
        onClicked: numberRow.step(1)
    }
}

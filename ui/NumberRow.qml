import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A labelled number with − and + buttons. `valueText` replaces the bare
// number when it needs a unit or another form ("20:00", "2 days").
RowLayout {
    id: numberRow
    property string label
    property alias value: spin.value
    property alias from: spin.from
    property alias to: spin.to
    property alias stepSize: spin.stepSize
    property string valueText
    signal edited(int value)

    Layout.fillWidth: true
    spacing: 8
    Body { text: numberRow.label }
    AppButton {
        text: "−"
        Accessible.name: numberRow.label + ": less"
        onClicked: { spin.decrease(); numberRow.edited(spin.value) }
    }
    Text {
        text: numberRow.valueText.length ? numberRow.valueText : spin.value
        color: Theme.ink
        font.pixelSize: Theme.body
        font.weight: Font.Medium
        horizontalAlignment: Text.AlignHCenter
        Layout.preferredWidth: 110
    }
    AppButton {
        text: "+"
        Accessible.name: numberRow.label + ": more"
        onClicked: { spin.increase(); numberRow.edited(spin.value) }
    }
    SpinBox { id: spin; visible: false }
}

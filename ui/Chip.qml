import QtQuick
import QtQuick.Templates as T

// A toggle chip. A chosen chip shows a tick as well as a colour.
T.AbstractButton {
    id: chip
    property color tone: Theme.accent
    // Our own flag, not AbstractButton.checked: the view model owns the
    // state, so a click must not flip anything by itself.
    property bool selected: false

    implicitHeight: Theme.touch
    implicitWidth: label.implicitWidth + 28
    Accessible.role: Accessible.CheckBox
    Accessible.name: text
    Accessible.checkable: true
    Accessible.checked: selected

    background: Rectangle {
        radius: height / 2
        color: chip.selected ? chip.tone : Theme.surface
        border.color: chip.visualFocus ? Theme.ink : (chip.selected ? chip.tone : Theme.line)
        border.width: chip.visualFocus ? 3 : 1
        opacity: chip.enabled ? 1 : 0.45
    }
    contentItem: Text {
        id: label
        text: (chip.selected ? "✓ " : "") + chip.text
        color: chip.selected ? Theme.on : Theme.ink
        font.pixelSize: Math.round(15 * Theme.scale)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}

import QtQuick
import QtQuick.Templates as T

// kind: "plain", "primary", "warn" or "ghost".
T.Button {
    id: button
    property string kind: "plain"

    implicitHeight: Theme.touch
    implicitWidth: label.implicitWidth + (kind === "ghost" ? 12 : 28)
    Accessible.role: Accessible.Button
    Accessible.name: text

    background: Rectangle {
        radius: 12
        color: button.kind === "primary" ? Theme.accent
             : button.kind === "ghost" ? "transparent"
             : (button.down ? Theme.sunk : Theme.surface)
        border.width: button.visualFocus ? 3 : (button.kind === "ghost" ? 0 : 1)
        border.color: button.visualFocus ? Theme.ink
                    : button.kind === "primary" ? Theme.accent
                    : button.kind === "warn" ? Theme.madder : Theme.line
        opacity: button.enabled ? (button.down ? 0.85 : 1) : 0.45
    }
    contentItem: Text {
        id: label
        text: button.text
        color: button.kind === "primary" ? Theme.on
             : button.kind === "warn" ? Theme.madder
             : button.kind === "ghost" ? Theme.accent : Theme.ink
        font.pixelSize: Theme.body
        font.weight: Font.Medium
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A labelled switch with optional help text. The whole row is the target.
RowLayout {
    id: row
    property string text
    property string help
    property bool checked: false
    signal toggled(bool checked)

    Layout.fillWidth: true
    spacing: 12

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2
        Body { text: row.text }
        Body { text: row.help; muted: true; size: Theme.tiny; visible: row.help.length > 0 }
    }
    Switch {
        id: control
        checked: row.checked
        implicitHeight: Theme.touch
        Accessible.name: row.text
        Accessible.description: row.help
        onToggled: row.toggled(checked)
        indicator: Rectangle {
            implicitWidth: 48
            implicitHeight: 28
            x: control.leftPadding
            y: (control.height - height) / 2
            radius: 14
            color: control.checked ? Theme.accent : Theme.sunk
            border.color: control.visualFocus ? Theme.ink : (control.checked ? Theme.accent : Theme.line)
            border.width: control.visualFocus ? 3 : 1
            Rectangle {
                x: control.checked ? parent.width - width - 3 : 3
                y: 3
                width: 22
                height: 22
                radius: 11
                color: control.checked ? Theme.on : Theme.ink2
            }
        }
    }
}

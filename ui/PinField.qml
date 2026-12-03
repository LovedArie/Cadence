import QtQuick
import QtQuick.Controls.Basic

// A field for a 4–8 digit PIN. The digits are never shown.
TextField {
    id: field
    property string label: "PIN"

    implicitHeight: Theme.touch
    echoMode: TextInput.Password
    inputMethodHints: Qt.ImhDigitsOnly | Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
    validator: RegularExpressionValidator { regularExpression: /[0-9]{0,8}/ }
    maximumLength: 8
    placeholderText: label
    placeholderTextColor: Theme.ink2
    color: Theme.ink
    font.pixelSize: Theme.body
    Accessible.name: label
    Accessible.passwordEdit: true
    background: Rectangle {
        radius: 10
        color: Theme.surface
        border.color: field.activeFocus ? Theme.accent : Theme.line
        border.width: field.activeFocus ? 2 : 1
    }
}

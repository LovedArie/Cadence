import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Cadence.Backend

// Covers the whole app while it is locked (UC-18). Nothing of her log is
// on this screen: no name, no date, no count.
Rectangle {
    id: screen
    color: Theme.paper

    onVisibleChanged: {
        pin.text = ""
        forgot.open = false
        if (visible)
            pin.forceActiveFocus()
    }

    function tryUnlock() {
        if (!LockVM.unlock(pin.text))
            pin.text = ""
    }

    // Swallow every touch, so nothing underneath can be reached.
    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onWheel: (wheel) => wheel.accepted = true }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 340)
        spacing: 14

        Heading { text: "Cadence is locked"; size: 24; horizontalAlignment: Text.AlignHCenter }
        Body { text: "Enter your PIN to open it."; muted: true; horizontalAlignment: Text.AlignHCenter }
        PinField {
            id: pin
            Layout.fillWidth: true
            enabled: LockVM.waitSeconds === 0
            horizontalAlignment: TextInput.AlignHCenter
            onAccepted: screen.tryUnlock()
        }
        AppButton {
            Layout.fillWidth: true
            kind: "primary"
            text: "Unlock"
            enabled: LockVM.waitSeconds === 0 && LockVM.acceptable(pin.text)
            onClicked: screen.tryUnlock()
        }
        Body {
            visible: text.length > 0
            text: LockVM.message
            horizontalAlignment: Text.AlignHCenter
            Accessible.role: Accessible.AlertMessage
        }
        AppButton {
            Layout.alignment: Qt.AlignHCenter
            kind: "ghost"
            text: "I forgot my PIN"
            visible: !forgot.open
            onClicked: forgot.open = true
        }
        Card {
            id: forgot
            property bool open: false
            visible: open
            Body { text: "A PIN cannot be recovered. The only way back in is to delete everything Cadence holds on this device and start again. If you saved a copy of your log, you can open it afterwards."; size: Theme.small }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                AppButton { Layout.fillWidth: true; text: "Cancel"; onClicked: forgot.open = false }
                AppButton { Layout.fillWidth: true; kind: "warn"; text: "Delete everything"; onClicked: LockVM.eraseAndUnlock() }
            }
        }
    }
}

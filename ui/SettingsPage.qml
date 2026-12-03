import QtCore
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import Cadence.Backend

ScrollPage {
    id: page
    title: "Settings"

    Card {
        Heading { text: "You"; size: 17 }
        Body { text: "Name"; muted: true; size: Theme.small }
        TextField {
            id: nameField
            Layout.fillWidth: true
            implicitHeight: Theme.touch
            text: SettingsVM.name
            placeholderText: "Optional. Stays on this device."
            placeholderTextColor: Theme.ink2
            color: Theme.ink
            font.pixelSize: Theme.body
            Accessible.name: "Name"
            background: Rectangle {
                radius: 10
                color: Theme.surface
                border.color: nameField.activeFocus ? Theme.accent : Theme.line
                border.width: nameField.activeFocus ? 2 : 1
            }
            onEditingFinished: SettingsVM.name = text
        }
        ToggleRow {
            text: "I use hormonal birth control"
            help: "Hides phases, ovulation and fertile days. Bleeds are still logged and predicted."
            checked: SettingsVM.birthControl
            onToggled: (on) => SettingsVM.birthControl = on
        }
    }

    Card {
        Heading { text: "What Cadence shows"; size: 17 }
        ToggleRow {
            text: "Predictions"
            help: "The range for your next period."
            checked: SettingsVM.showPredictions
            onToggled: (on) => SettingsVM.showPredictions = on
        }
        ToggleRow {
            visible: !SettingsVM.birthControl
            text: "Fertile days and chance"
            help: "Estimates. Not birth control."
            checked: SettingsVM.showFertility
            onToggled: (on) => SettingsVM.showFertility = on
        }
        ToggleRow {
            text: "Heads-ups"
            help: "Signs you often log around this point in your cycle."
            checked: SettingsVM.headsUps
            onToggled: (on) => SettingsVM.headsUps = on
        }
    }

    Card {
        Heading { text: "Text size"; size: 17 }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: [{ label: "Normal", value: 1.0 }, { label: "Large", value: 1.25 },
                        { label: "Larger", value: 1.5 }, { label: "Largest", value: 2.0 }]
                Chip {
                    required property var modelData
                    text: modelData.label
                    selected: Math.abs(SettingsVM.textScale - modelData.value) < 0.01
                    onClicked: SettingsVM.textScale = modelData.value
                }
            }
        }
    }

    Card {
        Heading { text: "Your data"; size: 17 }
        Body { text: "Your log lives in one file on this device. Cadence has no account, no server and no trackers in this version."; size: Theme.small }
        AppButton { Layout.fillWidth: true; text: "Save a copy (JSON)…"; onClicked: exportDialog.open() }
        AppButton { Layout.fillWidth: true; text: "Open a saved copy…"; onClicked: importDialog.open() }
        AppButton { Layout.fillWidth: true; text: "Replace with sample data"; onClicked: sampleConfirm.open() }
        AppButton { Layout.fillWidth: true; kind: "warn"; text: "Delete everything"; onClicked: eraseConfirm.open() }
        Body {
            visible: SettingsVM.message.length > 0
            text: SettingsVM.message
            size: Theme.small
            Accessible.role: Accessible.AlertMessage
        }
    }

    Card {
        Heading { text: "Not in this version yet"; size: 17 }
        Body { text: "Sharing with another person, the optional account with encrypted sync, the app lock, reminders and the clinician report are designed but not built. Nothing leaves this device."; size: Theme.small }
    }

    Card {
        Heading { text: "About"; size: 17 }
        Body { text: "Cadence is not birth control and does not diagnose anything. Its estimates come from your own log; the education content comes from the Female Cycle Atlas."; size: Theme.small }
        Body { text: SettingsVM.diagnostics; muted: true; size: Theme.tiny }
    }

    FileDialog {
        id: exportDialog
        title: "Save a copy of your log"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["JSON files (*.json)"]
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: SettingsVM.exportTo(selectedFile)
    }
    FileDialog {
        id: importDialog
        title: "Open a saved copy"
        fileMode: FileDialog.OpenFile
        nameFilters: ["JSON files (*.json)"]
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: SettingsVM.importFrom(selectedFile)
    }

    component Confirm: Popup {
        id: confirm
        property string heading
        property string body
        property string action
        signal confirmed()
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 380)
        modal: true
        padding: 20
        background: Rectangle { color: Theme.surface; radius: 16; border.color: Theme.line }
        contentItem: ColumnLayout {
            spacing: 12
            Heading { text: confirm.heading }
            Body { text: confirm.body }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 8
                AppButton { text: "Cancel"; onClicked: confirm.close() }
                AppButton { kind: "warn"; text: confirm.action; onClicked: { confirm.close(); confirm.confirmed() } }
            }
        }
    }
    Confirm {
        id: sampleConfirm
        heading: "Replace your log with sample data?"
        body: "Everything you logged on this device is replaced by a made-up ten-month log. Save a copy first if you want to keep yours."
        action: "Replace"
        onConfirmed: SettingsVM.loadSample()
    }
    Confirm {
        id: eraseConfirm
        heading: "Delete everything?"
        body: "Every day, answer and setting is removed from this device. This cannot be undone."
        action: "Delete"
        onConfirmed: SettingsVM.eraseEverything()
    }
}

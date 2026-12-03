import QtCore
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import Cadence.Backend

ScrollPage {
    id: page
    title: "Settings"
    signal shareRequested()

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
        Heading { text: "Reminders"; size: 17 }
        Body {
            visible: !SettingsVM.remindersAvailable
            text: "Reminders need the Android app. This version of Cadence cannot show notifications on this system."
            size: Theme.small
        }
        ColumnLayout {
            visible: SettingsVM.remindersAvailable
            Layout.fillWidth: true
            spacing: 10
            ToggleRow {
                text: "Before my period"
                help: "Once, a few days before the range for your next period opens."
                checked: SettingsVM.periodReminder
                onToggled: (on) => SettingsVM.periodReminder = on
            }
            NumberRow {
                visible: SettingsVM.periodReminder
                label: "How early"
                from: 1; to: 5
                value: SettingsVM.reminderDaysBefore
                valueText: value === 1 ? "1 day" : value + " days"
                onEdited: (v) => SettingsVM.reminderDaysBefore = v
            }
            ToggleRow {
                text: "Log today"
                help: "Each day at your chosen time, unless that day already has an entry."
                checked: SettingsVM.dailyReminder
                onToggled: (on) => SettingsVM.dailyReminder = on
            }
            NumberRow {
                visible: SettingsVM.dailyReminder
                label: "Time"
                from: 0; to: 1425; stepSize: 15
                value: SettingsVM.dailyReminderMinute
                valueText: SettingsVM.dailyReminderTime
                onEdited: (v) => SettingsVM.dailyReminderMinute = v
            }
            ToggleRow {
                text: "Discreet wording"
                help: "A reminder will say: “" + SettingsVM.reminderPreview + "”"
                checked: SettingsVM.discreetReminders
                onToggled: (on) => SettingsVM.discreetReminders = on
            }
            Body {
                visible: (SettingsVM.periodReminder || SettingsVM.dailyReminder) && !SettingsVM.remindersAllowed
                text: "Android is not letting Cadence show notifications. Allow them in the system settings for Cadence, or nothing will appear."
                size: Theme.small
                Accessible.role: Accessible.AlertMessage
            }
            AppButton { Layout.fillWidth: true; text: "Show a test reminder now"; onClicked: SettingsVM.sendTestReminder() }
            Body { text: "Reminders are set on this device only. Android may show one a few minutes late."; muted: true; size: Theme.tiny }
        }
    }

    Card {
        Heading { text: "App lock"; size: 17 }
        Body {
            text: LockVM.enabled
                ? "On. Cadence asks for your PIN when it opens and after a minute in the background."
                : "Off. A PIN keeps Cadence closed to someone holding your unlocked phone."
            size: Theme.small
        }
        Body { text: "The lock guards the screen. It does not encrypt the file your log is kept in, and a forgotten PIN cannot be recovered."; muted: true; size: Theme.tiny }
        AppButton { Layout.fillWidth: true; visible: !LockVM.enabled; text: "Set a PIN…"; onClicked: pinPopup.start(false) }
        AppButton { Layout.fillWidth: true; visible: LockVM.enabled; text: "Lock now"; onClicked: LockVM.lockNow() }
        AppButton { Layout.fillWidth: true; visible: LockVM.enabled; text: "Remove the PIN…"; onClicked: pinPopup.start(true) }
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
        Heading { text: "For a clinician visit"; size: 17 }
        Body { text: "One page with your last 6 cycles, anything worth asking about, signs that repeat and a temperature chart. Notes and private days’ details are left out. It is saved on this device; nothing is sent."; size: Theme.small }
        ToggleRow {
            id: reportName
            text: "Put my name on it"
            onToggled: (on) => checked = on
        }
        AppButton { Layout.fillWidth: true; text: "Save the page…"; onClicked: reportDialog.open() }
    }

    Card {
        Heading { text: "Your data"; size: 17 }
        Body { text: "Your log lives in one file on this device. Cadence has no account and no trackers. Nothing is sent anywhere unless you turn sharing on."; size: Theme.small }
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
        Heading { text: "Sharing"; size: 17 }
        Body {
            text: ShareVM.available
                  ? "Sharing with " + ShareVM.shares.length + (ShareVM.shares.length === 1 ? " person" : " people") + ". Each sees only what you chose, locked so only their phone can open it."
                  : "Off. Nothing leaves this device. You can share chosen parts of your cycle with someone, or view what someone shares with you."
            size: Theme.small
        }
        AppButton { Layout.fillWidth: true; text: "Open sharing"; onClicked: page.shareRequested() }
    }

    Card {
        Heading { text: "Not in this version yet"; size: 17 }
        Body { text: "The optional account with encrypted sync between your own devices is designed but not built."; size: Theme.small }
    }

    Card {
        Heading { text: "About"; size: 17 }
        Body { text: "Cadence is not birth control and does not diagnose anything. Its estimates come from your own log; the education content comes from the Female Cycle Atlas."; size: Theme.small }
        Body { text: SettingsVM.diagnostics; muted: true; size: Theme.tiny }
    }

    FileDialog {
        id: reportDialog
        title: "Save the page for a clinician"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "html"
        nameFilters: ["Web pages (*.html)"]
        currentFolder: StandardPaths.writableLocation(StandardPaths.DocumentsLocation)
        onAccepted: SettingsVM.saveReport(selectedFile, reportName.checked)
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

    Popup {
        id: pinPopup
        property bool removing: false
        property string problem
        function start(remove) {
            removing = remove
            problem = ""
            first.text = ""
            second.text = ""
            open()
            first.forceActiveFocus()
        }
        function finish() {
            if (removing) {
                if (LockVM.removePin(first.text)) close()
                else { problem = LockVM.message; first.text = "" }
            } else if (first.text !== second.text) {
                problem = "The two PINs are not the same."
            } else if (LockVM.setPin(first.text)) {
                close()
            }
        }
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 380)
        modal: true
        padding: 20
        background: Rectangle { color: Theme.surface; radius: 16; border.color: Theme.line }
        contentItem: ColumnLayout {
            spacing: 12
            Heading { text: pinPopup.removing ? "Remove the PIN" : "Set a PIN" }
            Body { text: pinPopup.removing ? "Enter your PIN to switch the lock off." : "4 to 8 digits. Choose one you will remember: it cannot be recovered."; size: Theme.small }
            PinField { id: first; Layout.fillWidth: true; label: "PIN" }
            PinField { id: second; Layout.fillWidth: true; label: "PIN again"; visible: !pinPopup.removing; onAccepted: pinPopup.finish() }
            Body { visible: text.length > 0; text: pinPopup.problem; size: Theme.small; Accessible.role: Accessible.AlertMessage }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                spacing: 8
                AppButton { text: "Cancel"; onClicked: pinPopup.close() }
                AppButton {
                    kind: "primary"
                    text: pinPopup.removing ? "Remove" : "Set PIN"
                    enabled: LockVM.acceptable(first.text) && (pinPopup.removing || LockVM.acceptable(second.text))
                    onClicked: pinPopup.finish()
                }
            }
        }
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

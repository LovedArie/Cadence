import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Cadence.Backend

// First run. Everything is optional: she can start with nothing.
ScrollPage {
    id: page
    title: "Welcome to Cadence"
    subtitle: "A cycle calendar that learns from your own log."

    property bool knowsStart: false
    property bool knowsLength: false

    Card {
        Body { text: "Your log stays on this device. No account, no trackers." }
        Body { text: "Cadence is not birth control and does not diagnose anything."; font.weight: Font.Medium }
    }

    Card {
        Heading { text: "A few optional answers"; size: 17 }
        Body { text: "They give Cadence a starting point. It learns the rest from what you log."; muted: true; size: Theme.small }

        Body { text: "What should Cadence call you?"; muted: true; size: Theme.small }
        TextField {
            id: nameField
            Layout.fillWidth: true
            implicitHeight: Theme.touch
            placeholderText: "Optional"
            placeholderTextColor: Theme.ink2
            color: Theme.ink
            font.pixelSize: Theme.body
            Accessible.name: "Your name, optional"
            background: Rectangle {
                radius: 10
                color: Theme.surface
                border.color: nameField.activeFocus ? Theme.accent : Theme.line
                border.width: nameField.activeFocus ? 2 : 1
            }
        }

        ToggleRow {
            text: "I remember when my last period started"
            checked: page.knowsStart
            onToggled: (on) => page.knowsStart = on
        }
        NumberRow {
            id: startRow
            visible: page.knowsStart
            label: "It started"
            from: 0; to: 60; value: 14
            valueText: SettingsVM.daysAgoText(value)
        }

        ToggleRow {
            text: "I know my usual cycle length"
            help: "From one period’s first day to the next."
            checked: page.knowsLength
            onToggled: (on) => page.knowsLength = on
        }
        NumberRow {
            id: lengthRow
            visible: page.knowsLength
            label: "Days"
            from: 18; to: 60; value: 29
        }
        NumberRow {
            id: periodRow
            label: "My period usually lasts"
            from: 1; to: 12; value: 5
            valueText: value === 1 ? "1 day" : value + " days"
        }

        ToggleRow {
            id: hbcRow
            property bool on: false
            text: "I use hormonal birth control"
            help: "Cadence then hides phases, ovulation and fertile days."
            checked: on
            onToggled: (value) => on = value
        }
    }

    AppButton {
        Layout.fillWidth: true
        kind: "primary"
        text: "Start"
        onClicked: SettingsVM.completeSetup(nameField.text,
                                            page.knowsStart ? SettingsVM.daysAgoKey(startRow.value) : "",
                                            page.knowsLength ? lengthRow.value : 0,
                                            periodRow.value, hbcRow.on)
    }
    AppButton {
        Layout.fillWidth: true
        text: "Try with sample data"
        onClicked: SettingsVM.loadSample()
    }
}

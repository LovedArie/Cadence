import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Cadence.Backend

// The log sheet for one day. Every tap saves at once.
Drawer {
    id: sheet
    edge: Qt.BottomEdge
    width: parent ? parent.width : 0
    height: parent ? Math.round(parent.height * 0.9) : 0
    modal: true
    // The fields are typed into, so their bindings do not survive; refill
    // them each time the sheet opens on a day.
    onAboutToShow: {
        noteField.text = LogVM.note
        tempField.text = LogVM.tempText
    }
    onClosed: LogVM.setNote(noteField.text)

    background: Rectangle {
        color: Theme.paper
        radius: 20
        Rectangle { // square off the bottom corners
            anchors.bottom: parent.bottom
            width: parent.width
            height: 20
            color: Theme.paper
        }
    }

    component Section: ColumnLayout {
        property string title
        default property alias content: inner.data
        Layout.fillWidth: true
        spacing: 6
        Body { text: parent.title; muted: true; size: Theme.small; font.weight: Font.Medium }
        Flow { id: inner; Layout.fillWidth: true; spacing: 8 }
    }

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.implicitHeight + 48 + SafeArea.margins.bottom
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: column
            x: (parent.width - width) / 2
            y: 16
            width: Math.min(sheet.width - 32, 520)
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                Heading { text: LogVM.dateText; size: 22 }
                AppButton { text: "Done"; kind: "primary"; onClicked: sheet.close() }
            }

            Body {
                visible: LogVM.chanceText.length > 0
                text: LogVM.chanceText
                muted: true
                size: Theme.small
            }
            Body {
                visible: LogVM.isFuture
                text: "You can log this day once it arrives."
            }

            ColumnLayout {
                visible: !LogVM.isFuture
                Layout.fillWidth: true
                spacing: 16

                Section {
                    title: "Bleeding"
                    Repeater {
                        model: ["None", "Spotting", "Light", "Medium", "Heavy"]
                        Chip {
                            required property int index
                            required property string modelData
                            text: modelData
                            tone: Theme.madder
                            selected: LogVM.flow === index
                            onClicked: LogVM.setFlow(index)
                        }
                    }
                }
                ToggleRow {
                    visible: LogVM.flow === 4
                    text: "Soaked through a pad or tampon in under 2 hours?"
                    checked: LogVM.soak
                    onToggled: (on) => LogVM.setSoak(on)
                }
                Section {
                    visible: LogVM.askStart
                    title: "This is close to your last period. Which is it?"
                    Chip { text: "New period"; selected: LogVM.startAnswer === 1; onClicked: LogVM.setStartAnswer(selected ? 0 : 1) }
                    Chip { text: "Between periods"; selected: LogVM.startAnswer === 2; onClicked: LogVM.setStartAnswer(selected ? 0 : 2) }
                }

                Section {
                    title: "Pain"
                    Repeater {
                        model: LogVM.painOptions
                        Chip {
                            required property var modelData
                            text: modelData.label
                            selected: LogVM.signs.includes(modelData.id)
                            onClicked: LogVM.toggleSign("pain", modelData.id)
                        }
                    }
                }
                Section {
                    title: "Body"
                    Repeater {
                        model: LogVM.bodyOptions
                        Chip {
                            required property var modelData
                            text: modelData.label
                            selected: LogVM.signs.includes(modelData.id)
                            onClicked: LogVM.toggleSign("body", modelData.id)
                        }
                    }
                }
                Section {
                    title: "Feelings"
                    Repeater {
                        model: LogVM.feelOptions
                        Chip {
                            required property var modelData
                            text: modelData.label
                            tone: Theme.indigo
                            selected: LogVM.signs.includes(modelData.id)
                            onClicked: LogVM.toggleSign("feel", modelData.id)
                        }
                    }
                }

                Section {
                    visible: LogVM.markersShown
                    title: "Cervical mucus"
                    Repeater {
                        model: ["Dry", "Sticky", "Creamy", "Watery", "Egg-white"]
                        Chip {
                            required property int index
                            required property string modelData
                            text: modelData
                            selected: LogVM.mucus === index + 1
                            onClicked: LogVM.setMucus(selected ? 0 : index + 1)
                        }
                    }
                }

                ColumnLayout {
                    visible: LogVM.markersShown
                    Layout.fillWidth: true
                    spacing: 6
                    Body { text: "Waking temperature (°C)"; muted: true; size: Theme.small; font.weight: Font.Medium }
                    TextField {
                        id: tempField
                        Layout.preferredWidth: 140
                        implicitHeight: Theme.touch
                        text: LogVM.tempText
                        placeholderText: "36.50"
                        inputMethodHints: Qt.ImhFormattedNumbersOnly
                        color: Theme.ink
                        placeholderTextColor: Theme.ink2
                        font.pixelSize: Theme.body
                        Accessible.name: "Waking temperature in degrees Celsius"
                        background: Rectangle {
                            radius: 10
                            color: Theme.surface
                            border.color: LogVM.tempError.length > 0 ? Theme.madder
                                        : (tempField.activeFocus ? Theme.accent : Theme.line)
                            border.width: tempField.activeFocus ? 2 : 1
                        }
                        onEditingFinished: LogVM.setTemp(text)
                    }
                    Body {
                        visible: LogVM.tempError.length > 0
                        text: LogVM.tempError
                        color: Theme.madder
                        size: Theme.small
                    }
                    ToggleRow {
                        visible: LogVM.tempText.length > 0
                        text: "Disturbed reading"
                        help: "Illness, alcohol or poor sleep. Cadence skips it when looking for a shift."
                        checked: LogVM.tempOff
                        onToggled: (on) => LogVM.setTempOff(on)
                    }
                }

                Section {
                    visible: LogVM.markersShown
                    title: "Ovulation test (LH)"
                    Chip { text: "Negative"; selected: LogVM.lh === 1; onClicked: LogVM.setLh(selected ? 0 : 1) }
                    Chip { text: "Positive"; tone: Theme.ochre; selected: LogVM.lh === 2; onClicked: LogVM.setLh(selected ? 0 : 2) }
                }

                ToggleRow {
                    text: "Sex"
                    help: "Never shared with anyone."
                    checked: LogVM.sex
                    onToggled: (on) => LogVM.setSex(on)
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Body { text: "Note"; muted: true; size: Theme.small; font.weight: Font.Medium }
                    TextArea {
                        id: noteField
                        Layout.fillWidth: true
                        implicitHeight: Math.max(88, contentHeight + 24)
                        text: LogVM.note
                        wrapMode: TextEdit.Wrap
                        color: Theme.ink
                        placeholderText: "Only you see notes."
                        placeholderTextColor: Theme.ink2
                        font.pixelSize: Theme.body
                        Accessible.name: "Note"
                        background: Rectangle {
                            radius: 10
                            color: Theme.surface
                            border.color: noteField.activeFocus ? Theme.accent : Theme.line
                            border.width: noteField.activeFocus ? 2 : 1
                        }
                        onEditingFinished: LogVM.setNote(text)
                    }
                }

                ToggleRow {
                    text: "Private day"
                    help: "A private day is left out of everything you share. Predictions still learn from it."
                    checked: LogVM.isPrivate
                    onToggled: (on) => LogVM.setPrivate(on)
                }

                AppButton {
                    kind: "warn"
                    text: "Clear this day"
                    onClicked: { noteField.text = ""; tempField.text = ""; LogVM.clearDay() }
                }
            }
        }
    }
}

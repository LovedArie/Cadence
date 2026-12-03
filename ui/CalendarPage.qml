import QtQuick
import QtQuick.Layouts
import Cadence.Backend

ScrollPage {
    id: page
    signal dayRequested(string key)

    title: "Calendar"

    RowLayout {
        Layout.fillWidth: true
        AppButton { text: "‹"; Accessible.name: "Previous month"; onClicked: CalendarVM.previousMonth() }
        Heading { text: CalendarVM.title; horizontalAlignment: Text.AlignHCenter }
        AppButton { text: "›"; Accessible.name: "Next month"; onClicked: CalendarVM.nextMonth() }
    }

    Card {
        padding: 10
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            spacing: 0
            Repeater {
                model: CalendarVM.weekdayNames
                Text {
                    required property string modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: modelData
                    color: Theme.ink2
                    font.pixelSize: Theme.tiny
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }

        GridLayout {
            id: grid
            Layout.fillWidth: true
            columns: 7
            rowSpacing: 2
            columnSpacing: 2

            Repeater {
                model: CalendarVM
                Item {
                    id: cell
                    required property string dateKey
                    required property int day
                    required property bool inMonth
                    required property bool isToday
                    required property bool isFuture
                    required property int flow
                    required property bool inRange
                    required property bool likely
                    required property bool fertile
                    required property int ovulation
                    required property bool logged
                    required property bool isPrivate
                    required property string spoken

                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: 52
                    opacity: inMonth ? 1 : 0.38
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: spoken
                    Accessible.onPressAction: page.dayRequested(dateKey)
                    Keys.onReturnPressed: page.dayRequested(dateKey)
                    Keys.onSpacePressed: page.dayRequested(dateKey)

                    Rectangle { // today, and keyboard focus
                        anchors.fill: parent
                        radius: 10
                        color: "transparent"
                        border.color: cell.activeFocus ? Theme.accent : Theme.ink
                        border.width: cell.activeFocus ? 3 : (cell.isToday ? 2 : 0)
                    }
                    Rectangle { // period (solid), most likely (soft), may start (outline)
                        anchors.centerIn: parent
                        width: 32; height: 32; radius: 16
                        visible: cell.flow >= 2 || cell.likely || cell.inRange
                        color: cell.flow >= 2 ? Theme.madder : (cell.likely ? Theme.madderSoft : "transparent")
                        opacity: cell.flow === 2 ? 0.6 : (cell.flow === 3 ? 0.8 : 1)
                        border.color: Theme.madder
                        border.width: cell.flow >= 2 ? 0 : 1
                    }
                    Text {
                        anchors.centerIn: parent
                        text: cell.day
                        color: cell.flow >= 2 ? Theme.on : Theme.ink
                        font.pixelSize: 15
                        font.weight: cell.isToday ? Font.Bold : Font.Normal
                    }
                    Rectangle { // spotting: small disc under the number
                        visible: cell.flow === 1
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: parent.height - 15
                        width: 6; height: 6; radius: 3
                        color: Theme.madder
                    }
                    Rectangle { // possible fertile day: bar along the bottom
                        visible: cell.fertile
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: parent.height - 6
                        width: parent.width - 10; height: 4; radius: 2
                        color: Theme.accent
                    }
                    Rectangle { // ovulation: diamond, filled when confirmed
                        visible: cell.ovulation > 0
                        x: parent.width - 13; y: 5
                        width: 8; height: 8
                        rotation: 45
                        color: cell.ovulation === 2 ? Theme.ochre : "transparent"
                        border.color: Theme.ochre
                        border.width: 1.5
                    }
                    Rectangle { // something logged: dot; hollow on a private day
                        visible: cell.logged || cell.isPrivate
                        x: 5; y: 5
                        width: 6; height: 6; radius: 3
                        color: cell.isPrivate ? "transparent" : Theme.ink2
                        border.color: Theme.ink2
                        border.width: 1.5
                    }
                    TapHandler { onTapped: page.dayRequested(cell.dateKey) }
                }
            }
        }
    }

    AppButton {
        visible: !CalendarVM.showsToday
        Layout.alignment: Qt.AlignHCenter
        kind: "ghost"
        text: "Back to today"
        onClicked: CalendarVM.goToToday()
    }

    Flow {
        Layout.fillWidth: true
        spacing: 12
        LegendItem { kind: "period"; text: "Period" }
        LegendItem { kind: "spot"; text: "Spotting" }
        LegendItem { kind: "likely"; text: "Most likely" }
        LegendItem { kind: "range"; text: "May start" }
        LegendItem { kind: "fertile"; text: "Possible fertile days" }
        LegendItem { kind: "ovulation"; text: "Ovulation, from your signs" }
        LegendItem { kind: "ovulationEstimate"; text: "Ovulation estimate" }
        LegendItem { kind: "logged"; text: "Something logged" }
        LegendItem { kind: "private"; text: "Private day" }
    }
    Body {
        text: "Unmarked days are not “no chance” days. Estimate. Not birth control."
        muted: true
        size: Theme.tiny
    }
}

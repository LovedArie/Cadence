import QtQuick
import QtQuick.Layouts

// What a Viewer sees (UC-15), and her preview of it (UC-12): the same
// cards from the same data, so the preview cannot drift from the truth.
ColumnLayout {
    id: viewer
    property var card: ({})
    Layout.fillWidth: true
    spacing: 14

    Card {
        spacing: 2
        Body { text: "Shared with you"; muted: true; size: Theme.small }
        Heading { text: viewer.card.title || ""; size: 24 }
    }

    Card {
        visible: !viewer.card.shared
        Heading { text: viewer.card.offTitle || ""; size: 17 }
        Body { text: viewer.card.offText || ""; muted: true; size: Theme.small }
    }

    Card {
        visible: !!viewer.card.phaseLabel
        RowLayout {
            Layout.fillWidth: true
            Heading { text: "Today"; size: 17 }
            Badge { text: viewer.card.phaseLabel || "" }
        }
        Body { text: viewer.card.cycleDayText || ""; muted: true; size: Theme.small; visible: text.length > 0 }
        Body { text: viewer.card.phaseText || ""; size: Theme.small }
    }

    Card {
        visible: !!viewer.card.nextText
        Heading { text: "Next period"; size: 17 }
        Heading { text: viewer.card.nextText || ""; size: 22 }
        Body { text: viewer.card.aheadText || ""; muted: true; size: Theme.small; visible: text.length > 0 }
    }

    Card {
        visible: !!viewer.card.cells
        Heading { text: viewer.card.monthTitle || ""; size: 17 }
        GridLayout {
            Layout.fillWidth: true
            columns: 7
            rowSpacing: 4
            columnSpacing: 4
            Repeater {
                model: viewer.card.weekdays || []
                Text {
                    required property string modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1 // seven equal columns
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    color: Theme.ink2
                    font.pixelSize: Theme.tiny
                }
            }
            Repeater {
                model: viewer.card.cells || []
                Rectangle {
                    id: cell
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: 40
                    radius: 10
                    opacity: modelData.inMonth ? 1 : 0.35
                    color: modelData.period ? Theme.madder : "transparent"
                    border.width: modelData.today ? 2 : (modelData.predicted ? 1 : 0)
                    border.color: modelData.today ? Theme.ink : Theme.madder
                    Accessible.role: Accessible.StaticText
                    Accessible.name: modelData.spoken
                    Text {
                        anchors.centerIn: parent
                        text: cell.modelData.n
                        color: cell.modelData.period ? Theme.on : Theme.ink
                        font.pixelSize: Theme.small
                    }
                    Rectangle { // possible fertile day: a bar under the number
                        visible: cell.modelData.fertile
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 4
                        width: 14; height: 3; radius: 1.5
                        color: Theme.accent
                    }
                }
            }
        }
        Flow {
            Layout.fillWidth: true
            spacing: 12
            LegendItem { visible: !!viewer.card.showPeriod; kind: "period"; text: "Period" }
            LegendItem { visible: !!viewer.card.showPredicted; kind: "range"; text: "Likely period" }
            LegendItem { visible: !!viewer.card.showFertile; kind: "fertile"; text: "Possible fertile days" }
        }
        Body { text: viewer.card.fertileText || ""; size: Theme.small; visible: text.length > 0 }
    }

    component SignList: Card {
        id: signList
        property string heading
        property var rows: []
        visible: rows.length > 0
        Heading { text: signList.heading; size: 17 }
        Repeater {
            model: signList.rows
            RowLayout {
                id: signRow
                required property var modelData
                Layout.fillWidth: true
                spacing: 10
                Body { text: signRow.modelData.dayText; Layout.fillWidth: false; Layout.preferredWidth: 64; font.weight: Font.DemiBold; size: Theme.small }
                Body { text: signRow.modelData.text; size: Theme.small }
            }
        }
    }
    SignList { heading: "Body, last 7 days"; rows: viewer.card.body || [] }
    SignList { heading: "Feelings, last 7 days"; rows: viewer.card.feel || [] }
    SignList { heading: "Temperature & tests"; rows: viewer.card.signals || [] }

    Body {
        visible: !!viewer.card.shared
        text: (viewer.card.staleText ? viewer.card.staleText + " " : "") + (viewer.card.footer || "")
        muted: true
        size: Theme.tiny
        horizontalAlignment: Text.AlignHCenter
    }
}

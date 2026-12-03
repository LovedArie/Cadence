import QtQuick
import QtQuick.Layouts
import Cadence.Backend

ScrollPage {
    id: page
    signal termRequested(string term)

    title: "Insights"
    subtitle: "How Cadence worked things out"

    Card {
        visible: !InsightsVM.hasData
        Heading { text: "Nothing to show yet" }
        Body { text: "Log a period on Today. Your numbers, patterns and history appear here." }
    }

    Card {
        visible: InsightsVM.hasData
        Heading { text: "The numbers behind your prediction" }
        Body { text: InsightsVM.learningText; size: Theme.small }
        Repeater {
            model: InsightsVM.facts
            ColumnLayout {
                id: fact
                required property var modelData
                Layout.fillWidth: true
                spacing: 0
                RowLayout {
                    Layout.fillWidth: true
                    Body { text: fact.modelData.label }
                    Text {
                        text: fact.modelData.value
                        color: Theme.ink
                        font.family: Theme.display
                        font.pixelSize: Math.round(20 * Theme.scale)
                        font.weight: Font.DemiBold
                    }
                }
                Body { text: fact.modelData.detail; muted: true; size: Theme.tiny }
            }
        }
    }

    Card {
        visible: InsightsVM.usedCycles.length > 0
        Heading { text: "Cycles it learned from"; size: 17 }
        Body { text: "Newest first. The bar is how much each one counts."; muted: true; size: Theme.small }
        Repeater {
            model: InsightsVM.usedCycles
            RowLayout {
                id: used
                required property var modelData
                Layout.fillWidth: true
                spacing: 10
                Body { text: used.modelData.startText; Layout.fillWidth: false; Layout.preferredWidth: 64; size: Theme.small }
                Body { text: used.modelData.length + " days"; Layout.fillWidth: false; Layout.preferredWidth: 64; size: Theme.small }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 8
                    radius: 4
                    color: Theme.sunk
                    Rectangle {
                        width: parent.width * used.modelData.weight / 100
                        height: parent.height
                        radius: 4
                        color: Theme.accent
                    }
                }
                Body { text: used.modelData.weight + "%"; Layout.fillWidth: false; Layout.preferredWidth: 40; size: Theme.tiny; muted: true; horizontalAlignment: Text.AlignRight }
            }
        }
    }

    Card {
        visible: InsightsVM.hasData
        Heading { text: "Track record"; size: 17 }
        Body { text: InsightsVM.trackSummary }
        Repeater {
            model: InsightsVM.trackRows
            RowLayout {
                id: track
                required property var modelData
                Layout.fillWidth: true
                spacing: 10
                Body { text: track.modelData.startText; Layout.fillWidth: false; Layout.preferredWidth: 64; size: Theme.small }
                Body { text: "range " + track.modelData.rangeText + " days · real " + track.modelData.length; size: Theme.small }
                Badge {
                    text: track.modelData.hit ? "✓ inside" : "outside"
                    tone: track.modelData.hit ? Theme.accent : Theme.ink2
                    fill: track.modelData.hit ? Theme.accentSoft : Theme.sunk
                }
            }
        }
    }

    Card {
        visible: InsightsVM.hasData
        Heading { text: "Your patterns"; size: 17 }
        Body {
            visible: InsightsVM.patterns.length === 0
            text: "No repeating signs yet. A pattern needs the same sign at the same point in at least 3 cycles."
            muted: true
            size: Theme.small
        }
        Repeater {
            model: InsightsVM.patterns
            Body {
                required property var modelData
                text: modelData.label + ": " + modelData.cycles + " of your last " + modelData.of + " cycles, " + modelData.words
            }
        }
    }

    Card {
        visible: InsightsVM.chanceShown
        Heading { text: "Fertile days, day by day"; size: 17 }
        RowLayout {
            spacing: 8
            Chip { text: "This cycle"; selected: !InsightsVM.nextCycle; onClicked: InsightsVM.nextCycle = false }
            Chip { text: "Next cycle"; selected: InsightsVM.nextCycle; onClicked: InsightsVM.nextCycle = true }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Body {
                text: "Estimate. Not birth control. No day has zero chance."
                size: Theme.small
                font.weight: Font.Medium
            }
            Badge { text: "Interpolated" }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Body { text: "Day"; muted: true; size: Theme.tiny }
            Text {
                text: "<u>Fertile-day chance</u>"
                textFormat: Text.StyledText
                color: Theme.ink2
                font.pixelSize: Theme.tiny
                Layout.preferredWidth: 110
                horizontalAlignment: Text.AlignRight
                TapHandler { onTapped: page.termRequested("Fertile-day chance") }
            }
            Text {
                text: "<u>Pregnancy chance</u>"
                textFormat: Text.StyledText
                color: Theme.ink2
                font.pixelSize: Theme.tiny
                Layout.preferredWidth: 110
                horizontalAlignment: Text.AlignRight
                TapHandler { onTapped: page.termRequested("Pregnancy chance") }
            }
        }
        Repeater {
            model: InsightsVM.chanceDays
            Rectangle {
                id: chanceRow
                required property var modelData
                Layout.fillWidth: true
                implicitHeight: 34
                radius: 8
                color: modelData.today ? Theme.accentSoft : "transparent"
                Rectangle { // the pregnancy chance as a bar behind the row
                    anchors.bottom: parent.bottom
                    width: parent.width * chanceRow.modelData.bar
                    height: 3
                    radius: 1.5
                    color: Theme.accent
                }
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 6
                    anchors.rightMargin: 6
                    spacing: 8
                    Body {
                        text: chanceRow.modelData.cycleDay + " · " + chanceRow.modelData.dateText + (chanceRow.modelData.today ? " · today" : "")
                        size: Theme.small
                        wrapMode: Text.NoWrap
                        elide: Text.ElideRight
                    }
                    Text {
                        text: chanceRow.modelData.fertileDay
                        color: Theme.ink
                        font.pixelSize: Theme.small
                        Layout.preferredWidth: 110
                        horizontalAlignment: Text.AlignRight
                    }
                    Text {
                        text: chanceRow.modelData.pregnancy
                        color: Theme.ink
                        font.pixelSize: Theme.small
                        font.weight: Font.Medium
                        Layout.preferredWidth: 110
                        horizontalAlignment: Text.AlignRight
                    }
                }
            }
        }
    }

    Card {
        visible: InsightsVM.hasData
        Heading { text: "Your cycles"; size: 17 }
        Body { text: "Leave a cycle out if it was unusual for a reason you know (illness, travel, emergency contraception)."; muted: true; size: Theme.small }
        Repeater {
            model: InsightsVM.cycles
            ColumnLayout {
                id: cycleRow
                required property var modelData
                Layout.fillWidth: true
                spacing: 4
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.line }
                RowLayout {
                    Layout.fillWidth: true
                    Body { text: "From " + cycleRow.modelData.startText; font.weight: Font.Medium }
                    Body { text: cycleRow.modelData.lengthText; Layout.fillWidth: false }
                }
                Body {
                    text: cycleRow.modelData.periodText + (cycleRow.modelData.markerText.length ? " · " + cycleRow.modelData.markerText : "")
                    muted: true
                    size: Theme.small
                }
                ColumnLayout {
                    visible: cycleRow.modelData.suspect || cycleRow.modelData.missed
                    Layout.fillWidth: true
                    spacing: 6
                    Body {
                        text: cycleRow.modelData.missed
                              ? "You said a period went unlogged here, so it is left out of predictions."
                              : "Much longer than your others — it may hold a period you didn’t log. Left out of predictions until you say."
                        size: Theme.small
                    }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 8
                        AppButton {
                            visible: !cycleRow.modelData.missed
                            text: "I missed logging one"
                            onClicked: InsightsVM.answerGap(cycleRow.modelData.startKey, "miss")
                        }
                        AppButton {
                            text: "It really was that long"
                            onClicked: InsightsVM.answerGap(cycleRow.modelData.startKey, "real")
                        }
                    }
                }
                ToggleRow {
                    visible: !cycleRow.modelData.open && !cycleRow.modelData.suspect && !cycleRow.modelData.missed
                    text: "Leave out of predictions"
                    checked: cycleRow.modelData.excluded
                    onToggled: (on) => InsightsVM.setExcluded(cycleRow.modelData.startKey, on)
                }
            }
        }
    }
}

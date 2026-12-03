import QtQuick
import QtQuick.Layouts
import Cadence.Backend

ScrollPage {
    id: page
    signal dayRequested(string key)
    signal termRequested(string term)
    signal insightsRequested()

    title: "Cadence"
    subtitle: TodayVM.dateText

    Card {
        visible: TodayVM.storageNotice.length > 0
        Heading { text: "Your data file needs a look"; size: 17 }
        Body { text: TodayVM.storageNotice }
    }

    Card {
        visible: TodayVM.empty
        Heading { text: "Log your first period" }
        Body { text: "Tap a bleeding choice below. Cadence starts learning from there." }
    }

    // --- this cycle ---
    ColumnLayout {
        visible: !TodayVM.empty
        Layout.fillWidth: true
        spacing: 8

        Badge {
            Layout.alignment: Qt.AlignHCenter
            text: TodayVM.phaseLabel
            tone: Theme.phaseColor(TodayVM.phaseKey)
            fill: Theme.phaseSoft(TodayVM.phaseKey)
        }
        CycleRing {
            Layout.alignment: Qt.AlignHCenter
            days: TodayVM.ringDays
            ovulationIndex: TodayVM.ovulationIndex
            ovulationConfirmed: TodayVM.ovulationConfirmed
            cycleDay: TodayVM.cycleDay
            spoken: "This cycle: day " + TodayVM.cycleDay + ". " + TodayVM.nextTitle
        }
        Heading {
            visible: TodayVM.predictionsOn
            text: TodayVM.nextTitle
            horizontalAlignment: Text.AlignHCenter
        }
        Body {
            visible: TodayVM.predictionsOn && TodayVM.nextDetail.length > 0
            text: TodayVM.nextDetail
            muted: true
            size: Theme.small
            horizontalAlignment: Text.AlignHCenter
        }
        Body {
            visible: !TodayVM.predictionsOn
            text: "Predictions are off. You can turn them on in Settings."
            muted: true
            size: Theme.small
            horizontalAlignment: Text.AlignHCenter
        }
        AppButton {
            Layout.alignment: Qt.AlignHCenter
            visible: TodayVM.predictionsOn
            kind: "ghost"
            text: "How I worked this out"
            onClicked: page.insightsRequested()
        }
        Flow {
            Layout.fillWidth: true
            spacing: 12
            LegendItem { kind: "period"; text: "Period" }
            LegendItem {
                kind: "range"
                visible: TodayVM.predictionsOn
                text: TodayVM.birthControl ? "Next bleed may start" : "Next period may start"
            }
            LegendItem { kind: "fertile"; visible: TodayVM.chanceShown; text: "Possible fertile days" }
            LegendItem {
                kind: TodayVM.ovulationConfirmed ? "ovulation" : "ovulationEstimate"
                visible: TodayVM.chanceShown
                text: TodayVM.ovulationConfirmed ? "Ovulation, from your signs" : "Ovulation estimate"
            }
        }
    }

    // --- the 2-tap log (Q7): open app, tap a chip ---
    Card {
        Heading { text: "Bleeding today?"; size: 17 }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: ["No", "Spotting", "Light", "Medium", "Heavy"]
                Chip {
                    required property int index
                    required property string modelData
                    text: modelData
                    tone: Theme.madder
                    selected: TodayVM.todayFlow === index
                    onClicked: TodayVM.setTodayFlow(index)
                }
            }
        }
        ToggleRow {
            visible: TodayVM.todayFlow === 4
            text: "Soaked through a pad or tampon in under 2 hours?"
            checked: TodayVM.todaySoak
            onToggled: (on) => TodayVM.setTodaySoak(on)
        }
        AppButton {
            Layout.fillWidth: true
            text: TodayVM.todayHasMore ? "Edit the rest of today" : "Add signs, feelings, temperature…"
            onClicked: page.dayRequested(TodayVM.todayKey)
        }
    }

    Card {
        visible: TodayVM.hasPending
        Heading { text: "New period, or bleeding between periods?"; size: 17 }
        Body { text: TodayVM.pendingText }
        RowLayout {
            spacing: 8
            AppButton { kind: "primary"; text: "New period"; onClicked: TodayVM.answerPending(true) }
            AppButton { text: "Between periods"; onClicked: TodayVM.answerPending(false) }
        }
    }

    Card {
        visible: TodayVM.hasGapQuestion
        Heading { text: "Did you miss logging a period?"; size: 17 }
        Body { text: TodayVM.gapText }
        RowLayout {
            spacing: 8
            AppButton { kind: "primary"; text: "I missed logging one"; onClicked: TodayVM.answerGap("miss") }
            AppButton { text: "It really was that long"; onClicked: TodayVM.answerGap("real") }
        }
    }

    Card {
        visible: TodayVM.late && TodayVM.predictionsOn
        Heading { text: "Later than your usual range"; size: 17 }
        Body { text: TodayVM.lateText }
    }

    Card {
        visible: TodayVM.headsUps.length > 0
        Heading { text: "Heads-up from your past cycles"; size: 17 }
        Body { text: "Around this point in past cycles, you logged:"; muted: true; size: Theme.small }
        Repeater {
            model: TodayVM.headsUps
            Body {
                required property string modelData
                text: "• " + modelData
            }
        }
    }

    Card {
        visible: TodayVM.bodyShown
        Heading { text: "Today in your body" }
        Body { text: TodayVM.atlasNote }
        Body { text: "Body"; muted: true; size: Theme.tiny }
        Body { text: TodayVM.bodyText; size: Theme.small }
        Body { text: "Mucus you may notice"; muted: true; size: Theme.tiny }
        Body { text: TodayVM.mucusText; size: Theme.small }
        Rectangle {
            visible: TodayVM.becauseText.length > 0
            Layout.fillWidth: true
            implicitHeight: because.implicitHeight + 20
            radius: 10
            color: Theme.accentSoft
            Body {
                id: because
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 10
                text: TodayVM.becauseText
                size: Theme.small
            }
        }
        Body { text: TodayVM.atlasDayText; muted: true; size: Theme.tiny }
    }

    Card {
        visible: TodayVM.chanceShown
        Heading { text: "Your chance today"; size: 17 }
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                Text {
                    text: "<u>Pregnancy chance</u> from unprotected sex today"
                    textFormat: Text.StyledText
                    color: Theme.ink2
                    font.pixelSize: Theme.small
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                    Accessible.role: Accessible.Link
                    Accessible.name: "Pregnancy chance from unprotected sex today. What does it mean?"
                    TapHandler { onTapped: page.termRequested("Pregnancy chance") }
                }
                Text {
                    text: TodayVM.pregnancyText
                    color: Theme.ink
                    font.family: Theme.display
                    font.pixelSize: Math.round(40 * Theme.scale)
                    font.weight: Font.DemiBold
                }
            }
            Badge { text: TodayVM.chanceLevel }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 10
            radius: 5
            color: Theme.sunk
            Rectangle {
                width: parent.width * TodayVM.chanceBar
                height: parent.height
                radius: 5
                color: Theme.accent
            }
        }
        Body { text: "The bar ends at 33% — the highest a single day reaches."; muted: true; size: Theme.tiny }
        Text {
            Layout.fillWidth: true
            text: "<u>Fertile-day chance</u> today: <b>" + TodayVM.fertileDayText + "</b>. " + TodayVM.chanceNote
            textFormat: Text.StyledText
            color: Theme.ink
            font.pixelSize: Theme.small
            wrapMode: Text.WordWrap
            lineHeight: 1.3
            TapHandler { onTapped: page.termRequested("Fertile-day chance") }
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Body {
                text: "Estimate. Not birth control. Worked out from your cycles and day-by-day study numbers (Wilcox 1995). Real ovulation can come much earlier or later."
                size: Theme.small
                font.weight: Font.Medium
            }
            Badge { text: "Interpolated"; Layout.alignment: Qt.AlignTop }
        }
    }

    Card {
        visible: TodayVM.birthControl
        Heading { text: "On hormonal birth control"; size: 17 }
        Body { text: "Most hormonal methods switch off your own cycle’s hormone pattern, so Cadence hides phases, ovulation and fertile days. Bleeds are logged as withdrawal bleeds." }
    }

    Repeater {
        model: TodayVM.flags
        Card {
            id: flagCard
            required property var modelData
            Heading { text: "Worth asking a clinician"; size: 17 }
            Body { text: flagCard.modelData.title + ". " + flagCard.modelData.saw }
            Body {
                text: flagCard.modelData.why + " Source: " + flagCard.modelData.source + ". This isn’t a diagnosis."
                muted: true
                size: Theme.small
            }
            AppButton { text: "Hide for 30 days"; onClicked: TodayVM.hideFlag(flagCard.modelData.id) }
        }
    }
}

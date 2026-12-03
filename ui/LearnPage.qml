import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Cadence.Backend

// Learn: For you · Topics (the atlas's sections) · Glossary · Sources.
// Reads only the atlas bundle; every number carries its provenance badge.
Item {
    id: page
    property int view: 0
    property string sectionId: ""
    property string sectionTitle: ""

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 16
        spacing: 12

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: Math.min(page.width - 32, 520)
            Layout.maximumWidth: Math.min(page.width - 32, 520)
            spacing: 10
            Heading { text: "Learn"; size: 28 }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: ["For you", "Topics", "Glossary", "Sources"]
                    Chip {
                        required property int index
                        required property string modelData
                        text: modelData
                        selected: page.view === index
                        onClicked: { page.view = index; page.sectionId = "" }
                    }
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: page.view

            // --- For you ---
            ScrollPage {
                title: ""
                Card {
                    visible: !LearnVM.forYouShown
                    Heading { text: "Nothing mapped to today yet" }
                    Body { text: "Once a period is logged, this tab explains what is typical around your cycle day. In birth-control mode it stays empty: most hormonal methods switch off the pattern the atlas describes." }
                }
                Card {
                    visible: LearnVM.forYouShown
                    Badge { text: LearnVM.phaseLabel }
                    Heading { text: "Around your cycle day" }
                    Body { text: LearnVM.dayNote }
                    Body { text: "Body"; muted: true; size: Theme.tiny }
                    Body { text: LearnVM.phaseBody; size: Theme.small }
                    Body { text: "Mind"; muted: true; size: Theme.tiny }
                    Body { text: LearnVM.phaseMind; size: Theme.small }
                }
                Card {
                    visible: LearnVM.forYouShown
                    RowLayout {
                        Layout.fillWidth: true
                        Heading { text: "Inside the body, around this day"; size: 17 }
                        Badge { text: "Schematic" }
                    }
                    Repeater {
                        model: [{ kind: "ovary", caption: LearnVM.ovaryCaption },
                                { kind: "lining", caption: LearnVM.liningCaption },
                                { kind: "mucus", caption: LearnVM.mucusCaption }]
                        ColumnLayout {
                            id: drawing
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 4
                            DayFigure {
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: Math.min(parent.width, 280)
                                Layout.preferredHeight: Layout.preferredWidth * 180 / 220
                                kind: drawing.modelData.kind
                                day: LearnVM.atlasDay
                                liningMm: LearnVM.liningMm
                                spoken: drawing.modelData.caption
                            }
                            Body { text: drawing.modelData.caption; size: Theme.small; horizontalAlignment: Text.AlignHCenter }
                        }
                    }
                    Body { text: "Drawings show the atlas’s typical shape for this day of its 28-day model. They are not pictures or measurements of you."; muted: true; size: Theme.tiny }
                }
                Card {
                    visible: LearnVM.forYouShown
                    RowLayout {
                        Layout.fillWidth: true
                        Heading { text: "Hormones across the cycle"; size: 17 }
                        Badge { text: "Schematic" }
                    }
                    HormoneChart {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 200
                        series: LearnVM.hormoneSeries
                        day: LearnVM.atlasDay
                        spoken: LearnVM.hormoneCaption
                    }
                    Body { text: LearnVM.hormoneCaption; size: Theme.small }
                }
                Card {
                    visible: LearnVM.forYouShown
                    Heading { text: "The atlas’s numbers for this day"; size: 17 }
                    Repeater {
                        model: LearnVM.dayFacts
                        ColumnLayout {
                            id: fact
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                Body { text: fact.modelData.label; muted: true; size: Theme.small }
                                Badge { text: fact.modelData.badge; visible: fact.modelData.badge !== "Published" }
                            }
                            Body { text: fact.modelData.value }
                        }
                    }
                    Body {
                        text: "Schematic values show a typical shape, not a measurement of you. " + LearnVM.modelNote
                        muted: true
                        size: Theme.tiny
                    }
                }
            }

            // --- Topics ---
            Item {
                ScrollPage {
                    anchors.fill: parent
                    visible: page.sectionId === ""
                    title: ""
                    Repeater {
                        model: LearnVM.sections
                        AppButton {
                            required property var modelData
                            Layout.fillWidth: true
                            text: modelData.title
                            onClicked: { page.sectionTitle = modelData.title; page.sectionId = modelData.id }
                        }
                    }
                    Body {
                        text: "From the Female Cycle Atlas. Where the atlas says nobody has measured something, Cadence keeps that visible as an evidence gap."
                        muted: true
                        size: Theme.tiny
                    }
                }
                ColumnLayout {
                    anchors.fill: parent
                    visible: page.sectionId !== ""
                    spacing: 8
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: Math.min(page.width - 32, 520)
                        Layout.maximumWidth: Math.min(page.width - 32, 520)
                        AppButton { text: "‹ Topics"; kind: "ghost"; onClicked: page.sectionId = "" }
                        Heading { text: page.sectionTitle; size: 22 }
                    }
                    ListView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.vertical: ScrollBar {}
                        model: page.sectionId === "" ? [] : LearnVM.sectionRows(page.sectionId)
                        delegate: Item {
                            id: rowItem
                            required property var modelData
                            width: ListView.view.width
                            implicitHeight: rowContent.implicitHeight + (modelData.kind === "title" ? 14 : 6)
                            ColumnLayout {
                                id: rowContent
                                x: (parent.width - width) / 2 + Math.min(rowItem.modelData.depth, 3) * 12
                                y: rowItem.modelData.kind === "title" ? 10 : 2
                                width: Math.min(rowItem.width - 32, 520) - Math.min(rowItem.modelData.depth, 3) * 12
                                spacing: 2
                                RowLayout {
                                    Layout.fillWidth: true
                                    visible: rowItem.modelData.label.length > 0
                                    spacing: 8
                                    Body {
                                        text: rowItem.modelData.label
                                        muted: rowItem.modelData.kind !== "title"
                                        size: rowItem.modelData.kind === "title" ? (rowItem.modelData.depth === 0 ? 18 : Theme.body) : Theme.tiny
                                        font.weight: rowItem.modelData.kind === "title" ? Font.DemiBold : Font.Normal
                                        font.family: rowItem.modelData.kind === "title" && rowItem.modelData.depth === 0 ? Theme.display : Qt.application.font.family
                                    }
                                    Badge {
                                        visible: rowItem.modelData.gap && rowItem.modelData.kind !== "text"
                                        text: "Evidence gap"
                                        tone: Theme.ochre
                                        fill: Theme.ochreSoft
                                    }
                                }
                                Body {
                                    visible: rowItem.modelData.text.length > 0
                                    text: rowItem.modelData.text
                                    size: Theme.small
                                }
                            }
                        }
                    }
                }
            }

            // --- Glossary ---
            ColumnLayout {
                spacing: 8
                TextField {
                    id: search
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Math.min(page.width - 32, 520)
                    implicitHeight: Theme.touch
                    placeholderText: "Search " + LearnVM.glossary.length + " terms"
                    placeholderTextColor: Theme.ink2
                    color: Theme.ink
                    font.pixelSize: Theme.body
                    Accessible.name: "Search the glossary"
                    background: Rectangle {
                        radius: 10
                        color: Theme.surface
                        border.color: search.activeFocus ? Theme.accent : Theme.line
                        border.width: search.activeFocus ? 2 : 1
                    }
                    onTextChanged: LearnVM.query = text
                }
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar {}
                    model: LearnVM.glossary
                    delegate: Item {
                        id: termItem
                        required property var modelData
                        width: ListView.view.width
                        implicitHeight: termColumn.implicitHeight + 16
                        ColumnLayout {
                            id: termColumn
                            x: (parent.width - width) / 2
                            y: 8
                            width: Math.min(termItem.width - 32, 520)
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Body { text: termItem.modelData.term; font.weight: Font.DemiBold }
                                Badge { visible: termItem.modelData.cadence; text: "Cadence"; tone: Theme.accent; fill: Theme.accentSoft }
                            }
                            Body { text: termItem.modelData.definition; size: Theme.small }
                        }
                    }
                }
            }

            // --- Sources ---
            ScrollPage {
                title: ""
                Text {
                    Layout.fillWidth: true
                    text: LearnVM.sources
                    textFormat: Text.MarkdownText
                    wrapMode: Text.WordWrap
                    color: Theme.ink
                    linkColor: Theme.accent
                    font.pixelSize: Theme.small
                    lineHeight: 1.25
                }
            }
        }
    }
}

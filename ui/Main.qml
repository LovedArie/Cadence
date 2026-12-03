import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Cadence.Backend

ApplicationWindow {
    id: root
    width: 420
    height: 860
    minimumWidth: 320
    minimumHeight: 520
    visible: true
    title: "Cadence"
    color: Theme.paper

    property int currentTab: 0
    readonly property bool setup: TodayVM.needsSetup
    readonly property string todayKey: TodayVM.todayKey

    function openDay(key) {
        LogVM.open(key)
        logSheet.open()
    }
    function showTerm(term) {
        termPopup.term = term
        termPopup.open()
    }

    SetupPage {
        anchors.fill: parent
        visible: root.setup
    }

    StackLayout {
        anchors.fill: parent
        visible: !root.setup
        currentIndex: root.currentTab

        TodayPage {
            objectName: "todayPage"
            onDayRequested: (key) => root.openDay(key)
            onTermRequested: (term) => root.showTerm(term)
            onInsightsRequested: root.currentTab = 2
        }
        CalendarPage { onDayRequested: (key) => root.openDay(key) }
        InsightsPage { onTermRequested: (term) => root.showTerm(term) }
        LearnPage { objectName: "learnPage" }
        SettingsPage {}
    }

    footer: Rectangle {
        visible: !root.setup
        implicitHeight: visible ? 58 : 0
        color: Theme.surface
        Rectangle { width: parent.width; height: 1; color: Theme.line }
        RowLayout {
            anchors.fill: parent
            spacing: 0
            Repeater {
                model: ["Today", "Calendar", "Insights", "Learn", "Settings"]
                Item {
                    id: tab
                    required property int index
                    required property string modelData
                    readonly property bool current: root.currentTab === index
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    activeFocusOnTab: true
                    Accessible.role: Accessible.PageTab
                    Accessible.name: modelData
                    Accessible.selected: current
                    Accessible.onPressAction: root.currentTab = index
                    Keys.onReturnPressed: root.currentTab = index
                    Keys.onSpacePressed: root.currentTab = index

                    Rectangle { // the current tab: a bar as well as a colour
                        anchors.top: parent.top
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 28; height: 3; radius: 1.5
                        color: Theme.accent
                        visible: tab.current
                    }
                    Text {
                        anchors.centerIn: parent
                        text: tab.modelData
                        color: tab.current ? Theme.accent : Theme.ink2
                        font.pixelSize: Theme.small
                        font.weight: tab.current ? Font.DemiBold : Font.Normal
                    }
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 4
                        radius: 8
                        color: "transparent"
                        border.color: Theme.ink
                        border.width: tab.activeFocus ? 2 : 0
                    }
                    TapHandler { onTapped: root.currentTab = tab.index }
                }
            }
        }
    }

    LogSheet { id: logSheet }

    Popup {
        id: termPopup
        property string term
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 380)
        modal: true
        padding: 20
        background: Rectangle { color: Theme.surface; radius: 16; border.color: Theme.line }
        contentItem: ColumnLayout {
            spacing: 10
            Heading { text: termPopup.term }
            Body { text: LearnVM.define(termPopup.term) }
            AppButton { Layout.alignment: Qt.AlignRight; text: "Close"; onClicked: termPopup.close() }
        }
    }
}

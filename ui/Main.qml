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
    property bool sharing: false
    readonly property bool setup: TodayVM.needsSetup
    readonly property string todayKey: TodayVM.todayKey

    // Android's back button: leave the current tab before leaving the app.
    onClosing: (close) => {
        if (Qt.platform.os !== "android" || root.setup || LockVM.locked)
            return
        if (root.sharing) {
            close.accepted = false
            sharePage.back()
        } else if (root.currentTab !== 0) {
            close.accepted = false
            root.currentTab = 0
        }
    }

    function openDay(key) {
        LogVM.open(key)
        logSheet.open()
    }
    function showTerm(term) {
        termPopup.term = term
        termPopup.open()
    }

    // While locked nothing of the app exists on screen, for eyes, touch or
    // a screen reader.
    Connections {
        target: LockVM
        function onChanged() {
            if (LockVM.locked) {
                logSheet.close()
                termPopup.close()
            }
        }
    }
    LockScreen {
        anchors.fill: parent
        z: 10
        visible: LockVM.locked
    }

    SetupPage {
        anchors.fill: parent
        visible: root.setup && !LockVM.locked
    }

    StackLayout {
        anchors.fill: parent
        visible: !root.setup && !LockVM.locked && !root.sharing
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
        SettingsPage { onShareRequested: root.sharing = true }
    }

    SharePage {
        id: sharePage
        objectName: "sharePage"
        anchors.fill: parent
        // No tab bar here, so keep clear of the system's buttons ourselves.
        anchors.bottomMargin: SafeArea.margins.bottom
        visible: root.sharing && !root.setup && !LockVM.locked
        onClosed: root.sharing = false
    }

    footer: Rectangle {
        visible: !root.setup && !LockVM.locked && !root.sharing
        // The bar's colour runs under the system's navigation buttons; its
        // tabs stay above them.
        readonly property real inset: SafeArea.margins.bottom
        implicitHeight: visible ? 58 + inset : 0
        color: Theme.surface
        Rectangle { width: parent.width; height: 1; color: Theme.line }
        RowLayout {
            anchors.fill: parent
            anchors.bottomMargin: parent.inset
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
                        width: parent.width - 6
                        horizontalAlignment: Text.AlignHCenter
                        fontSizeMode: Text.HorizontalFit // large text must still fit five tabs
                        minimumPixelSize: 10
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

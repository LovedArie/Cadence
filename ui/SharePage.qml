import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Cadence.Backend

// Share: who she shares with, and whose cycle this phone may view.
// The Viewer screen (and her preview of it) replaces the list while open.
Item {
    id: share
    signal closed()

    // One of these is set while the Viewer screen is open.
    property string viewingId: ""
    property var previewScope: null
    property string previewName: ""
    property bool backToForm: false
    readonly property bool viewerOpen: viewingId.length > 0 || previewScope !== null
    readonly property var viewerCard: {
        ShareVM.revision // rebuild when her log or a snapshot changes
        if (viewingId.length > 0)
            return ShareVM.view(viewingId)
        if (previewScope !== null)
            return ShareVM.preview(previewScope, previewName)
        return ({})
    }

    /// Android's back key and the Back button. False when there is
    /// nothing left to leave.
    function back() {
        if (viewerOpen) {
            viewingId = ""
            previewScope = null
            if (backToForm) {
                backToForm = false
                form.open()
            }
        } else {
            closed()
        }
    }
    function showPreview(scope, name, fromForm) {
        previewName = name
        previewScope = scope
        backToForm = fromForm
    }

    onVisibleChanged: {
        ShareVM.watching = visible
        if (!visible) {
            viewingId = ""
            previewScope = null
            form.close()
        }
    }

    // ------------------------------------------------------------ the list
    ScrollPage {
        anchors.fill: parent
        visible: !share.viewerOpen
        title: "Share"
        subtitle: "You decide who sees what"

        AppButton { kind: "ghost"; text: "‹ Back"; onClicked: share.back() }

        Body {
            visible: ShareVM.message.length > 0
            text: ShareVM.message
            size: Theme.small
            Accessible.role: Accessible.AlertMessage
        }

        Card {
            visible: !ShareVM.available
            Heading { text: "Sharing needs a Cadence server"; size: 17 }
            Body { text: "Your log stays on this phone. Only what you choose is sent — locked for each person, so the server can’t read it. Type the address of the Cadence server you and the other person both use."; size: Theme.small }
            Field { id: serverField; placeholderText: "https://…"; Accessible.name: "Server address"; inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase }
            Field { id: firstAccessField; placeholderText: "Access code, if you were given one"; Accessible.name: "Server access code"; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText | Qt.ImhSensitiveData }
            Body { text: "Only the person who starts sharing needs the access code. To see what someone shares with you, the address is enough."; muted: true; size: Theme.tiny }
            AppButton {
                Layout.fillWidth: true; kind: "primary"; text: "Save"
                onClicked: {
                    if (firstAccessField.text.trim().length > 0)
                        ShareVM.accessCode = firstAccessField.text
                    ShareVM.server = serverField.text
                }
            }
        }

        // The server refused something new: it wants its access code.
        Card {
            visible: ShareVM.available && ShareVM.needsCode
            Heading { text: "This server needs an access code"; size: 17 }
            Body { text: "Your invite has not been sent yet. Ask the person who runs the server for its access code. It is not the six-word invite code."; size: Theme.small }
            Field { id: accessField; placeholderText: "Access code"; Accessible.name: "Server access code"; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText | Qt.ImhSensitiveData }
            AppButton {
                Layout.fillWidth: true; kind: "primary"; text: "Save access code"
                enabled: accessField.text.trim().length > 0
                onClicked: { ShareVM.accessCode = accessField.text; accessField.text = "" }
            }
        }

        // UC-14: a current choice, not a forgotten setting.
        Repeater {
            model: ShareVM.shares.filter(s => s.checkIn)
            Card {
                id: checkIn
                required property var modelData
                border.color: Theme.ochre
                Heading { text: "Still happy sharing with " + checkIn.modelData.name + "?"; size: 17 }
                Body { text: checkIn.modelData.name + " sees " + checkIn.modelData.sees + ". It has been " + checkIn.modelData.days + " days since you last checked."; size: Theme.small }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    AppButton { kind: "primary"; text: "Keep sharing"; onClicked: ShareVM.keep(checkIn.modelData.id) }
                    AppButton { text: "Change"; onClicked: edit.openFor(checkIn.modelData) }
                    AppButton { kind: "warn"; text: "Stop"; onClicked: stopConfirm.ask(checkIn.modelData) }
                }
            }
        }

        Repeater {
            model: ShareVM.shares
            Card {
                id: row
                required property var modelData
                RowLayout {
                    Layout.fillWidth: true
                    Heading { text: row.modelData.name; size: 19 }
                    Badge {
                        text: row.modelData.statusText
                        tone: row.modelData.status === "active" ? Theme.accent : Theme.ink2
                    }
                }
                Body { text: row.modelData.relation; muted: true; size: Theme.small; visible: text.length > 0 }
                Body { text: "Sees: " + row.modelData.sees + "."; size: Theme.small }
                Text {
                    visible: row.modelData.code.length > 0
                    Layout.fillWidth: true
                    text: row.modelData.code
                    wrapMode: Text.WordWrap
                    color: Theme.ink
                    font.family: "monospace"
                    font.pixelSize: Math.round(19 * Theme.scale)
                    font.weight: Font.DemiBold
                    Accessible.name: "Invite code: " + text
                }
                Body { text: row.modelData.detail; muted: true; size: Theme.small }
                Body {
                    visible: row.modelData.fingerprint.length > 0 && row.modelData.status !== "expired"
                    text: "Check words: " + row.modelData.fingerprint + ". " + row.modelData.name + "’s phone shows the same six words if the right person accepted."
                    muted: true
                    size: Theme.tiny
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    AppButton { visible: row.modelData.code.length > 0; text: "Copy code"; onClicked: ShareVM.copy(row.modelData.code) }
                    AppButton { text: "Preview"; onClicked: share.showPreview(ShareVM.scopeOf(row.modelData.id), row.modelData.name, false) }
                    AppButton { visible: row.modelData.status !== "expired"; text: "Change"; onClicked: edit.openFor(row.modelData) }
                    AppButton { visible: row.modelData.status === "active"; text: "Pause"; onClicked: ShareVM.pause(row.modelData.id) }
                    AppButton { visible: row.modelData.status === "paused"; text: "Resume"; onClicked: ShareVM.resume(row.modelData.id) }
                    AppButton { visible: row.modelData.status === "expired"; text: "New invite"; onClicked: ShareVM.newInvite(row.modelData.id) }
                    AppButton { kind: "warn"; text: row.modelData.status === "expired" ? "Remove" : "Stop"; onClicked: stopConfirm.ask(row.modelData) }
                }
            }
        }

        Card {
            visible: ShareVM.shares.length === 0
            Heading { text: "Not sharing with anyone"; size: 17 }
            Body { text: "Share your period dates with a partner, your phase with a friend, or nothing at all."; muted: true; size: Theme.small }
        }
        AppButton {
            Layout.fillWidth: true
            kind: "primary"
            enabled: ShareVM.available
            text: "+ Share with someone"
            onClicked: form.openNew()
        }

        Card {
            Heading { text: "Shared with you"; size: 17 }
            Body {
                visible: ShareVM.viewing.length === 0
                text: "When someone sends you an invite code, enter it here to see what they chose to share."
                muted: true
                size: Theme.small
            }
            Repeater {
                model: ShareVM.viewing
                ColumnLayout {
                    id: seen
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 6
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        AppButton { Layout.fillWidth: true; text: seen.modelData.title; onClicked: share.viewingId = seen.modelData.id }
                        AppButton { kind: "ghost"; text: "Remove"; Accessible.name: "Remove " + seen.modelData.title; onClicked: ShareVM.forget(seen.modelData.id) }
                    }
                    Body { text: "Check words: " + seen.modelData.fingerprint; muted: true; size: Theme.tiny }
                }
            }
            Field { id: codeField; placeholderText: "six words"; Accessible.name: "Invite code"; inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText }
            AppButton {
                Layout.fillWidth: true
                enabled: ShareVM.available && codeField.text.trim().length > 0
                text: "Use invite code"
                onClicked: { ShareVM.accept(codeField.text); codeField.text = "" }
            }
        }

        Card {
            Heading { text: "How sharing protects you"; size: 17 }
            Repeater {
                model: [
                    "Each person gets their own copy, locked so only their phone can open it.",
                    "The server stores only those locked copies, and only the latest one.",
                    "Copies update once a day, so no one can watch when you log.",
                    "Notes, sex and private days are never shared.",
                    "Stop or pause any time. They’ll see “Not shared right now” — the same words whatever the reason.",
                    "Every 30 days Cadence asks if you still want to share."
                ]
                Body { required property string modelData; text: "• " + modelData; size: Theme.small }
            }
            Body { visible: ShareVM.available; text: "Server: " + ShareVM.server + (ShareVM.accessCode.length > 0 ? " · access code saved" : ""); muted: true; size: Theme.tiny }
            AppButton { visible: ShareVM.available; kind: "ghost"; text: "Turn sharing off on this phone"; onClicked: offConfirm.open() }
        }

        AppButton {
            Layout.fillWidth: true
            visible: ShareVM.shares.length > 0
            kind: "warn"
            text: "Stop all sharing"
            onClicked: stopAllConfirm.open()
        }

        Card {
            visible: ShareVM.activity.length > 0
            Heading { text: "Your sharing activity"; size: 17 }
            Body { text: "Only you see this list."; muted: true; size: Theme.tiny }
            Repeater {
                model: ShareVM.activity
                RowLayout {
                    id: entry
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 10
                    Body { text: entry.modelData.dateText; muted: true; size: Theme.small; Layout.fillWidth: false; Layout.preferredWidth: 56 }
                    Body { text: entry.modelData.text; size: Theme.small }
                }
            }
        }
    }

    // ---------------------------------------------------- the Viewer screen
    ScrollPage {
        anchors.fill: parent
        visible: share.viewerOpen

        AppButton { kind: "ghost"; text: "‹ Back"; onClicked: share.back() }
        Card {
            visible: share.previewScope !== null
            color: Theme.accentSoft
            border.color: Theme.accent
            Body { text: "Preview — exactly what " + (share.previewName.length ? share.previewName : "they") + " would see today."; size: Theme.small }
        }
        ViewerView { card: share.viewerCard }
    }

    // --------------------------------------------------------------- pieces
    component Field: TextField {
        id: field
        Layout.fillWidth: true
        implicitHeight: Theme.touch
        placeholderTextColor: Theme.ink2
        color: Theme.ink
        font.pixelSize: Theme.body
        background: Rectangle {
            radius: 10
            color: Theme.surface
            border.color: field.activeFocus ? Theme.accent : Theme.line
            border.width: field.activeFocus ? 2 : 1
        }
    }

    component ScopeSwitches: ColumnLayout {
        id: switches
        property var scope: ({})
        signal edited(var scope)
        Layout.fillWidth: true
        spacing: 8
        Repeater {
            model: ShareVM.scopeRows(switches.scope)
            ToggleRow {
                required property var modelData
                text: modelData.label
                help: modelData.help
                checked: modelData.on
                onToggled: (on) => {
                    const next = Object.assign({}, switches.scope)
                    next[modelData.key] = on
                    switches.edited(next)
                }
            }
        }
        Body { text: "🔒 Never shared: notes, sex and private days."; muted: true; size: Theme.small }
    }

    component Sheet: Popup {
        id: sheet
        default property alias content: sheetColumn.data
        property string heading
        parent: Overlay.overlay
        x: Math.round((parent.width - width) / 2)
        y: Math.round((parent.height - height) / 2)
        width: Math.min(parent.width - 24, 480)
        height: Math.min(parent.height - 120, sheetFlick.contentHeight + 40) // clear of the system bars
        modal: true
        padding: 20
        background: Rectangle { color: Theme.surface; radius: 16; border.color: Theme.line }
        contentItem: Flickable {
            id: sheetFlick
            clip: true
            contentWidth: width
            contentHeight: sheetColumn.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            ColumnLayout {
                id: sheetColumn
                width: sheetFlick.width
                spacing: 12
                Heading { text: sheet.heading }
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

    // UC-11: one form, top to bottom.
    Sheet {
        id: form
        heading: "Share with someone"
        property var scope: ({})
        property int days: 0
        property string relation: "Partner"
        readonly property bool ready: nameField.text.trim().length > 0 && !ShareVM.scopeEmpty(scope)
        function openNew() {
            nameField.text = ""
            relation = "Partner"
            days = 0
            scope = ShareVM.preset("pred")
            open()
        }

        Body { text: "Who is it for?"; size: Theme.small; muted: true }
        Field { id: nameField; placeholderText: "Their name"; Accessible.name: "Their name"; maximumLength: 40 }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: ["Partner", "Friend", "Family", "Other"]
                Chip { required property string modelData; text: modelData; selected: form.relation === modelData; onClicked: form.relation = modelData }
            }
        }

        Body { text: "What can " + (nameField.text.trim().length ? nameField.text.trim() : "they") + " see?"; size: Theme.small; muted: true }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: [{ id: "dates", label: "Period dates" }, { id: "pred", label: "Period + predictions" }, { id: "support", label: "Phase and how to support" }]
                Chip {
                    required property var modelData
                    text: modelData.label
                    selected: ShareVM.presetOf(form.scope) === modelData.id
                    onClicked: form.scope = ShareVM.preset(modelData.id)
                }
            }
        }
        ScopeSwitches { scope: form.scope; onEdited: (scope) => form.scope = scope }

        Body { text: "For how long?"; size: Theme.small; muted: true }
        Flow {
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: [{ d: 0, label: "Until I stop" }, { d: 7, label: "1 week" }, { d: 30, label: "1 month" }, { d: 90, label: "3 months" }]
                Chip { required property var modelData; text: modelData.label; selected: form.days === modelData.d; onClicked: form.days = modelData.d }
            }
        }

        Body {
            text: ShareVM.scopeEmpty(form.scope)
                  ? "Pick at least one thing to share."
                  : (nameField.text.trim().length ? nameField.text.trim() : "They") + " will see: " + ShareVM.sees(form.scope) + ". "
                    + (form.days ? "For " + form.days + " days. " : "Until you stop. ") + "Updated once a day. You can change or stop it any time."
            size: Theme.small
        }
        AppButton {
            Layout.fillWidth: true
            enabled: !ShareVM.scopeEmpty(form.scope)
            text: "Preview as " + (nameField.text.trim().length ? nameField.text.trim() : "them")
            onClicked: { form.close(); share.showPreview(form.scope, nameField.text.trim(), true) }
        }
        AppButton {
            Layout.fillWidth: true
            kind: "primary"
            enabled: form.ready
            text: "Create invite"
            onClicked: { ShareVM.create(nameField.text, form.relation, form.scope, form.days); form.close() }
        }
        AppButton { Layout.fillWidth: true; kind: "ghost"; text: "Cancel"; onClicked: form.close() }
    }

    // UC-13: change what one person sees.
    Sheet {
        id: edit
        property string shareId: ""
        property string name: ""
        property var scope: ({})
        heading: "What " + name + " sees"
        function openFor(row) {
            shareId = row.id
            name = row.name
            scope = ShareVM.scopeOf(row.id)
            open()
        }
        ScopeSwitches { scope: edit.scope; onEdited: (scope) => edit.scope = scope }
        Body {
            text: ShareVM.scopeEmpty(edit.scope) ? "Pick at least one thing to share, or stop sharing instead."
                                                 : "The change reaches " + edit.name + " as soon as you save."
            size: Theme.small
            muted: true
        }
        AppButton {
            Layout.fillWidth: true
            kind: "primary"
            enabled: !ShareVM.scopeEmpty(edit.scope)
            text: "Save"
            onClicked: { ShareVM.setScope(edit.shareId, edit.scope); edit.close() }
        }
        AppButton { Layout.fillWidth: true; kind: "ghost"; text: "Cancel"; onClicked: edit.close() }
    }

    Confirm {
        id: stopConfirm
        property string shareId: ""
        function ask(row) {
            shareId = row.id
            heading = "Stop sharing with " + row.name + "?"
            body = row.name + " will see “Not shared right now”. They won’t get a notification. Anything they already saw may still be in their memory or screenshots."
            open()
        }
        action: "Stop sharing"
        onConfirmed: ShareVM.stop(shareId)
    }
    Confirm {
        id: stopAllConfirm
        heading: "Stop all sharing?"
        body: "Everyone you share with will see “Not shared right now”, and every copy on the server is deleted. No one gets a notification."
        action: "Stop all"
        onConfirmed: ShareVM.stopAll()
    }
    Confirm {
        id: offConfirm
        heading: "Turn sharing off on this phone?"
        body: "The server address is removed, so nothing more is sent or fetched. Stop your shares first if you want their copies deleted."
        action: "Turn off"
        onConfirmed: { ShareVM.server = ""; ShareVM.accessCode = "" }
    }
}

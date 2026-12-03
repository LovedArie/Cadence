import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// One scrolling phone column with a title. Children go into the column.
Flickable {
    id: page
    default property alias content: column.data
    property string title
    property string subtitle

    contentWidth: width
    contentHeight: column.implicitHeight + 40
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar {}

    ColumnLayout {
        id: column
        x: (page.width - width) / 2
        y: page.title.length > 0 ? 16 : 4
        width: Math.min(page.width - 32, 520)
        spacing: 14

        ColumnLayout {
            Layout.fillWidth: true
            visible: page.title.length > 0
            spacing: 0
            Heading { text: page.title; size: 28 }
            Body { text: page.subtitle; muted: true; size: Theme.small; visible: page.subtitle.length > 0 }
        }
    }
}

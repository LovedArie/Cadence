import QtQuick

// A small label: a provenance badge (Published / Interpolated /
// Schematic), an evidence-gap tag, or a phase chip.
Rectangle {
    id: badge
    property string text
    property color tone: Theme.ink2
    property color fill: Theme.sunk

    implicitWidth: label.implicitWidth + 16
    implicitHeight: label.implicitHeight + 6
    radius: height / 2
    color: fill
    border.color: tone
    border.width: 1
    Accessible.role: Accessible.StaticText
    Accessible.name: text

    Text {
        id: label
        anchors.centerIn: parent
        text: badge.text
        color: badge.tone
        font.pixelSize: Math.round(12 * Theme.scale)
        font.weight: Font.Medium
    }
}

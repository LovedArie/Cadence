import QtQuick
import QtQuick.Layouts

Text {
    property int size: 20
    Layout.fillWidth: true
    wrapMode: Text.WordWrap
    color: Theme.ink
    font.family: Theme.display
    font.pixelSize: Math.round(size * Theme.scale)
    font.weight: Font.DemiBold
    textFormat: Text.PlainText
    Accessible.role: Accessible.Heading
    Accessible.name: text
}

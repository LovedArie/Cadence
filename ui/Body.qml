import QtQuick
import QtQuick.Layouts

// Wrapping body text. `muted` and `size` cover the small print.
Text {
    property bool muted: false
    property int size: Theme.body
    Layout.fillWidth: true
    wrapMode: Text.WordWrap
    color: muted ? Theme.ink2 : Theme.ink
    font.pixelSize: size
    lineHeight: 1.3
    textFormat: Text.PlainText
}

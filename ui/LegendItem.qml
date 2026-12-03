import QtQuick
import QtQuick.Layouts

// One legend entry: the same shape the picture uses, then its name.
RowLayout {
    id: item
    property string kind
    property string text
    spacing: 6

    Item {
        implicitWidth: 18
        implicitHeight: 18
        Rectangle { // period: solid disc
            anchors.centerIn: parent
            visible: item.kind === "period"
            width: 16; height: 16; radius: 8
            color: Theme.madder
        }
        Rectangle { // spotting: small disc
            anchors.centerIn: parent
            visible: item.kind === "spot"
            width: 7; height: 7; radius: 3.5
            color: Theme.madder
        }
        Rectangle { // most likely: soft disc with outline
            anchors.centerIn: parent
            visible: item.kind === "likely"
            width: 16; height: 16; radius: 8
            color: Theme.madderSoft
            border.color: Theme.madder
        }
        Rectangle { // may start: outline only
            anchors.centerIn: parent
            visible: item.kind === "range"
            width: 16; height: 16; radius: 8
            color: "transparent"
            border.color: Theme.madder
        }
        Rectangle { // fertile: bar
            anchors.centerIn: parent
            visible: item.kind === "fertile"
            width: 16; height: 4; radius: 2
            color: Theme.accent
        }
        Rectangle { // ovulation, confirmed: filled diamond
            anchors.centerIn: parent
            visible: item.kind === "ovulation" || item.kind === "ovulationEstimate"
            width: 9; height: 9
            rotation: 45
            color: item.kind === "ovulation" ? Theme.ochre : "transparent"
            border.color: Theme.ochre
            border.width: 1.5
        }
        Rectangle { // something logged: dot
            anchors.centerIn: parent
            visible: item.kind === "logged" || item.kind === "private"
            width: 7; height: 7; radius: 3.5
            color: item.kind === "logged" ? Theme.ink2 : "transparent"
            border.color: Theme.ink2
            border.width: 1.5
        }
    }
    Text {
        text: item.text
        color: Theme.ink2
        font.pixelSize: Theme.tiny
    }
}

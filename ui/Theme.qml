pragma Singleton

import QtQuick
import Cadence.Backend

// The atlas palette (prototype index.html): madder for bleeding, teal for
// fertile estimates, ochre for ovulation, indigo for luteal. Colour is
// never the only cue (arc42 §8.14): every layer also has its own shape.
QtObject {
    readonly property bool dark: Application.styleHints.colorScheme === Qt.Dark

    readonly property color paper: dark ? "#0F1719" : "#F3F5F4"
    readonly property color surface: dark ? "#172125" : "#FFFFFF"
    readonly property color sunk: dark ? "#111A1D" : "#EAEEED"
    readonly property color ink: dark ? "#E7EEEC" : "#16222A"
    readonly property color ink2: dark ? "#9AAFB1" : "#4F6169"
    readonly property color line: dark ? "#2A393E" : "#D5DEDB"
    readonly property color accent: dark ? "#55BFB1" : "#176B63"
    readonly property color accentSoft: dark ? "#14312E" : "#E0EDEB"
    readonly property color madder: dark ? "#E2907A" : "#A8452F"
    readonly property color madderSoft: dark ? "#3A2019" : "#F7E8E3"
    readonly property color ochre: dark ? "#D4A849" : "#9C6F15"
    readonly property color ochreSoft: dark ? "#332A14" : "#F3EBD8"
    readonly property color indigo: dark ? "#93A1DA" : "#45548A"
    readonly property color indigoSoft: dark ? "#1D2440" : "#E6E9F3"
    readonly property color on: dark ? "#0F1719" : "#FFFFFF"

    readonly property string display: "Georgia"
    // Her text size (Settings): 1.0 to 2.0 (arc42 §8.14).
    readonly property real scale: SettingsVM.textScale
    readonly property int body: Math.round(16 * scale)
    readonly property int small: Math.round(14 * scale)
    readonly property int tiny: Math.round(13 * scale)
    // Touch targets are at least 44 px (arc42 §8.14).
    readonly property int touch: 44

    function phaseColor(key) {
        if (key === "menstrual") return madder
        if (key === "ovulatory") return ochre
        if (key === "luteal") return indigo
        return accent
    }
    function phaseSoft(key) {
        if (key === "menstrual") return madderSoft
        if (key === "ovulatory") return ochreSoft
        if (key === "luteal") return indigoSoft
        return accentSoft
    }
}

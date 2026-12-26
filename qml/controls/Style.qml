pragma Singleton
import QtQuick

// Measures and colours of the approved design. There, one bunny pixel is 4 px at 100%.
QtObject {
    property int cell: 4
    property bool dark: false
    property bool showFocus: false      // only while the keyboard is used

    function px(n: real): int { return Math.max(1, Math.round(n * cell / 4)) }

    readonly property color fur: dark ? "#c6c2cb" : "#ffffff"
    readonly property color tint: dark ? "#d9b3c0" : "#fadde6"
    readonly property color ink: dark ? "#3a3450" : "#40395c"
    readonly property color ring: dark ? "#a81e52" : "#d6336c"
    readonly property color ringOnPink: "#a81e52"
    readonly property color red: dark ? "#b02a48" : "#c92a4b"
    readonly property color mute: mix(ink, fur, dark ? .86 : .74)
    readonly property color pink: "#ff9dbb"
    readonly property color pinkHover: "#ffb3ca"
    readonly property color pinkInk: "#40395c"

    readonly property int text: px(20)
    readonly property string family: vt.name
    readonly property string digits: silkscreen.name

    readonly property FontLoader vt: FontLoader { source: Qt.resolvedUrl("../../assets/fonts/VT323-Regular.ttf") }
    readonly property FontLoader silkscreen: FontLoader { source: Qt.resolvedUrl("../../assets/fonts/Silkscreen-Regular.ttf") }

    function mix(a: color, b: color, k: real): color {
        return Qt.rgba(a.r * k + b.r * (1 - k), a.g * k + b.g * (1 - k), a.b * k + b.b * (1 - k), 1)
    }
}

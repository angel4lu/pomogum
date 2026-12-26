import QtQuick
import QtQuick.Templates as T

// Every button: plain, pink (`go`), red (`danger`), or a square with an icon.
T.Button {
    id: button
    property bool go: false
    property bool danger: false
    property bool bare: false          // no border or background
    property string pixelIcon: ""
    property bool underlined: danger && hovered
    property int dot: Math.max(1, Math.round(Style.cell * .75))
    property color background0: go ? Style.pink : danger ? Style.red : Style.fur
    property color backgroundHover: go ? Style.pinkHover : danger ? Style.red : Style.tint
    property color ink: !enabled ? Style.mute : danger ? "#ffffff" : go ? Style.pinkInk : Style.ink

    implicitHeight: Style.px(pixelIcon ? 32 : 36)
    implicitWidth: pixelIcon ? implicitHeight : label.implicitWidth + Style.px(26)
    font.family: Style.family
    font.pixelSize: Style.text
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    Accessible.name: text
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    HoverHandler { cursorShape: button.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }

    background: Rectangle {
        color: button.bare ? "transparent" : !button.enabled ? Style.fur : button.hovered ? button.backgroundHover : button.background0
        border.width: button.bare ? 0 : Style.cell
        border.color: Style.ink
        y: button.down ? Style.px(2) : 0
        FocusRing {
            shown: button.activeFocus && Style.showFocus
            ring: button.danger ? "#ffffff" : button.go ? Style.ringOnPink : Style.ring
            anchors.margins: button.danger ? Style.px(5) : 0
        }
    }
    contentItem: Item {
        PixelText {
            id: label
            visible: !button.pixelIcon
            anchors.centerIn: parent
            anchors.verticalCenterOffset: button.down ? Style.px(2) : 0
            text: button.text
            color: button.ink
            font.underline: button.underlined
        }
        PixelIcon {
            visible: button.pixelIcon
            anchors.centerIn: parent
            anchors.verticalCenterOffset: button.down ? Style.px(2) : 0
            name: button.pixelIcon
            dot: button.dot
            color: button.ink
        }
    }
}

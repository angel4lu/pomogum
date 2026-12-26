import QtQuick
import QtQuick.Templates as T

T.CheckBox {
    id: check
    implicitWidth: Style.cell * 6
    implicitHeight: Style.cell * 6
    focusPolicy: Qt.StrongFocus
    Accessible.name: text
    // the same as a click: on its own, a screen reader would only change how the box looks
    Accessible.onToggleAction: click()
    Accessible.onPressAction: click()
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    indicator: Rectangle {
        anchors.fill: parent
        color: check.hovered ? Style.tint : Style.fur
        border.width: Style.cell
        border.color: Style.ink
        Rectangle {
            anchors.fill: parent
            anchors.margins: Style.cell + Style.px(2)
            visible: check.checked
            color: Style.pink
            // in dark, pink and grey are equally light: the tick shows it without colour
            PixelIcon {
                anchors.horizontalCenter: parent.horizontalCenter
                y: Math.round((parent.height - dot * 4) / 2)
                name: "check"
                dot: Math.max(1, Math.floor(Style.cell / 2))
                color: Style.pinkInk
            }
        }
        FocusRing { shown: check.activeFocus && Style.showFocus }
    }
}

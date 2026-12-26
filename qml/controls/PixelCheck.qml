import QtQuick
import QtQuick.Templates as T

T.CheckBox {
    id: check
    implicitWidth: Style.cell * 6
    implicitHeight: Style.cell * 6
    focusPolicy: Qt.StrongFocus
    Accessible.name: text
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
        }
        FocusRing { shown: check.activeFocus && Style.showFocus }
    }
}

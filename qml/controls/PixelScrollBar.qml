import QtQuick
import QtQuick.Templates as T

T.ScrollBar {
    id: bar
    orientation: Qt.Vertical
    implicitWidth: Style.px(8)
    minimumSize: .1
    focusPolicy: Qt.NoFocus
    Accessible.name: "Scroll the tasks"
    background: Rectangle { color: Style.tint }
    contentItem: Rectangle { color: Style.ink; implicitWidth: Style.px(8) }
}

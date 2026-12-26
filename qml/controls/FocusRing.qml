import QtQuick

// The visible keyboard focus. Put it inside the control it belongs to.
Rectangle {
    property bool shown: false
    property bool inward: true
    property color ring: Style.ring

    anchors.fill: parent
    anchors.margins: inward ? 0 : -Style.px(5)
    visible: shown
    color: "transparent"
    border.width: Style.px(3)
    border.color: ring
    z: 1
}

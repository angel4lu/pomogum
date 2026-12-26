import QtQuick
import QtQuick.Templates as T

T.TextField {
    id: field
    implicitWidth: Style.px(100)
    implicitHeight: Style.px(36)
    leftPadding: Style.px(12)
    rightPadding: Style.px(12)
    color: Style.ink
    placeholderTextColor: Style.mute
    selectionColor: Style.pink
    selectedTextColor: Style.pinkInk
    font.family: Style.family
    font.pixelSize: Style.text
    renderType: Text.NativeRendering
    verticalAlignment: TextInput.AlignVCenter
    selectByMouse: true
    maximumLength: 300
    Accessible.name: placeholderText
    HoverHandler { cursorShape: Qt.IBeamCursor }

    background: Rectangle {
        color: Style.fur
        border.width: Style.cell
        border.color: Style.ink
        FocusRing { shown: field.activeFocus }
    }
    PixelText {
        anchors.fill: parent
        anchors.leftMargin: field.leftPadding
        verticalAlignment: Text.AlignVCenter
        visible: !field.text
        text: field.placeholderText
        color: Style.mute
        Accessible.ignored: true
    }
}

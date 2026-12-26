import QtQuick
import Bunny.Controls

// One line to type in, with a button. Enter saves, Escape goes back.
Row {
    id: line
    property alias text: field.text
    property alias label: field.placeholderText
    property string okText: "OK"
    signal accepted(string text)
    signal dismissed()

    function begin() {
        field.forceActiveFocus()
        field.selectAll()
    }

    width: parent ? parent.width : 0
    spacing: Style.px(6)

    PixelField {
        id: field
        objectName: "editField"
        width: line.width - ok.width - line.spacing
        onAccepted: line.accepted(text)
        Keys.onEscapePressed: line.dismissed()
    }
    PixelButton {
        id: ok
        text: line.okText
        onClicked: line.accepted(field.text)
        Keys.onEscapePressed: line.dismissed()
    }
}

import QtQuick
import Bunny.Controls

// "Log this session?" What is typed is kept by the timer, so it is still there after a restart.
Column {
    id: question
    required property var timer
    signal logIt()
    signal skipIt()

    function begin() { note.forceActiveFocus() }

    Accessible.role: Accessible.Dialog
    Accessible.name: "Log this session?"

    PixelText { text: "Name"; height: Style.px(27) }
    PixelField {
        objectName: "logName"
        width: parent.width
        placeholderText: question.timer.typeName
        Accessible.name: "Session name"
        Component.onCompleted: text = question.timer.typedName
        onTextEdited: question.timer.typedName = text
        onAccepted: question.logIt()
    }
    Item { width: 1; height: Style.px(8) }
    PixelText { text: "Note"; height: Style.px(27) }
    PixelField {
        id: note
        objectName: "logNote"
        width: parent.width
        placeholderText: "Optional"
        Accessible.name: "Note"
        Component.onCompleted: text = question.timer.typedNote
        onTextEdited: question.timer.typedNote = text
        onAccepted: question.logIt()
    }
    Item { width: 1; height: Style.px(8) }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: Style.px(6)
        PixelButton { go: true; text: "Log it"; onClicked: question.logIt() }
        PixelButton { text: "Skip it"; onClicked: question.skipIt() }
    }
    Item { width: 1; height: Style.px(14) }
}

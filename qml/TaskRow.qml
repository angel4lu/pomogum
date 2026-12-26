import QtQuick
import Bunny.Controls

// One task: to tick and read, or being edited.
Item {
    id: row
    required property int index
    required property string text
    required property string doneAt
    required property var list          // the TaskList it is in
    required property int phase
    readonly property bool editing: list.isEditing("task", phase, index)
    required property int siblings      // tasks in this phase
    required property bool lastPhase
    readonly property bool lastOfAll: lastPhase && index === siblings - 1

    width: parent ? parent.width : 0
    height: editing ? editor.height : view.height

    function focusWords() { words.forceActiveFocus() }
    function beginEditing() { edit.begin() }
    function focusMove(by: int) {
        const first = by < 0 ? up : down, other = by < 0 ? down : up;
        (first.enabled ? first : other).forceActiveFocus()
    }
    function keepTyped() { if (edit.text.trim()) list.day.setTask(phase, index, edit.text) }
    function close(save: bool) {
        if (save)
            keepTyped()
        list.finish("task", phase, index)
    }

    Item {
        id: view
        visible: !row.editing
        width: parent.width
        height: words.implicitHeight

        PixelCheck {
            id: check
            anchors.verticalCenter: parent.verticalCenter
            text: "Done: " + row.text
            checked: row.doneAt !== ""
            onToggled: {
                row.list.day.setDone(row.phase, row.index, checked)
                checked = Qt.binding(() => row.doneAt !== "")
            }
        }
        TextButton {
            id: words
            anchors.left: check.right
            anchors.leftMargin: Style.px(10)
            anchors.right: time.visible ? time.left : parent.right
            anchors.rightMargin: time.visible ? Style.px(10) : 0
            text: row.text
            struck: row.doneAt !== ""
            Accessible.description: "Edit task"
            onClicked: row.list.startEdit({kind: "task", p: row.phase, t: row.index})
        }
        PixelText {
            id: time
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            visible: row.doneAt !== ""
            text: row.doneAt
            color: Style.mute
        }
    }

    Column {
        id: editor
        visible: row.editing
        width: parent.width
        topPadding: Style.px(6)
        bottomPadding: Style.px(6)
        spacing: Style.px(6)

        EditLine {
            id: edit
            text: row.text
            label: "Task"
            onAccepted: row.close(true)
            onDismissed: { text = Qt.binding(() => row.text); row.close(false) }
        }
        Row {
            spacing: Style.px(6)
            Keys.onEscapePressed: row.close(false)
            PixelButton {
                id: up
                pixelIcon: "up"
                text: "Move up"
                enabled: row.phase > 0 || row.index > 0
                onClicked: row.list.moveTask(row, -1)
            }
            PixelButton {
                id: down
                pixelIcon: "down"
                text: "Move down"
                enabled: !row.lastOfAll
                onClicked: row.list.moveTask(row, 1)
            }
            PixelButton {
                text: "Delete"
                onClicked: {
                    const list = row.list
                    list.edit = null
                    list.day.removeTask(row.phase, row.index)
                    list.focusDay()
                }
            }
        }
    }
}

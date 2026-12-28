import QtQuick
import Bunny.Controls

// Today's tasks. What is being edited is kept here, so only one thing is at a time.
Column {
    id: page
    required property var day
    property var edit: null            // {kind: "day" | "task", t}
    property Component notice: null
    signal dismissed()                 // Escape in the new line: nothing is typed any more

    Accessible.role: Accessible.Pane
    Accessible.name: "Today’s tasks"

    function focusDay() { Qt.callLater(() => dayName.forceActiveFocus()) }

    // words typed in another line are kept, not lost
    function keepEdit() {
        if (edit?.kind === "task")
            rows.itemAt(edit.t)?.keepTyped()
        else if (edit?.kind === "day")
            day.name = dayEdit.text
    }
    // before something else takes the place of the list
    function keepTyped() {
        keepEdit()
        if (day.addTask(newTask.text))
            newTask.text = ""
    }
    function startEdit(what: var) {
        keepEdit()
        edit = what
        Qt.callLater(() => what.kind === "day" ? dayEdit.begin() : rows.itemAt(what.t).beginEditing())
    }
    // Escape while the keyboard is outside the line being edited
    function stopEdit(): bool {
        if (!edit)
            return false
        keepEdit()
        edit = null
        return true
    }
    function closeTask(t: int) {
        edit = null
        Qt.callLater(() => rows.itemAt(t)?.focusWords())
    }
    function moveTask(t: int, by: int) {
        rows.itemAt(t).keepTyped()
        if (!day.moveTask(t, by))
            return
        edit = {kind: "task", t: t + by}
        Qt.callLater(() => rows.itemAt(t + by).focusMove(by))
    }
    function removeTask(t: int) {
        edit = null
        day.removeTask(t)
        focusDay()
    }

    Loader {
        width: parent.width
        active: !!page.notice
        visible: active
        sourceComponent: page.notice
    }

    Item {
        width: parent.width
        height: Math.max(Style.px(32), dayName.implicitHeight)
        visible: page.edit?.kind !== "day"
        PixelText {
            id: date
            anchors.verticalCenter: parent.verticalCenter
            text: page.day.dateText
        }
        TextButton {
            id: dayName
            objectName: "dayName"
            anchors.left: date.right
            anchors.leftMargin: Style.px(20)
            anchors.right: parent.right
            align: Text.AlignRight
            text: page.day.name
            Accessible.description: "Name this day"
            onClicked: page.startEdit({kind: "day"})
        }
    }
    EditLine {
        id: dayEdit
        visible: page.edit?.kind === "day"
        topPadding: Style.px(6)
        bottomPadding: Style.px(6)
        text: page.day.name
        label: "Name for today"
        onAccepted: { page.keepEdit(); page.edit = null; page.focusDay() }
        onDismissed: { text = Qt.binding(() => page.day.name); page.edit = null; page.focusDay() }
        onVisibleChanged: if (visible) text = page.day.name
    }

    Section {
        Repeater {
            id: rows
            model: page.day
            TaskRow { list: page }
        }
        Item {
            width: parent.width
            height: newTask.implicitHeight
            NewLine {
                id: newTask
                width: count.visible ? count.x - Style.px(10) : parent.width
                label: "New task"
                onAccepted: text => {
                    if (page.day.addTask(text))
                        newTask.text = ""
                }
                onDismissed: { page.stopEdit(); page.dismissed() }
            }
            // of all tasks; pink when everything is done
            Rectangle {
                id: count
                objectName: "count"
                readonly property bool all: page.day.doneCount === page.day.taskCount
                readonly property alias text: number.text
                visible: page.day.taskCount > 0
                anchors.right: parent.right
                anchors.rightMargin: all ? 0 : -Style.px(4)    // without the pink, the text itself is at the edge
                anchors.verticalCenter: parent.verticalCenter
                width: number.implicitWidth + Style.px(8)
                height: number.implicitHeight
                color: all ? Style.pink : "transparent"
                PixelText {
                    id: number
                    anchors.centerIn: parent
                    text: page.day.doneCount + "/" + page.day.taskCount
                    color: count.all ? Style.pinkInk : Style.ink
                    Accessible.name: page.day.doneCount + " of " + page.day.taskCount + " done"
                }
            }
        }
    }
    Item { width: 1; height: Style.px(20) }
}

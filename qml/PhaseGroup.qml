import QtQuick
import Bunny.Controls

// One phase with its tasks.
Section {
    id: group
    required property int index
    required property string name
    required property bool fixed        // "No phase"
    required property bool open
    required property int done
    required property int total
    required property var tasks
    required property var list
    readonly property bool editing: list.isEditing("phase", index)
    readonly property bool deleting: list.isEditing("delete", index)
    readonly property bool adding: list.isEditing("add", index)
    // without any phases this is a simple list; next to phases, "No phase" only shows when it has tasks
    readonly property bool plain: fixed && list.phaseCount === 1

    visible: !fixed || plain || total > 0 || adding

    Accessible.name: plain ? "Tasks" : name

    function task(i: int): Item { return rows.itemAt(i) }
    function focusName() { title.forceActiveFocus() }
    function focusPlus() { (plain ? addTask : plus).forceActiveFocus() }
    function focusKeep() { keep.forceActiveFocus() }
    function beginEditing() { rename.begin() }
    function beginAdding() { add.begin() }
    function focusMove(by: int) {
        const first = by < 0 ? up : down, other = by < 0 ? down : up;
        (first.enabled ? first : other).forceActiveFocus()
    }
    function keepTyped() { list.day.renamePhase(index, rename.text) }
    function close(save: bool) {
        if (save)
            keepTyped()
        list.finish("phase", index)
    }

    Item {
        id: head
        visible: !group.editing && !group.deleting && !group.plain
        width: parent.width
        height: Math.max(title.implicitHeight, plus.height)

        PixelButton {
            id: fold
            bare: true
            pixelIcon: group.open ? "down" : "right"
            text: (group.open ? "Fold " : "Unfold ") + group.name
            anchors.verticalCenter: parent.verticalCenter
            onClicked: group.list.day.setOpen(group.index, !group.open)
        }
        TextButton {
            id: title
            anchors.left: fold.right
            anchors.leftMargin: Style.px(2)
            anchors.right: count.left
            anchors.rightMargin: Style.px(6)
            anchors.verticalCenter: parent.verticalCenter
            heading: true
            text: group.name
            enabled: !group.fixed
            Accessible.description: group.fixed ? "" : "Edit phase"
            onClicked: group.list.startEdit({kind: "phase", p: group.index})
        }
        Rectangle {
            id: count
            anchors.right: plus.left
            anchors.rightMargin: Style.px(6)
            anchors.verticalCenter: parent.verticalCenter
            width: number.implicitWidth + Style.px(8)
            height: number.implicitHeight
            readonly property bool all: group.total > 0 && group.done === group.total
            color: all ? Style.pink : "transparent"
            PixelText {
                id: number
                anchors.centerIn: parent
                text: group.done + "/" + group.total
                color: count.all ? Style.pinkInk : Style.ink
                Accessible.name: group.done + " of " + group.total + " done"
            }
        }
        PixelButton {
            id: plus
            anchors.right: parent.right
            pixelIcon: "plus"
            text: "Add a task to " + group.name
            onClicked: {
                group.list.day.setOpen(group.index, true)
                group.list.startEdit({kind: "add", p: group.index})
            }
        }
    }

    Column {
        visible: group.editing
        width: parent.width
        topPadding: Style.px(6)
        bottomPadding: Style.px(6)
        spacing: Style.px(6)
        EditLine {
            id: rename
            text: group.name
            label: "Phase"
            onAccepted: group.close(true)
            onDismissed: { text = Qt.binding(() => group.name); group.close(false) }
        }
        Row {
            spacing: Style.px(6)
            Keys.onEscapePressed: group.close(false)
            PixelButton {
                id: up
                pixelIcon: "up"
                text: "Move phase up"
                enabled: group.index > 0
                onClicked: group.list.movePhase(group, -1)
            }
            PixelButton {
                id: down
                pixelIcon: "down"
                text: "Move phase down"
                enabled: group.index < group.list.phaseCount - 2
                onClicked: group.list.movePhase(group, 1)
            }
            PixelButton {
                text: "Delete"
                onClicked: {
                    if (group.total)
                        return group.list.startEdit({kind: "delete", p: group.index})
                    group.list.removePhase(group.index)
                }
            }
        }
    }

    Column {
        visible: group.deleting
        width: parent.width
        topPadding: Style.px(6)
        bottomPadding: Style.px(6)
        spacing: Style.px(6)
        PixelText {
            width: parent.width
            wrapMode: Text.Wrap
            lineHeight: 1.15
            readonly property bool one: group.total === 1
            text: `Delete “${group.name}”? Its ` + (group.list.phaseCount === 2
                ? (one ? "task stays" : group.total + " tasks stay") + " in your list."
                : (one ? "task moves" : group.total + " tasks move") + " to No phase.")
        }
        Row {
            spacing: Style.px(6)
            Keys.onEscapePressed: keep.click()
            PixelButton { id: keep; go: true; text: "Keep it"; onClicked: group.list.startEdit({kind: "phase", p: group.index}) }
            PixelButton { text: "Delete"; onClicked: group.list.removePhase(group.index) }
        }
    }

    Repeater {
        id: rows
        model: group.tasks
        TaskRow {
            visible: group.open || group.plain
            list: group.list
            phase: group.index
            siblings: group.total
            lastPhase: group.fixed
        }
    }

    EditLine {
        id: add
        visible: group.adding
        topPadding: Style.px(6)
        bottomPadding: Style.px(6)
        label: "New task"
        okText: "Add"
        onAccepted: text => {
            if (!group.list.day.addTask(group.index, text))
                return group.list.finish("add", group.index)
            add.text = ""     // ready for the next one
            add.begin()
        }
        onDismissed: { text = ""; group.list.finish("add", group.index) }
    }

    Item { width: 1; height: Style.px(8); visible: addTask.visible && group.total > 0 }
    PixelButton {
        id: addTask
        visible: group.plain && !group.adding
        width: parent.width
        text: "Add a task"
        onClicked: group.list.startEdit({kind: "add", p: group.index})
    }
}

import QtQuick
import Bunny.Controls

// Today's tasks. What is being edited is kept here, so only one thing is at a time.
Column {
    id: page
    required property var day
    property var edit: null            // {kind: "day" | "newPhase" | "phase" | "delete" | "add" | "task", p, t}
    property Component notice: null
    readonly property int phaseCount: phases.count

    Accessible.role: Accessible.Pane
    Accessible.name: "Today’s tasks"

    function isEditing(kind: string, p: int, t = -1): bool {
        return !!edit && edit.kind === kind && (edit.p ?? -1) === p && (edit.t ?? -1) === t
    }
    function phaseAt(p: int): Item { return phases.itemAt(p) }
    function focusDay() { Qt.callLater(() => dayName.forceActiveFocus()) }

    // words typed in another line are kept, not lost
    function keepTyped() {
        if (!edit)
            return
        if (edit.kind === "task")
            phaseAt(edit.p)?.task(edit.t)?.keepTyped()
        else if (edit.kind === "phase")
            phaseAt(edit.p)?.keepTyped()
        else if (edit.kind === "day")
            day.name = dayEdit.text
    }
    function startEdit(what: var) {
        keepTyped()
        edit = what
        Qt.callLater(() => {
            const item = what.kind === "day" ? dayEdit : what.kind === "newPhase" ? newPhase
                       : what.kind === "task" ? phaseAt(what.p).task(what.t) : phaseAt(what.p)
            if (what.kind === "add")
                item.beginAdding()
            else if (what.kind === "delete")
                item.focusKeep()
            else if (what.kind === "day" || what.kind === "newPhase")
                item.begin()
            else
                item.beginEditing()
        })
    }
    // back to reading, with the focus on what was edited
    function finish(kind: string, p: int, t = -1) {
        edit = null
        Qt.callLater(() => {
            if (kind === "task")
                phaseAt(p)?.task(t)?.focusWords()
            else if (kind === "add")
                phaseAt(p)?.focusPlus()
            else
                phaseAt(p)?.focusName()
        })
    }
    function moveTask(row: Item, by: int) {
        row.keepTyped()
        const to = day.moveTask(row.phase, row.index, by)
        edit = {kind: "task", p: to.x, t: to.y}
        Qt.callLater(() => phaseAt(to.x).task(to.y).focusMove(by))
    }
    function movePhase(group: Item, by: int) {
        group.keepTyped()
        const to = group.index + by
        if (day.movePhase(group.index, by))
            edit = {kind: "phase", p: to}
        Qt.callLater(() => phaseAt(to).focusMove(by))
    }
    function removePhase(p: int) {
        edit = null
        day.removePhase(p)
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
        onAccepted: { page.keepTyped(); page.edit = null; page.focusDay() }
        onDismissed: { text = Qt.binding(() => page.day.name); page.edit = null; page.focusDay() }
        onVisibleChanged: if (visible) text = page.day.name
    }

    PixelText {
        visible: page.day.taskCount === 0
        width: parent.width
        topPadding: Style.px(4)
        wrapMode: Text.Wrap
        lineHeight: 1.1
        color: Style.mute
        text: "Nothing planned yet. Press + to add your first task."
    }

    Repeater {
        id: phases
        model: page.day
        PhaseGroup { list: page }
    }

    Section {
        PixelButton {
            id: addPhase
            objectName: "addPhase"
            visible: page.edit?.kind !== "newPhase"
            width: parent.width
            text: "Add a phase"
            onClicked: page.startEdit({kind: "newPhase"})
        }
        EditLine {
            id: newPhase
            visible: page.edit?.kind === "newPhase"
            label: "New phase"
            okText: "Add"
            function close() { text = ""; page.edit = null; Qt.callLater(() => addPhase.forceActiveFocus()) }
            onAccepted: text => { page.day.addPhase(text); close() }
            onDismissed: close()
        }
    }
    Item { width: 1; height: Style.px(20) }
}

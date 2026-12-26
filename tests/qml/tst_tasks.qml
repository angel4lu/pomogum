import QtQuick
import QtTest
import Bunny

// Story 1 with the keyboard only: every action, and where the focus goes afterwards.
Item {
    id: root
    width: 472
    height: 1200

    QtObject {
        id: fakeDesk
        property int cell: 4
        property int freeCells: 340
        property bool byKeyboard: true
        property bool reducedMotion: true
        property bool visible: true
        property int quits: 0
        property int choices: 0
        signal quitAsked()
        signal fileChosen(string file)
        function makeRoom(stretch) {}
        property int moves: 0
        function startMove() { moves++ }
        function chooseFile() { choices++ }
        function quitApp() { quits++ }
    }
    Component { id: app; Main { desk: fakeDesk; today: bench.today; settings: bench.settings; timer: bench.timer } }

    TestCase {
        id: test
        name: "Tasks"
        when: windowShown
        property var main
        readonly property var day: bench.today.day

        function init() {
            bench.renew()
            fakeDesk.quits = fakeDesk.choices = fakeDesk.moves = 0
            main = app.createObject(root)
            main.forceActiveFocus()
            wait(0)
        }
        function cleanup() { main.destroy(); wait(0) }

        function focused(): string {
            const item = root.Window.activeFocusItem
            return !item ? "" : item.placeholderText || item.text || ""
        }
        function go(label) {        // Tab until the control with this name has the focus
            for (let i = 0; i < 200; i++) {
                if (focused() === label)
                    return
                keyClick(Qt.Key_Tab)
            }
            fail("can't reach “" + label + "” with Tab; now on “" + focused() + "”")
        }
        function press(label) { go(label); keyClick(Qt.Key_Return); wait(1) }
        function type(words) { for (const c of words) keyClick(c) }
        function enter(words) { type(words); keyClick(Qt.Key_Return); wait(1) }
        function replace(words) { keyClick(Qt.Key_A, Qt.ControlModifier); enter(words) }
        function item(name) { return findChild(main, name) }
        function tasks(phase) {
            const list = day.data(day.index(phase, 0), 261), out = []
            for (let i = 0; i < list.rowCount(); i++)
                out.push(list.data(list.index(i, 0), 256))
            return out.join(", ")
        }
        function phases() {
            const out = []
            for (let i = 0; i < day.rowCount(); i++)
                out.push(day.data(day.index(i, 0), 256))
            return out.join(", ")
        }
        function fillDay() {        // Research: Read, Write | No phase: Coffee
            day.addPhase("Research")
            day.addTask(0, "Read")
            day.addTask(0, "Write")
            day.addTask(1, "Coffee")
            press("Show tasks")
        }

        function test_addingTasks() {
            press("Show tasks")
            compare(focused(), "Hide tasks")
            press("Add a task")
            compare(focused(), "New task")
            enter("Coffee")
            compare(focused(), "New task")
            enter("Water")
            compare(tasks(0), "Coffee, Water")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(focused(), "Add a task")
        }
        function shown(label): bool {       // is there a visible control with this name?
            const look = i => i.visible && (i.text === label || Array.from(i.children).some(look))
            return look(item("content").item)
        }
        function test_noPhaseOnlyWhenNeeded() {
            press("Show tasks")
            day.addTask(0, "Coffee")
            wait(1)
            verify(shown("Coffee") && shown("Add a task") && !shown("No phase"))    // a simple list
            press("Add a phase")
            enter("Build")
            verify(shown("Coffee") && shown("No phase") && !shown("Add a task"))
            press("Coffee")
            press("Move up")                    // into Build: nothing is left without a phase
            compare(tasks(0), "Coffee")
            compare(focused(), "Move down")      // it can't go further up
            verify(!shown("No phase"))
            press("Move down")                  // and out again
            verify(shown("No phase"))
            press("Move up")
            press("Build")
            press("Delete")
            verify(shown("Delete “Build”? Its task stays in your list."))
            press("Delete")
            verify(shown("Coffee") && shown("Add a task") && !shown("No phase"))
        }
        function test_foldedTasksDontDisappear() {
            fillDay()
            press("Fold No phase")
            verify(!shown("Coffee"))
            press("Research")
            press("Delete")
            press("Delete")
            verify(shown("Coffee"))
        }
        function test_ticking() {
            fillDay()
            go("Done: Read")
            keyClick(Qt.Key_Space)
            compare(day.data(day.index(0, 0), 259), 1)
            compare(focused(), "Done: Read")
            keyClick(Qt.Key_Space)
            compare(day.data(day.index(0, 0), 259), 0)
        }
        function test_editingATask() {
            fillDay()
            press("Read")
            compare(focused(), "Task")
            replace("Read slowly")
            compare(tasks(0), "Read slowly, Write")
            compare(focused(), "Read slowly")
            keyClick(Qt.Key_Return)
            wait(1)
            type("x")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(tasks(0), "Read slowly, Write")
            compare(focused(), "Read slowly")
            keyClick(Qt.Key_Return)      // the thrown away text is not back
            wait(1)
            keyClick(Qt.Key_Return)
            wait(1)
            compare(tasks(0), "Read slowly, Write")
        }
        function test_movingATask() {
            fillDay()
            press("Read")
            press("Move down")
            compare(tasks(0), "Write, Read")
            compare(focused(), "Move down")
            keyClick(Qt.Key_Return)
            wait(1)
            compare(tasks(0), "Write")
            compare(tasks(1), "Read, Coffee")
            keyClick(Qt.Key_Return)
            wait(1)
            compare(tasks(1), "Coffee, Read")
            compare(focused(), "Move up")      // it can't go further down
        }
        function test_deletingATask() {
            fillDay()
            press("Read")
            press("Delete")
            compare(tasks(0), "Write")
            compare(focused(), "My day")
        }
        function test_phases() {
            fillDay()
            press("Add a phase")
            compare(focused(), "New phase")
            enter("Build")
            compare(phases(), "Research, Build, No phase")
            compare(focused(), "Add a phase")
            press("Research")
            compare(focused(), "Phase")
            replace("Reading")
            compare(phases(), "Reading, Build, No phase")
            compare(focused(), "Reading")
            keyClick(Qt.Key_Return)
            wait(1)
            press("Move phase down")
            compare(phases(), "Build, Reading, No phase")
            compare(focused(), "Move phase up")
            press("Delete")
            compare(focused(), "Keep it")
            keyClick(Qt.Key_Return)
            wait(1)
            compare(phases(), "Build, Reading, No phase")
            compare(focused(), "Phase")
            press("Delete")
            compare(focused(), "Keep it")
            press("Delete")
            compare(phases(), "Build, No phase")
            compare(tasks(1), "Coffee, Read, Write")
            compare(focused(), "My day")
        }
        function test_folding() {
            fillDay()
            press("Fold Research")
            compare(focused(), "Unfold Research")
            press("Add a task to Research")     // unfolds it
            enter("More")
            compare(tasks(0), "Read, Write, More")
            compare(day.data(day.index(0, 0), 258), true)
        }
        function test_dayName() {
            press("Show tasks")
            press("My day")
            compare(focused(), "Name for today")
            replace("Thesis")
            compare(day.name, "Thesis")
            compare(focused(), "Thesis")
        }
        function test_typedWordsAreKept() {
            fillDay()
            press("Read")
            type("Read it all")
            fakeDesk.quitAsked()
            wait(1)
            compare(tasks(0), "Read it all, Write")
        }
        function test_quitQuestion() {
            press("Quit")
            compare(focused(), "Stay")
            compare(main.ask, "quit")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(main.ask, "")
            compare(focused(), "Quit")
            keyClick(Qt.Key_Return)
            wait(1)
            keyClick(Qt.Key_Return)      // Stay
            wait(1)
            compare(main.ask, "")
            compare(fakeDesk.quits, 0)
            press("Quit")
            keyClick(Qt.Key_Tab)
            compare(focused(), "Quit")
            keyClick(Qt.Key_Return)
            compare(fakeDesk.quits, 1)
        }
        function quitText(): string {
            fakeDesk.quitAsked()
            wait(1)
            const words = item("content").item.lines.join(" ")
            keyClick(Qt.Key_Escape)
            wait(1)
            return words
        }
        function test_quitTexts() {
            compare(quitText(), "Nothing will be lost.")
            day.addTask(0, "One")
            compare(quitText(), "Your log is off, so today’s task will be lost.")
            day.addTask(0, "Two")
            compare(quitText(), "Your log is off, so today’s 2 tasks will be lost.")
            bench.today.keepLog(true)
            compare(quitText(), "Your log is off, so today’s 2 tasks will be lost.")   // no file yet
            bench.today.chooseLog(bench.file)
            compare(quitText(), "Your tasks are saved.")
            verify(bench.read().startsWith("my notes\n"))
            verify(bench.read().includes("- [ ] Two"))
            bench.hide()
            day.addTask(0, "Three")
            compare(quitText(), "Your log file is missing, so today’s changes will be lost.")
        }
        function test_fileLostWhileQuitting() {
            day.addTask(0, "One")
            bench.today.keepLog(true)
            bench.today.chooseLog(bench.file)
            fakeDesk.quitAsked()
            wait(1)
            compare(item("content").item.lines.join(" "), "Your tasks are saved.")
            bench.hide()
            day.addTask(0, "Two")
            press("Quit")
            compare(fakeDesk.quits, 0)       // first shows that something would be lost
            compare(item("content").item.lines.join(" "), "Your log file is missing, so today’s changes will be lost.")
            keyClick(Qt.Key_Return)
            compare(fakeDesk.quits, 1)
        }
        function test_settings() {
            press("Show tasks")
            press("Settings")
            compare(main.panel, "settings")
            compare(focused(), "Close settings")
            verify(!item("quit").visible)
            go("Keep a log")
            keyClick(Qt.Key_Space)
            wait(1)
            verify(bench.settings.logOn)
            press("Choose")
            compare(fakeDesk.choices, 1)
            fakeDesk.fileChosen(bench.file)
            wait(1)
            compare(bench.today.logState, "connected")
            compare(item("content").last, 0)     // the settings never scroll
            verify(!item("scrollBar").visible)
            item("dayStart").forceActiveFocus()
            replace("6:30")
            compare(bench.settings.dayStart, "06:30")
            replace("99:99")
            compare(bench.settings.dayStart, "06:30")
            compare(item("dayStart").text, "06:30")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(main.panel, "list")          // back to where it was
            compare(focused(), "Settings")
        }
        function test_missingFile() {
            bench.today.keepLog(true)
            bench.today.chooseLog(bench.file)
            bench.hide()
            day.addTask(0, "While gone")
            tryCompare(bench.today, "logState", "missing", 3000)
            wait(1)
            compare(main.panel, "list")
            go("Choose file")
            bench.bringBack()
            keyClick(Qt.Key_Tab, Qt.ShiftModifier)
            compare(focused(), "Try again")
            keyClick(Qt.Key_Return)
            wait(1)
            compare(bench.today.logState, "connected")
            verify(bench.read().includes("- [ ] While gone"))
            verify(focused() !== "Try again")
        }
        function test_longListScrolls() {
            for (let i = 0; i < 40; i++)
                day.addTask(0, "Task " + i)
            press("Show tasks")
            const list = item("content")
            compare(main.stretch, 158)
            verify(item("scrollBar").visible)
            go("Task 39")
            wait(1)
            const at = root.Window.activeFocusItem.mapToItem(list, 0, 0).y
            verify(at >= 0 && at < list.height, "the focus stays in sight")
        }
        function test_mouse() {
            for (let i = 0; i < 40; i++)
                day.addTask(0, "Task " + i)
            press("Show tasks")
            const list = item("content"), bar = item("scrollBar")
            mouseWheel(list, 100, 100, 0, -120)
            verify(list.contentY > 0, "the wheel scrolls")
            list.contentY = 0
            mouseDrag(bar, bar.width / 2, 20, 0, 200, Qt.LeftButton, Qt.NoModifier, 20)
            verify(list.contentY > 0, "the bar scrolls")
            compare(fakeDesk.moves, 0)           // and the bunny stays where it is
            press("My day")
            const field = root.Window.activeFocusItem
            field.deselect()
            mouseDrag(field, 14, 18, 60, 0, Qt.LeftButton, Qt.NoModifier, 20)
            verify(field.selectedText, "dragging in a field selects")
            compare(fakeDesk.moves, 0)
            mouseDrag(main, 240, 200, 40, 30, Qt.LeftButton, Qt.NoModifier, 20)
            compare(fakeDesk.moves, 1)           // dragging the bunny moves it
        }
    }
}

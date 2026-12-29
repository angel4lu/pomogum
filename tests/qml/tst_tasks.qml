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
        property bool dark: false
        property int percent: 100
        property bool canGrow: true
        property bool canShrink: true
        function stepSize(by) {}
        property bool reducedMotion: true
        property bool visible: true
        property bool seen: true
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
        function replaceWithoutEnter(words) { keyClick(Qt.Key_A, Qt.ControlModifier); type(words) }
        function item(name) { return findChild(main, name) }
        function tasks() {
            const out = []
            for (let i = 0; i < day.rowCount(); i++)
                out.push(day.data(day.index(i, 0), 256))
            return out.join(", ")
        }
        function fillDay() {
            for (const t of ["Read", "Write", "Coffee"])
                day.addTask(t)
            press("Show tasks")
        }

        function test_addingTasks() {
            press("Show tasks")
            compare(focused(), "Hide tasks")
            verify(!item("count").visible)
            go("New task")
            enter("Coffee")
            compare(focused(), "New task")
            enter("Water")
            keyClick(Qt.Key_Return)              // nothing typed: nothing added
            compare(tasks(), "Coffee, Water")
            compare(item("count").text, "0/2")
            type("oops")
            keyClick(Qt.Key_Escape)
            compare(item("newLine").text, "")
            compare(tasks(), "Coffee, Water")
        }
        function test_addingWithTheMouse() {
            press("Show tasks")
            const field = item("newLine")
            mouseClick(field, 100, 10)
            compare(focused(), "New task")
            item("gear").forceActiveFocus()
            mouseClick(field, -20, 16)           // the dotted box
            compare(focused(), "New task")
            enter("Tea")
            compare(tasks(), "Tea")
        }
        function test_halfTypedTaskIsKept() {
            fillDay()
            go("New task")
            type("Call mum")
            press("Write")                       // editing another task leaves it there
            compare(item("newLine").text, "Call mum")
            compare(tasks(), "Read, Write, Coffee")
            press("Hide tasks")
            compare(tasks(), "Read, Write, Coffee, Call mum")
            press("Show tasks")
            compare(item("newLine").text, "")
            type("x")
            go("New task")
            type("Tea")
            fakeDesk.quitAsked()
            wait(1)
            compare(tasks(), "Read, Write, Coffee, Call mum, Tea")
        }
        function test_ticking() {
            fillDay()
            go("Done: Read")
            keyClick(Qt.Key_Space)
            compare(item("count").text, "1/3")
            verify(!item("count").all)
            compare(focused(), "Done: Read")
            keyClick(Qt.Key_Space)
            compare(item("count").text, "0/3")
            for (const t of ["Read", "Write", "Coffee"]) {
                go("Done: " + t)
                keyClick(Qt.Key_Space)
            }
            verify(item("count").all)
        }
        function test_tickingWithAScreenReader() {
            fillDay()
            go("Done: Read")
            const box = root.Window.activeFocusItem
            box.Accessible.toggleAction()
            compare(item("count").text, "1/3")
            compare(box.checked, true)
            box.Accessible.pressAction()
            compare(item("count").text, "0/3")
            compare(box.checked, false)
        }
        function test_editingATask() {
            fillDay()
            press("Read")
            compare(focused(), "Task")
            replace("Read slowly")
            compare(tasks(), "Read slowly, Write, Coffee")
            compare(focused(), "Read slowly")
            keyClick(Qt.Key_Return)
            wait(1)
            type("x")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(tasks(), "Read slowly, Write, Coffee")
            compare(focused(), "Read slowly")
            keyClick(Qt.Key_Return)      // the thrown away text is not back
            wait(1)
            keyClick(Qt.Key_Return)
            wait(1)
            compare(tasks(), "Read slowly, Write, Coffee")
        }
        function test_escapeStopsTheNewLine() {
            fillDay()
            for (const words of ["", "oops"]) {
                go("New task")
                type(words)
                keyClick(Qt.Key_Escape)
                verify(!item("newLine").activeFocus)
                compare(item("newLine").text, "")
                compare(tasks(), "Read, Write, Coffee")
                type("x")                        // goes nowhere
                compare(item("newLine").text, "")
            }
            go("Start")                          // the keyboard still works
        }
        function test_escapeOutsideTheEditor_data() {
            return [{tag: "Done: Read"}, {tag: "New task"}, {tag: "Start"}]
        }
        function test_escapeOutsideTheEditor(data) {
            fillDay()
            press("Write")
            replaceWithoutEnter("Write it all")
            go(data.tag)
            keyClick(Qt.Key_Escape)
            compare(item("content").item.edit, null)
            compare(tasks(), "Read, Write it all, Coffee")     // words typed elsewhere are kept
            press("My day")
            replaceWithoutEnter("Thesis")
            go(data.tag)
            keyClick(Qt.Key_Escape)
            compare(item("content").item.edit, null)
            compare(day.name, "Thesis")
        }
        function test_movingATask() {
            fillDay()
            press("Read")
            press("Move down")
            compare(tasks(), "Write, Read, Coffee")
            compare(focused(), "Move down")
            keyClick(Qt.Key_Return)
            wait(1)
            compare(tasks(), "Write, Coffee, Read")
            compare(focused(), "Move up")      // it can't go further down
            keyClick(Qt.Key_Return)
            wait(1)
            compare(tasks(), "Write, Read, Coffee")
        }
        function test_deletingATask() {
            fillDay()
            press("Read")
            press("Delete")
            compare(tasks(), "Write, Coffee")
            compare(focused(), "My day")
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
            compare(tasks(), "Read it all, Write, Coffee")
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
            day.addTask("One")
            compare(quitText(), "Your log is off, so today’s task will be lost.")
            day.addTask("Two")
            compare(quitText(), "Your log is off, so today’s 2 tasks will be lost.")
            bench.today.keepLog(true)
            compare(quitText(), "Your log is off, so today’s 2 tasks will be lost.")   // no file yet
            bench.today.chooseLog(bench.file)
            compare(quitText(), "Your tasks are saved.")
            verify(bench.read().startsWith("my notes\n"))
            verify(bench.read().includes("- [ ] Two"))
            bench.hide()
            day.addTask("Three")
            compare(quitText(), "Your log file is missing, so today’s changes will be lost.")
        }
        function test_fileLostWhileQuitting() {
            day.addTask("One")
            bench.today.keepLog(true)
            bench.today.chooseLog(bench.file)
            fakeDesk.quitAsked()
            wait(1)
            compare(item("content").item.lines.join(" "), "Your tasks are saved.")
            bench.hide()
            day.addTask("Two")
            press("Quit")
            compare(fakeDesk.quits, 0)       // first shows that something would be lost
            compare(item("content").item.lines.join(" "), "Your log file is missing, so today’s changes will be lost.")
            keyClick(Qt.Key_Return)
            compare(fakeDesk.quits, 1)
        }
        function test_countWhileClosed() {
            const day = bench.today.day
            verify(!item("tasksDone").visible)   // nothing to count
            day.addTask("Read")
            day.addTask("Write")
            verify(item("tasksDone").visible)
            compare(item("tasksDone").children[0].text, "0/2")
            day.setDone(0, true)
            compare(item("tasksDone").children[0].text, "1/2")
            press("Show tasks")
            verify(!item("tasksDone").visible)   // the open list shows it
            press("Hide tasks")
            verify(item("tasksDone").visible)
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
            verify(!item("scrollBar").visible)
            tryCompare(item("content"), "last", 0)     // the settings never scroll, once the bunny has grown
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
            day.addTask("While gone")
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
        function test_noScrollBarWhileOpening() {
            fakeDesk.reducedMotion = false
            press("Show tasks")
            let steps = 0
            while (main.stretch < main.wanted() && steps++ < 200) {
                verify(!item("scrollBar").visible, "at " + main.stretch)
                wait(5)
            }
            verify(steps > 3)
            verify(!item("scrollBar").visible)
            fakeDesk.reducedMotion = true
        }
        function test_longListScrolls() {
            for (let i = 0; i < 40; i++)
                day.addTask("Task " + i)
            press("Show tasks")
            const list = item("content")
            compare(main.stretch, 158)
            verify(item("scrollBar").visible)
            go("Task 39")
            wait(1)
            const at = root.Window.activeFocusItem.mapToItem(list, 0, 0).y
            verify(at >= 0 && at < list.height, "the focus stays in sight")
            go("New task")
            for (const t of ["a", "b", "c"])
                enter(t)
            const line = item("newLine"), bottom = line.mapToItem(list, 0, line.height).y
            verify(bottom <= list.height, "and so does the line being typed in")
        }
        function test_mouse() {
            for (let i = 0; i < 40; i++)
                day.addTask("Task " + i)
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

import QtQuick
import QtTest
import Bunny

// Story 3: "Log this session?"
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
        signal quitAsked()
        signal fileChosen(string file)
        function makeRoom(stretch) {}
        function startMove() {}
        function chooseFile() {}
        function quitApp() { quits++ }
    }
    Component { id: app; Main { desk: fakeDesk; today: bench.today; settings: bench.settings; timer: bench.timer } }

    TestCase {
        name: "LogQuestion"
        when: windowShown
        property var main
        readonly property var timer: bench.timer

        function init() {
            bench.renew()
            fakeDesk.quits = 0
            fakeDesk.reducedMotion = true
            bench.today.keepLog(true)
            bench.today.chooseLog(bench.file)
            main = app.createObject(root)
            main.forceActiveFocus()
            wait(0)
        }
        function cleanup() { main.destroy(); wait(0) }

        function item(name) { return findChild(main, name) }
        function bunny() { return main.children.find(i => i.mood !== undefined) }
        function focused(): string {
            const i = root.Window.activeFocusItem
            return !i ? "" : i.placeholderText || i.text || ""
        }
        function go(label) {
            for (let i = 0; i < 100 && focused() !== label; i++)
                keyClick(Qt.Key_Tab)
            compare(focused(), label)
        }
        function press(label) { go(label); keyClick(Qt.Key_Return); wait(1) }
        function type(words) { for (const c of words) keyClick(c) }
        function message() { return item("message").visible ? item("message").text : "" }

        function end() {       // a whole focus session
            timer.start()
            bench.pass(25 * 60)
            wait(1)
        }

        function test_logWithEnter() {
            end()
            compare(message(), "Log this session?")
            compare(focused(), "Optional")
            verify(!item("mainButton").visible)
            verify(!item("gear").enabled)
            verify(item("more").enabled)
            type("two done")
            verify(!item("logName"))
            keyClick(Qt.Key_Tab)
            compare(focused(), "Log it")
            keyClick(Qt.Key_Tab)
            compare(focused(), "Skip it")
            keyClick(Qt.Key_Tab, Qt.ShiftModifier)
            keyClick(Qt.Key_Tab, Qt.ShiftModifier)
            compare(focused(), "Optional")
            keyClick(Qt.Key_Tab, Qt.ShiftModifier)          // before the note comes a button, nothing to type in
            verify(root.Window.activeFocusItem.placeholderText === undefined)
            keyClick(Qt.Key_Tab)
            keyClick(Qt.Key_Return)
            wait(1)
            verify(bench.read().includes("- 10:42-11:07 · Focus · Focus · two done\n"), bench.read())
            compare(timer.state, "ready")
            compare(focused(), "Start")
            compare(main.view, "")
            compare(bunny().mood, BunnyPicture.Tea)
        }
        function test_skipAsksAgain() {
            end()
            type("typed")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(message(), "Skip without logging?")
            compare(focused(), "Go back")
            keyClick(Qt.Key_Return)
            wait(1)
            compare(message(), "Log this session?")
            compare(item("logNote").text, "typed")
            press("Skip it")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(message(), "Log this session?")
            press("Skip it")
            compare(focused(), "Go back")
            press("Skip it")
            compare(timer.state, "ready")
            verify(!bench.read().includes("Focus"))
            end()
            compare(message(), "Log this session?")       // not at the second question
        }
        function test_gumStaysUntilTheAnswer() {
            fakeDesk.reducedMotion = false
            timer.start()
            bench.pass(25 * 60)
            compare(message(), "Time’s up!")               // the pop comes first
            compare(main.view, "")
            tryCompare(main, "view", "log", 2000)
            compare(bunny().mood, BunnyPicture.Popped)
            keyClick(Qt.Key_Return)
            wait(1)
            compare(bunny().mood, BunnyPicture.Tea)
        }
        function test_afterSkippedFocusAndBreak() {
            press("Start")
            press("Skip")
            press("Skip")
            wait(1)
            compare(message(), "Log this session?")
            compare(bunny().mood, BunnyPicture.Plain)
            keyClick(Qt.Key_Return)
            wait(1)
            timer.start()
            timer.skip()
            wait(1)
            compare(message(), "Log this session?")
        }
        function test_replacesListAndSettings() {
            for (const panel of ["list", "settings"]) {
                main.panel = panel
                wait(1)
                end()
                compare(main.view, "log")
                verify(item("clock").visible)
                keyClick(Qt.Key_Return)
                wait(1)
                compare(main.view, panel)
                timer.start()
                timer.skip()
                timer.answer(false)
            }
        }
        function test_questionWaitsForTheList() {
            bench.today.day.addTask("Read")
            end()
            type("two done")
            press("Show tasks")
            compare(main.view, "list")
            compare(message(), "Log this session?")
            verify(!item("gear").enabled)
            go("Done: Read")
            keyClick(Qt.Key_Space)
            go("New task")
            type("Tea")
            timer.start()                                   // also from the panel menu
            compare(timer.state, "asking")
            press("Answer")
            compare(main.view, "log")
            compare(focused(), "Optional")
            compare(item("logNote").text, "two done")
            keyClick(Qt.Key_Return)
            wait(1)
            verify(bench.read().includes("- 10:42-11:07 · Focus · Focus · two done\n"), bench.read())
            verify(bench.read().includes("- [ ] Tea"), bench.read())
            compare(bench.today.day.doneCount, 1)
            compare(main.view, "list")
            compare(focused(), "Start")
            timer.start()
            timer.skip()
            wait(1)
            compare(main.view, "log")                       // the next question comes by itself
        }
        function test_hidingTheListAsksAgain() {
            for (const panel of ["", "list", "settings"]) {
                main.panel = panel
                wait(1)
                end()
                press("Show tasks")
                compare(main.view, "list", "from " + panel)
                press("Hide tasks")
                compare(main.view, "log")
                keyClick(Qt.Key_Return)
                wait(1)
                compare(main.view, "")
                timer.skip()                                // the break
            }
        }
        function test_listFromTheSecondQuestion() {
            end()
            press("Skip it")
            compare(message(), "Skip without logging?")
            press("Show tasks")
            compare(message(), "Log this session?")
            press("Answer")
            compare(main.view, "log")
        }
        function test_quittingWhileTheQuestionWaits() {
            end()
            type("typed")
            press("Show tasks")
            press("Quit")
            compare(main.view, "quit")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(main.view, "list")
            main.destroy()                                  // open it again
            main = app.createObject(root)
            wait(1)
            compare(main.view, "log")
            compare(item("logNote").text, "typed")
        }
        function test_typedTaskIsKept() {
            bench.today.day.addTask("Read")
            press("Show tasks")
            press("Read")
            type("Read it all")
            end()
            compare(main.view, "log")
            tryVerify(() => bench.read().includes("- [ ] Read it all"), 1000)
        }
        function test_quittingKeepsTheQuestion() {
            end()
            type("typed")
            press("Quit")
            compare(item("content").item.lines.join(" "), "The log question will wait for you.")
            keyClick(Qt.Key_Escape)
            wait(1)
            compare(item("logNote").text, "typed")
            press("Quit")
            keyClick(Qt.Key_Tab)
            keyClick(Qt.Key_Return)
            compare(fakeDesk.quits, 1)
            compare(timer.state, "asking")
            main.destroy()                                  // open it again
            main = app.createObject(root)
            wait(1)
            compare(main.view, "log")
            compare(item("logNote").text, "typed")
        }
        function test_missingFile() {
            end()
            bench.hide()
            keyClick(Qt.Key_Return)
            wait(1)
            compare(timer.state, "ready")
            compare(main.view, "list")                      // shows the notice
            fakeDesk.quitAsked()
            wait(1)
            compare(item("content").item.lines.join(" "), "Your log file is missing, so today’s changes will be lost.")
            keyClick(Qt.Key_Escape)
            bench.bringBack()
            verify(bench.today.saveNow())
            verify(bench.read().includes("- 10:42-11:07 · Focus · Focus\n"))
        }
        function test_logOffAsksNothing() {
            bench.today.keepLog(false)
            end()
            compare(timer.state, "ready")
            compare(main.view, "")
        }
    }
}

import QtQuick
import QtTest
import Bunny

// Story 2: the timer on the tummy, its questions, and what the bunny shows.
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
        name: "Timer"
        when: windowShown
        property var main
        readonly property var timer: bench.timer

        function init() {
            bench.renew()
            fakeDesk.quits = 0
            fakeDesk.reducedMotion = true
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

        function test_wholeCycleByKeyboard() {
            press("Start")
            compare(timer.state, "running")
            compare(focused(), "Pause")
            bench.pass(60)
            keyClick(Qt.Key_Return)              // pausing asks nothing
            compare(timer.state, "paused")
            compare(message(), "Focus")
            compare(focused(), "Resume")
            bench.pass(60)
            compare(timer.left, 24 * 60)
            keyClick(Qt.Key_Return)
            compare(timer.state, "running")
        }
        function test_skipAndResetAskInFocus_data() {
            return [{tag: "Skip", next: "short"}, {tag: "Reset", next: "focus"}]
        }
        function test_skipAndResetAskInFocus(data) {
            press("Start")
            press(data.tag)
            compare(message(), data.tag + " this session?")
            compare(focused(), "Keep going")
            bench.pass(60)
            compare(timer.left, 24 * 60)          // it goes on while it asks
            keyClick(Qt.Key_Return)
            compare(message(), "Focus")
            compare(timer.state, "running")
            press(data.tag)
            keyClick(Qt.Key_Escape)
            compare(message(), "Focus")
            compare(timer.state, "running")
            press("Pause")
            press(data.tag)                       // also while paused
            compare(message(), data.tag + " this session?")
            compare(focused(), "Go back")
            keyClick(Qt.Key_Return)
            compare(timer.state, "paused")
            compare(focused(), "Resume")
            press(data.tag)
            press(data.tag)
            compare(timer.state, "ready")
            compare(timer.type, data.next)
            compare(focused(), "Start")
        }
        function test_breaksAskNothing() {
            timer.start()
            timer.skip()
            compare(bunny().mood, BunnyPicture.Tea)
            press("Start")
            keyClick(Qt.Key_Return)
            compare(timer.state, "paused")
            press("Reset")
            compare(timer.state, "ready")
            compare(timer.type, "short")
            compare(focused(), "Start")
            keyClick(Qt.Key_Return)
            press("Skip")
            compare(timer.type, "focus")
            compare(message(), "")
        }
        function foot(label) {
            const all = [], look = i => { if (i.text === label && i.bare) all.push(i); for (const c of i.children) look(c) }
            look(main)
            compare(all.length, 1)
            return all[0]
        }
        function test_skipBeforeStarting() {
            verify(!foot("Reset").enabled)       // nothing to start over
            press("Skip")
            compare(message(), "")
            compare(timer.type, "short")
            compare(timer.focusDone, 1)
            compare(focused(), "Start")
            press("Skip")
            compare(timer.type, "focus")
            compare(timer.focusDone, 1)
            compare(timer.state, "ready")
        }
        function test_doubleClickSkipsOnce() {
            const skip = foot("Skip")
            mouseDoubleClickSequence(skip)
            compare(timer.type, "short")
            wait(600)                            // no longer part of the double click
            mouseClick(skip)
            compare(timer.type, "focus")
            compare(timer.focusDone, 1)
        }
        function test_startOver() {
            timer.skip()
            press("Start")
            press("Reset")                       // the break again
            compare(timer.type, "short")
            compare(timer.state, "ready")
            compare(message(), "")
            press("Reset")
            compare(message(), "Start over?")
            compare(focused(), "Go back")
            keyClick(Qt.Key_Return)
            compare(message(), "")
            compare(timer.focusDone, 1)
            press("Reset")
            keyClick(Qt.Key_Escape)
            compare(timer.focusDone, 1)
            press("Reset")
            timer.start()                        // from the panel menu
            compare(main.ask, "")
            timer.reset()
            press("Reset")
            press("Reset")
            compare(timer.type, "focus")
            compare(timer.focusDone, 0)
            compare(focused(), "Start")
            verify(!foot("Reset").enabled)
        }
        function test_quitKeepsTheSquares() {
            timer.skip()
            press("Quit")
            keyClick(Qt.Key_Tab)
            keyClick(Qt.Key_Return)
            compare(fakeDesk.quits, 1)
            compare(timer.focusDone, 1)
            compare(timer.type, "short")
        }
        function test_endClosesQuestions() {
            for (const ask of ["skip", "reset", "quit"]) {
                timer.start()
                if (ask === "quit")
                    fakeDesk.quitAsked()
                else
                    main.leaveSession(ask)
                compare(main.ask, ask)
                bench.pass(25 * 60)
                compare(main.ask, "")
                compare(timer.type, "short")
                timer.start()
                timer.skip()
            }
        }
        function test_theTypeCannotBeChanged() {
            const word = item("sessionType")
            compare(word.text, "Focus")
            verify(!item("sessionName"))
            main.forceActiveFocus()
            const first = (keyClick(Qt.Key_Tab), root.Window.activeFocusItem)
            for (let i = 0; i < 30; ++i) {
                verify(root.Window.activeFocusItem !== word)
                verify(root.Window.activeFocusItem.placeholderText === undefined, "nothing to type in")
                keyClick(Qt.Key_Tab)
                if (root.Window.activeFocusItem === first)
                    break
            }
            compare(root.Window.activeFocusItem, first)
            mouseClick(word)
            type("x")
            compare(word.text, "Focus")
            compare(root.Window.activeFocusItem, first)
            press("Start")
            compare(message(), "Focus")
            bench.pass(25 * 60)
            compare(word.text, "Short break")
        }
        function test_minutesForOneSession() {
            press("25:00. Change the time for this session")
            verify(item("minutesField").activeFocus)
            type("40")
            keyClick(Qt.Key_Return)
            compare(timer.minutes, 40)
            compare(focused(), "40:00. Change the time for this session")
            keyClick(Qt.Key_Return)
            type("12")
            keyClick(Qt.Key_Escape)
            compare(timer.minutes, 40)
            keyClick(Qt.Key_Return)
            type("90")
            keyClick(Qt.Key_Tab)                 // leaving the field saves too, within the limits
            compare(timer.minutes, 60)
            press("Start")
            verify(!item("changeMinutes").visible)
            compare(bench.settings.focusMinutes, 25)
        }
        function test_settingsDuringASession() {
            press("Start")
            press("Settings")
            verify(!item("clock").visible)
            verify(!item("mainButton").visible)
            bench.pass(300)
            press("Longer focus")
            compare(bench.settings.focusMinutes, 26)
            compare(timer.left, 20 * 60)
            bench.pass(20 * 60)
            compare(main.panel, "settings")      // stays open; the break is ready
            compare(timer.type, "short")
            press("Back")
            verify(item("clock").visible)
        }
        function test_defaultMinutes() {
            press("Settings")
            press("Longer focus")
            compare(timer.left, 26 * 60)
            go("Shorter short break")
            for (let i = 0; i < 4; i++)
                keyClick(Qt.Key_Return)
            compare(bench.settings.shortMinutes, 1)
            compare(focused(), "Longer short break")
            compare(item("content").last, 0)
        }
        function test_quitDuringASession() {
            press("Start")
            press("Quit")
            const words = () => item("content").item.lines.join(" ")
            compare(words(), "This session will stop and won’t be logged.")
            bench.today.day.addTask("One")
            compare(words(), "This session will stop and won’t be logged. Your log is off, so today’s task will be lost.")
            bench.pass(60)
            compare(timer.left, 24 * 60)
            keyClick(Qt.Key_Tab)
            keyClick(Qt.Key_Return)
            compare(fakeDesk.quits, 1)
            compare(timer.state, "ready")
        }
        function test_whatTheBunnyShows() {
            compare(bunny().mood, BunnyPicture.Plain)
            fakeDesk.reducedMotion = false
            press("Start")
            compare(bunny().mood, BunnyPicture.Bubble)
            bench.pass(25 * 60 / 2)
            compare(bunny().share, .5)
            fakeDesk.reducedMotion = true
            bench.pass(60)
            compare(bunny().share, .5)           // steps of 10%
            fakeDesk.reducedMotion = false
            verify(!bunny().lastSeconds)
            bench.pass(25 * 30 - 60 - 10)
            verify(bunny().lastSeconds)
            tryVerify(() => bunny().shiver !== 0)
            timer.pause()
            compare(bunny().shiver, 0)
            timer.start()
            bench.pass(10)
            compare(main.ask, "end")
            compare(message(), "Time’s up!")
            compare(bunny().mood, BunnyPicture.Popped)
            verify(!item("quit").enabled)
            tryCompare(main, "ask", "", 2000)
            compare(bunny().burst, 1)
            compare(bunny().mood, BunnyPicture.Popped)
            verify(item("mainButton").visible)
            press("Start")
            compare(bunny().mood, BunnyPicture.Tea)
        }
        function test_noPopWhenLate() {
            fakeDesk.reducedMotion = false
            timer.start()
            bench.pass(9999)
            compare(main.ask, "")
            compare(bunny().mood, BunnyPicture.Popped)
        }
    }
}

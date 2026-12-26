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
        property bool reducedMotion: true
        property bool visible: true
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
            keyClick(Qt.Key_Return)
            compare(message(), "Pause this session?")
            compare(focused(), "Keep going")
            bench.pass(60)
            compare(timer.left, 24 * 60)          // it goes on while it asks
            keyClick(Qt.Key_Return)
            compare(message(), "Focus")
            compare(timer.state, "running")
            keyClick(Qt.Key_Return)
            keyClick(Qt.Key_Escape)
            compare(timer.state, "running")
            compare(message(), "Focus")
            press("Pause")
            press("Pause")
            compare(timer.state, "paused")
            compare(focused(), "Resume")
            keyClick(Qt.Key_Return)
            compare(timer.state, "running")
        }
        function test_skipAsksOnlyInFocus() {
            press("Start")
            press("Skip")
            compare(message(), "Skip this session?")
            compare(focused(), "Keep going")
            press("Skip")
            compare(timer.type, "short")
            compare(focused(), "Start")
            compare(bunny().mood, BunnyPicture.Tea)
            keyClick(Qt.Key_Return)
            keyClick(Qt.Key_Return)              // a break pauses at once
            compare(timer.state, "paused")
            press("Skip")
            compare(timer.type, "focus")
        }
        function test_resetAsksNothing() {
            press("Start")
            bench.pass(600)
            press("Reset")
            compare(timer.state, "ready")
            compare(timer.left, 25 * 60)
            compare(focused(), "Start")
        }
        function test_endClosesQuestions() {
            for (const ask of ["pause", "skip", "quit"]) {
                timer.start()
                if (ask === "quit")
                    fakeDesk.quitAsked()
                else
                    main.question(ask)
                compare(main.ask, ask)
                bench.pass(25 * 60)
                compare(main.ask, "")
                compare(timer.type, "short")
                timer.start()
                timer.skip()
            }
        }
        function test_name() {
            const field = item("sessionName")
            compare(field.text, "Focus")
            go("Name this session")
            type("Key papers")
            keyClick(Qt.Key_Return)              // Enter starts
            compare(timer.state, "running")
            compare(message(), "Key papers")
            compare(focused(), "Pause")
            bench.pass(25 * 60)
            compare(field.text, "Short break")
            go("Name this session")
            keyClick(Qt.Key_Delete)
            compare(field.text, "")
            keyClick(Qt.Key_Tab)
            compare(field.text, "Short break")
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
            bench.today.day.addTask(0, "One")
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

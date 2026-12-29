import QtQuick
import QtTest
import Bunny

// What moves on the bunny, and above all when it stands still.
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
        property bool reducedMotion: false
        property bool visible: true
        property bool seen: true
        signal quitAsked()
        signal fileChosen(string file)
        function stepSize(by) {}
        function makeRoom(stretch) {}
        function startMove() {}
        function chooseFile() {}
        function quitApp() {}
    }
    Component { id: app; Main { desk: fakeDesk; today: bench.today; settings: bench.settings; timer: bench.timer } }
    Component { id: counter; BunnyMotion { loop: "steam"; allowed: true } }

    TestCase {
        name: "Counter"
        when: windowShown

        function test_countsOnlyWhileAllowed() {
            const motion = counter.createObject(root)
            compare(motion.step, 0)
            tryCompare(motion, "step", 1, 600)
            tryCompare(motion, "step", 2, 600)
            motion.allowed = false
            compare(motion.step, -1)
            wait(500)
            compare(motion.step, -1)
            motion.allowed = true              // from the start again
            compare(motion.step, 0)
            motion.count = 9
            tryCompare(motion, "step", 0, 600)
            motion.loop = ""
            compare(motion.step, -1)
            motion.destroy()
        }
    }

    TestCase {
        name: "Motion"
        when: windowShown
        property var main
        readonly property var timer: bench.timer

        function init() {
            bench.renew()
            fakeDesk.reducedMotion = false
            fakeDesk.seen = true
            main = app.createObject(root)
            wait(0)
        }
        function cleanup() { main.destroy(); wait(0) }
        function bunny() { return main.children.find(i => i.mood !== undefined) }
        function still() { return bunny().step === -1 && bunny().lift === 0 }
        function shortBreak(minutes) {
            timer.skip()
            compare(timer.type, "short")
            if (minutes)
                timer.minutes = minutes
        }

        function test_sipsAreSpreadOverTheBreak_data() { return [{minutes: 1}, {minutes: 5}, {minutes: 15}] }
        function test_sipsAreSpreadOverTheBreak(data) {
            shortBreak(data.minutes)
            verify(still())
            compare(bunny().level, 0)
            timer.start()
            compare(bunny().step, 0)
            fakeDesk.reducedMotion = true      // only the level: it follows the time at once
            const all = data.minutes * 60
            for (let second = 1; second < all; ++second) {
                bench.pass(1)
                let wanted = 0
                for (let k = 1; k <= 9; ++k)
                    if (second >= k * all / 9 - 2 - 1e-6)
                        wanted = k
                compare(bunny().level, wanted, `after ${second} seconds`)
                verify(still())
            }
            compare(bunny().level, 9)
        }
        function test_aSipLiftsTheCup() {
            shortBreak(1)
            timer.start()
            bench.pass(4)
            compare(bunny().lift, 0)
            bench.pass(1)                      // 4.67 s: the first sip
            compare(bunny().lift, 2)
            compare(bunny().level, 0)
            tryCompare(bunny(), "lift", 5, 400)
            compare(bunny().level, 0)
            tryCompare(bunny(), "lift", 0, 1600)
            compare(bunny().level, 1)
            verify(bunny().step >= 0)
        }
        function test_pausePutsTheCupDown() {
            shortBreak(1)
            timer.start()
            bench.pass(5)
            verify(bunny().lift > 0)
            timer.pause()
            verify(still())
            compare(bunny().level, 1)
            bench.pass(600)                    // paused time doesn't count
            compare(bunny().level, 1)
            timer.start()
            compare(bunny().step, 0)
            compare(bunny().level, 1)
            bench.pass(2)
            compare(bunny().level, 1)
        }
        function test_afterALongAbsenceTheLevelIsRightAtOnce() {
            shortBreak(5)
            timer.start()
            bench.pass(150)
            compare(bunny().lift, 0)
            compare(bunny().level, 4)
            fakeDesk.seen = false
            verify(still())
            bench.pass(35)
            verify(still())
            compare(bunny().level, 5)
            fakeDesk.seen = true
            compare(bunny().step, 0)
            compare(bunny().lift, 0)
        }
        function test_skipAndResetStopAtOnce() {
            shortBreak(1)
            timer.start()
            bench.pass(5)
            timer.reset()
            verify(still())
            compare(bunny().level, 0)
            timer.start()
            bench.pass(5)
            timer.skip()
            verify(still())
            compare(bunny().mood, BunnyPicture.Plain)
        }
        function test_movesOnWithTheSettingsOpen() {
            shortBreak(5)
            timer.start()
            main.open("settings")
            verify(bunny().glasses)
            tryCompare(bunny(), "step", 1, 600)
        }
        function test_longBreak() {
            for (let n = 0; n < 7; ++n)
                timer.skip()
            compare(timer.type, "long")
            compare(bunny().mood, BunnyPicture.Nap)
            verify(still())
            timer.start()
            compare(bunny().step, 0)
            tryCompare(bunny(), "step", 1, 900)
            findChild(main, "motion").count = 9
            tryCompare(bunny(), "step", 0, 900)
            bench.pass(60)
            compare(bunny().lift, 0)
            timer.pause()
            verify(still())
            timer.start()
            fakeDesk.seen = false
            verify(still())
            fakeDesk.seen = true
            compare(bunny().step, 0)
            fakeDesk.reducedMotion = true
            verify(still())
            fakeDesk.reducedMotion = false
            timer.reset()
            verify(still())
            timer.start()
            timer.skip()
            verify(still())
            compare(bunny().mood, BunnyPicture.Plain)
        }
        function test_focusStaysStill() {
            verify(still())
            timer.start()
            bench.pass(60)
            verify(still())
            compare(bunny().level, 0)
        }
    }
}

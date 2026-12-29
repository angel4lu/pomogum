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
        function reach(type) {             // waits, not started
            for (let n = 0; timer.type !== type && n < 8; ++n)
                timer.skip()
            compare(timer.type, type)
        }
        function finish() {
            timer.start()
            bench.pass(timer.minutes * 60)
        }
        readonly property var endings: [
            {tag: "focus", mood: BunnyPicture.Popped, round: 24, pictures: 120},
            {tag: "short", mood: BunnyPicture.Sipped, round: 20, pictures: 20},
            {tag: "long", mood: BunnyPicture.Drowsy, round: 15, pictures: 15}
        ]
        function keepLog() {
            bench.today.keepLog(true)
            bench.today.chooseLog(bench.file)
        }
        function test_endingRepeatsWhileTheQuestionIsOpen_data() { return endings }
        function test_endingRepeatsWhileTheQuestionIsOpen(data) {
            reach(data.tag)
            keepLog()
            const motion = findChild(main, "motion")
            finish()
            compare(timer.state, "asking")
            if (data.tag === "focus") {
                verify(bunny().burst < 1)
                verify(still())                // the pop comes first
            }
            tryCompare(main, "view", "log", 2000)
            compare(bunny().mood, data.mood)
            tryVerify(() => bunny().step >= 1, 1000)
            motion.count = data.pictures - 1
            tryCompare(bunny(), "step", 0, 1000)      // again and again
            main.sure = true
            tryVerify(() => bunny().step >= 1, 1000)
            main.sure = false
            main.toggleList()
            compare(main.view, "list")
            const now = bunny().step
            tryVerify(() => bunny().step > now, 1000)
            fakeDesk.seen = false
            verify(still())
            compare(bunny().mood, data.mood)
            fakeDesk.seen = true
            compare(bunny().step, 0)
            timer.answer(true)
            verify(still())
            verify(bunny().mood !== data.mood)
        }
        function test_skippedHasNoEnding_data() { return endings }
        function test_skippedHasNoEnding(data) {
            reach(data.tag)
            keepLog()
            timer.start()
            bench.pass(30)
            timer.skip()
            compare(timer.state, "asking")
            verify(still())
            verify(bunny().mood !== data.mood)
        }
        function test_oneRoundWithoutTheLog_data() { return endings }
        function test_oneRoundWithoutTheLog(data) {
            reach(data.tag)
            finish()
            compare(timer.state, "ready")
            tryVerify(() => bunny().step >= 1, 2500)
            compare(bunny().mood, data.mood)
            findChild(main, "motion").count = data.round - 1
            tryCompare(bunny(), "step", -1, 1000)
            verify(still())
            compare(bunny().mood, data.tag === "focus" ? BunnyPicture.Popped : BunnyPicture.Plain)
        }
        function test_theNextSessionStopsTheEnding_data() { return endings }
        function test_theNextSessionStopsTheEnding(data) {
            for (const what of ["start", "skip"]) {
                reach(data.tag)
                finish()
                tryVerify(() => bunny().step >= 1, 2500)
                timer[what]()
                verify(bunny().mood !== data.mood)
                compare(findChild(main, "motion").once, "")
                timer.reset()
                verify(still())
            }
        }
        function test_startingOverStopsTheEnding() {
            reach("short")
            finish()
            tryVerify(() => bunny().step >= 1, 1000)
            timer.startOver()
            verify(still())
            compare(bunny().mood, BunnyPicture.Plain)
        }
        function test_noEndingWhenNobodySaw() {
            reach("short")
            timer.start()
            bench.pass(3600)                          // late: the computer slept
            verify(still())
            compare(bunny().mood, BunnyPicture.Plain)
            timer.skip()
            timer.start()
            fakeDesk.seen = false
            bench.pass(300)
            fakeDesk.seen = true
            verify(still())
            compare(bunny().mood, BunnyPicture.Plain)
        }
        function test_lateEndingWithTheQuestionOpen() {
            reach("short")
            keepLog()
            timer.start()
            fakeDesk.seen = false
            bench.pass(3600)
            verify(still())
            fakeDesk.seen = true
            compare(bunny().mood, BunnyPicture.Sipped)
            compare(bunny().step, 0)
        }
        function test_reducedMotionEndsWithAStillPicture_data() { return endings }
        function test_reducedMotionEndsWithAStillPicture(data) {
            fakeDesk.reducedMotion = true
            reach(data.tag)
            finish()                                  // the log is off: as before
            verify(still())
            compare(bunny().mood, data.tag === "focus" ? BunnyPicture.Popped : BunnyPicture.Plain)
            reach(data.tag)
            keepLog()
            finish()
            compare(bunny().mood, data.mood)
            wait(700)
            verify(still())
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

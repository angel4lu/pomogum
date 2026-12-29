import QtQuick
import QtTest
import Bunny

// What moves on the bunny, and above all when it stands still.
Item {
    id: root
    width: 472
    height: 1200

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
}

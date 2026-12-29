import QtQuick

// Counts the pictures of the loop that the bunny shows. The drawing itself is in BunnyArt.
Item {
    id: motion
    property var timer: null
    property bool allowed: false       // the bunny is seen and may move
    property bool popping: false       // the gum still flies: its ending comes after that
    // the session whose ending is shown: "focus", "short", "long" or ""
    readonly property string ending: once || (timer && timer.complete ? timer.type : "")
    property string loop: ending ? (popping ? "" : ({focus: "drip", short: "look", long: "drowse"})[ending])
        : !timer || timer.state !== "running" ? "" : timer.type === "short" ? "steam" : timer.type === "long" ? "snore" : ""   // "" for none

    readonly property var loops: ({
        // pace in ms, how many pictures, and for an ending how many are one round
        steam: [400, 10],
        snore: [600, 10],
        drip: [300, 120, 24],          // 24 for the drips, 20 for the eyes
        look: [250, 20, 20],
        drowse: [400, 15, 15]
    })
    readonly property string active: allowed ? loop : ""
    readonly property int step: active ? count : -1
    property int count: 0
    onActiveChanged: {
        count = 0
        settle()
    }

    // Without a log question an ending plays one round, if the bunny was seen when the session ended.
    property string once: ""
    property string next: ""           // what waits meanwhile; anything else that happens stops the ending
    function waiting(): string { return [timer.state, timer.type, timer.focusDone].join() }
    onAllowedChanged: if (!allowed) once = ""
    Connections {
        target: motion.timer
        function onEnded(type, late) {
            if (motion.timer.state !== "ready" || late || !motion.allowed)
                return
            motion.next = motion.waiting()
            motion.once = type
        }
        function onChanged() {
            if (motion.once && motion.waiting() !== motion.next)
                motion.once = ""
        }
    }

    // The cup: nine sips in a short break. How many are due follows from the time that is left, so nothing is counted.
    // A sip starts 2 seconds early, so the last one is over when the break is.
    readonly property int due: {
        if (!timer || timer.type !== "short" || timer.state === "ready")
            return 0
        const all = timer.minutes * 60
        return Math.max(0, Math.min(9, Math.floor((timer.share * all + 2) * 9 / all + 1e-9)))
    }
    property int level: 0              // sips taken
    property int lift: 0               // how far the cup is raised now
    onDueChanged: active === "steam" && due === level + 1 ? sip.restart() : settle()
    Component.onCompleted: settle()
    function settle() {
        sip.stop()
        lift = 0
        level = due
    }
    SequentialAnimation {
        id: sip
        PropertyAction { target: motion; property: "lift"; value: 2 }
        PauseAnimation { duration: 150 }
        PropertyAction { target: motion; property: "lift"; value: 5 }
        PauseAnimation { duration: 900 }
        PropertyAction { target: motion; property: "lift"; value: 2 }
        PauseAnimation { duration: 150 }
        ScriptAction { script: { motion.level = motion.due; motion.lift = 0 } }
    }

    visible: false

    Timer {
        interval: motion.active ? motion.loops[motion.active][0] : 1000
        repeat: true
        running: motion.active !== ""
        onTriggered: {
            const [, pictures, round] = motion.loops[motion.active]
            if (motion.once && motion.count + 1 >= round)
                motion.once = ""
            else
                motion.count = (motion.count + 1) % pictures
        }
    }
}

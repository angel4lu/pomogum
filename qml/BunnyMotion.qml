import QtQuick

// Counts the pictures of the loop that the bunny shows. The drawing itself is in BunnyArt.
Item {
    id: motion
    property var timer: null
    property bool allowed: false       // the bunny is seen and may move
    property string loop: !timer || timer.state !== "running" ? "" : timer.type === "short" ? "steam"
        : timer.type === "long" ? "snore" : ""   // "" for none

    readonly property var loops: ({
        // pace in ms, and how many pictures
        steam: [400, 10],
        snore: [600, 10]
    })
    readonly property string active: allowed ? loop : ""
    readonly property int step: active ? count : -1
    property int count: 0
    onActiveChanged: {
        count = 0
        settle()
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
        onTriggered: motion.count = (motion.count + 1) % motion.loops[motion.active][1]
    }
}

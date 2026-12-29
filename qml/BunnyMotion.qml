import QtQuick

// Counts the pictures of the loop that the bunny shows. The drawing itself is in BunnyArt.
Item {
    id: motion
    property string loop: ""           // the loop that fits now, "" for none
    property bool allowed: false       // the bunny is seen and may move

    readonly property var loops: ({
        // pace in ms, and how many pictures
        steam: [400, 10]
    })
    readonly property string active: allowed ? loop : ""
    readonly property int step: active ? count : -1
    property int count: 0
    onActiveChanged: count = 0

    visible: false

    Timer {
        interval: motion.active ? motion.loops[motion.active][0] : 1000
        repeat: true
        running: motion.active !== ""
        onTriggered: motion.count = (motion.count + 1) % motion.loops[motion.active][1]
    }
}

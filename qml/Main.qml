import QtQuick
import Bunny
import Bunny.Controls

// The bunny and what is in its tummy. Places and sizes come from the approved design, in bunny pixels.
Item {
    id: main
    required property var desk
    required property var today
    required property var settings
    required property var timer

    readonly property int u: Style.cell
    property string panel: settings.listOpen ? "list" : ""   // "", "list" or "settings"
    property string ask: ""            // "", "skip", "reset", "over" (start over), "quit", or "end" while the gum flies
    property string before: ""         // where the settings go back to
    property bool sure: false          // "Skip without logging?"
    property bool later: false         // the log question waits while the list is used
    // what is asked right now; the log question comes from the timer, so it is back after a restart
    readonly property string asked: ask === "quit" || ask === "end" ? ask
        : timer.state === "asking" ? (sure ? "sure" : "log") : ask
    readonly property bool waits: later && panel === "list" && ["log", "sure"].includes(asked)
    readonly property string view: ["quit", "log", "sure"].includes(asked) && !waits ? asked : panel
    readonly property int raised: view === "settings" ? 24 : 0   // the settings start higher, where the timer is
    readonly property int offsetX: 6
    readonly property int offsetY: 14

    // How far the list may stretch the tummy: 2.5 times as tall as wide, or 95% of the free screen height.
    readonly property int room: Math.max(34, Math.min(152, Math.floor(desk.freeCells * .95) - 130))

    property real stretch: 0
    property string shown: ""          // stays until the tummy has closed

    width: 118 * u
    height: (124 + Math.round(stretch)) * u
    focus: true

    Binding { target: Style; property: "cell"; value: main.desk.cell }
    Binding { target: Style; property: "dark"; value: main.desk.dark }
    Binding { target: Style; property: "showFocus"; value: main.desk.byKeyboard }

    function open(what: string) {
        if (what === "settings")
            before = panel
        panel = panel === what ? "" : what
    }
    // The list button. From the log question it always opens the list, also if that was open before the question came.
    function toggleList() {
        if (view === "log" || view === "sure") {
            later = true
            panel = "list"
            sure = false
        } else if (panel === "settings") {
            leaveSettings()
        } else {
            open("list")
        }
    }
    function leaveSettings() {
        panel = before
        gear.forceActiveFocus()
    }
    function askQuit() {
        if (ask === "quit" || ask === "end")
            return
        content.item?.keepTyped?.()
        today.saveNow()
        ask = "quit"
    }
    function stay() {
        ask = ""
        if (panel !== "settings")
            quit.forceActiveFocus()
    }
    function reallyQuit() {
        if (today.saveNow() || quitSeen) {
            timer.reset()
            return desk.quitApp()
        }
        quitSeen = true      // the text now says that something can't be saved: let the user read it first
    }
    property bool quitSeen: false

    Component.onCompleted: viewChanged()
    onViewChanged: {
        content.item?.keepTyped?.()      // what replaces the list may come while the user is typing
        if (panel !== "settings")
            settings.listOpen = panel === "list"
        if (view)
            shown = view
        quitSeen = view === "quit" && today.logState !== "connected"
        content.contentY = 0
        moving = desk.visible
        Qt.callLater(refit)
        if (view === asked)
            Qt.callLater(() => content.item?.begin?.())
    }

    // The tummy fits its content, in whole bunny pixels.
    function wanted(): int {
        if (!view || !content.item)
            return 0
        const tall = view === "settings" ? content.item.height : Math.min(content.item.height, room * u)
        return Math.max(0, Math.ceil(tall / u) + 6 - raised)
    }
    // The new content is measured first, that's why this waits for Qt.callLater.
    property bool moving: false
    function refit() {
        if (rescaled.running)
            return
        fit(moving || grow.running)
        moving = false
    }
    function fit(moving: bool) {
        const to = wanted()
        grow.stop()
        desk.makeRoom(Math.max(Math.round(stretch), to))
        if (moving && !desk.reducedMotion && to !== stretch) {
            grow.duration = to > stretch ? 260 : 180
            grow.to = to
            grow.start()
        } else {
            stretch = to
            settled()
        }
    }
    function settled() {
        desk.makeRoom(Math.round(stretch))
        if (!view)
            shown = ""
    }
    NumberAnimation {
        id: grow
        target: main
        property: "stretch"
        easing.type: Easing.OutQuart
        onFinished: main.settled()
    }
    onRoomChanged: Qt.callLater(refit)
    // After a change of size, the content needs a moment before it can be measured. The tummy keeps its height until then.
    onUChanged: stretch > 0 ? rescaled.restart() : Qt.callLater(refit)
    Timer { id: rescaled; interval: 60; onTriggered: main.refit() }

    Connections {
        target: main.desk
        function onQuitAsked() { main.askQuit() }
        function onFileChosen(file) { main.today.chooseLog(file) }
    }
    Connections {
        target: main.today
        function onLogChanged() {
            const lost = ["missing", "unreadable"].includes(main.today.logState)
            if (lost && !main.view)
                main.panel = "list"
        }
    }

    Keys.onEscapePressed: event => {
        if (ask === "quit")
            stay()
        else if (view === "log" || view === "sure")
            sure = !sure
        else if (["skip", "reset", "over"].includes(ask))
            answer(false)
        else if (panel === "settings")
            leaveSettings()
        else if (!content.item?.stopEdit?.())
            event.accepted = false
    }

    // The bunny can be dragged by any part that isn't being typed in.
    DragHandler {
        target: null
        onActiveChanged: if (active) main.desk.startMove()
    }

    BunnyMotion {
        id: motion
        objectName: "motion"
        timer: main.timer
        allowed: main.desk.seen && !main.desk.reducedMotion
        popping: main.ask === "end"
    }
    BunnyPicture {
        id: bunny
        cell: main.u
        stretch: Math.round(main.stretch)
        dark: Style.dark
        glasses: main.view === "settings"

        readonly property bool blowing: main.timer.type === "focus" && ["running", "paused"].includes(main.timer.state)
        readonly property int steps: main.desk.reducedMotion ? 10 : 100
        mood: main.ask === "end" || main.timer.gum ? BunnyPicture.Popped
            : motion.ending === "short" ? BunnyPicture.Sipped : motion.ending === "long" ? BunnyPicture.Drowsy
            : main.timer.type === "short" ? BunnyPicture.Tea : main.timer.type === "long" ? BunnyPicture.Nap
            : blowing ? BunnyPicture.Bubble : BunnyPicture.Plain
        share: blowing ? Math.floor(main.timer.share * steps + 1e-9) / steps : 0
        readonly property bool ending: blowing && main.timer.left <= 10
        lastSeconds: ending
        shiver: shivering.running ? shivering.side : 0
        burst: 1
        step: motion.step
        level: motion.level
        lift: motion.lift

        Timer {
            id: shivering
            property int side: 1
            interval: 90
            repeat: true
            running: bunny.ending && main.timer.state === "running" && !main.desk.reducedMotion
            onTriggered: side = -side
        }
        Timer {
            id: flying
            property int frame: 0
            interval: 60
            repeat: true
            onTriggered: {
                frame++
                bunny.burst = Math.min(1, frame / 12)
                if (frame <= 12)
                    return
                stop()
                if (main.ask === "end")
                    main.ask = ""
            }
        }
    }
    function pop() {
        ask = "end"
        flying.frame = 0
        bunny.burst = 0
        flying.start()
    }
    // Skip and Reset: a focus session that has started asks first, and so does starting the cycle over
    function leaveSession(what: string) {
        const waiting = timer.state === "ready"
        ask = waiting && what === "reset" ? "over" : what
        if (waiting ? ask === "over" : timer.type === "focus")
            timerPanel.focusMain()
        else
            answer(true)
    }
    function answer(yes: bool) {
        const what = ask
        ask = ""
        if (yes && what === "skip")
            timer.skip()
        else if (yes && what === "reset")
            timer.reset()
        else if (yes && what === "over")
            timer.startOver()
        timerPanel.focusMain()
    }
    Connections {
        target: main.timer
        function onEnded(type, late) {
            main.ask = ""          // whatever was asked, the session is over
            if (type === "focus" && !late && !main.desk.reducedMotion)
                main.pop()
        }
        function onChanged() {
            if (main.timer.state !== "asking")
                main.later = false     // the next question comes by itself again
        }
        function onStarted() {
            if (main.ask === "over")   // started from the panel menu
                main.ask = ""
        }
    }

    function log(yes: bool) {
        timer.answer(yes)
        sure = false
        // a missing file is told now, the question was in its place
        if (!panel && ["missing", "unreadable"].includes(today.logState))
            panel = "list"
        timerPanel.focusMain()
    }

    // Skip and Reset are written on the feet
    component Foot: PixelButton {
        bare: true
        width: 22 * main.u
        height: Style.px(44)
        y: (main.offsetY + 102 + Math.round(main.stretch)) * main.u - height / 2
        visible: main.view !== "settings"
        enabled: !main.asked
        onDoubleClicked: {}      // a double click is one click, it must not skip two sessions
        underlined: hovered
    }
    Foot {
        x: (main.offsetX + 36 - 11) * main.u
        text: "Skip"
        onClicked: main.leaveSession("skip")
    }
    Foot {
        x: (main.offsetX + 64 - 11) * main.u
        text: "Reset"
        enabled: !main.asked && (main.timer.state !== "ready" || main.timer.focusDone > 0)
        onClicked: main.leaveSession("reset")
    }

    TimerPanel {
        id: timerPanel
        x: (main.offsetX + 26) * main.u
        y: (main.offsetY + 56) * main.u
        z: 1
        width: 48 * main.u
        height: 38 * main.u
        visible: main.view !== "settings"
        timer: main.timer
        ask: main.asked
        waits: main.waits
        onAnswer: main.later = false
        onKeepGoing: main.answer(false)
        onConfirmed: main.answer(true)
    }
    PixelText {
        x: (main.offsetX + 26) * main.u
        y: (main.offsetY + 61) * main.u
        width: 48 * main.u
        height: 8 * main.u
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        visible: main.view === "settings"
        heading: true
        text: "Settings"
    }

    PixelButton {
        id: gear
        objectName: "gear"
        x: (main.offsetX + 16) * main.u
        y: (main.offsetY + (main.view === "settings" ? 61 : 72)) * main.u
        go: main.view === "settings"
        dot: main.u
        pixelIcon: "gear"
        text: main.view === "settings" ? "Close settings" : "Settings"
        enabled: !main.asked
        onClicked: main.panel === "settings" ? main.leaveSettings() : main.open("settings")
    }
    PixelButton {
        id: quit
        objectName: "quit"
        x: (main.offsetX + 76) * main.u
        y: (main.offsetY + 61) * main.u
        visible: main.view !== "settings"
        enabled: main.ask !== "end"
        backgroundHover: Style.red
        background0: main.ask === "quit" ? Style.red : Style.fur
        ink: hovered || main.ask === "quit" ? "#ffffff" : Style.ink
        pixelIcon: "x"
        text: "Quit"
        onClicked: main.ask === "quit" ? main.stay() : main.askQuit()
    }
    PixelButton {
        id: more
        objectName: "more"
        x: (main.offsetX + 76) * main.u
        y: (main.offsetY + (main.view === "settings" ? 61 : 72)) * main.u
        background0: main.view === "list" ? Style.tint : Style.fur
        pixelIcon: main.view === "settings" ? "back" : main.view === "list" ? "minus" : "plus"
        text: main.view === "settings" ? "Back" : main.view === "list" ? "Hide tasks" : "Show tasks"
        enabled: !["quit", "end"].includes(main.asked)
        onClicked: main.toggleList()
    }

    // how many of today's tasks are done, while the list is closed; the open list has its own count
    Rectangle {
        objectName: "tasksDone"
        readonly property var day: main.today.day
        readonly property bool all: day.doneCount === day.taskCount
        anchors.horizontalCenter: more.horizontalCenter
        y: (main.offsetY + 81) * main.u
        width: done.implicitWidth + 2 * main.u
        height: 5 * main.u
        visible: main.view === "" && day.taskCount > 0
        color: all ? Style.pink : "transparent"
        PixelText {
            id: done
            anchors.centerIn: parent
            color: parent.all ? Style.pinkInk : Style.ink
            text: parent.day.doneCount + "/" + parent.day.taskCount
            Accessible.name: parent.day.doneCount + " of " + parent.day.taskCount + " tasks done"
        }
    }

    Flickable {
        id: content
        objectName: "content"
        readonly property Item item: loader.item
        x: (main.offsetX + 16) * main.u
        y: (main.offsetY + (main.shown === "settings" ? 73 : 97)) * main.u
        width: 68 * main.u
        height: Math.max(0, Math.round(main.stretch) - 6 + (main.shown === "settings" ? 24 : 0)) * main.u
        visible: height > 0 && main.shown !== ""
        enabled: main.view !== ""
        contentWidth: width
        contentHeight: loader.height
        interactive: false             // dragging moves the bunny; the wheel and the bar scroll
        clip: true

        readonly property real last: Math.max(0, contentHeight - height)
        onLastChanged: {
            if (contentY > last)
                contentY = last
            const item = main.Window.activeFocusItem
            if (item && main.shown === "list")
                Qt.callLater(() => content.reveal(item))      // the line being typed in stays in sight
        }

        function reveal(item: Item) {
            for (let p = item; p; p = p.parent)
                if (p === loader) {
                    const y = item.mapToItem(loader, 0, 0).y
                    if (y < contentY)
                        contentY = Math.max(0, y - Style.px(8))
                    else if (y + item.height > contentY + height)
                        contentY = Math.min(last, y + item.height - height + Style.px(50))
                    return
                }
        }
        Loader {
            id: loader
            width: content.width
            sourceComponent: ({list: listView, settings: settingsView, quit: quitView, log: logView, sure: sureView})[main.shown] ?? null
            onHeightChanged: Qt.callLater(main.refit)
        }
    }
    // keep whatever has the keyboard in sight
    Connections {
        target: main.Window.window
        function onActiveFocusItemChanged() {
            const item = main.Window.activeFocusItem
            if (item && main.shown === "list")
                Qt.callLater(() => content.reveal(item))
        }
    }
    WheelHandler {
        enabled: main.shown === "list" && content.last > 0
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => {
            const by = event.pixelDelta.y || event.angleDelta.y / 120 * Style.px(96)
            content.contentY = Math.max(0, Math.min(content.last, content.contentY - by))
        }
    }
    PixelScrollBar {
        objectName: "scrollBar"
        // not while the tummy is still growing to its full height
        visible: main.view === "list" && content.contentHeight > main.room * main.u && content.last > 0
        x: content.x + content.width + Style.px(6)
        y: content.y
        height: content.height
        size: content.height / Math.max(1, content.contentHeight)
        position: content.contentY / Math.max(1, content.contentHeight)
        onPositionChanged: if (pressed) content.contentY = position * content.contentHeight
    }

    Component {
        id: listView
        TaskList {
            day: main.today.day
            onDismissed: main.forceActiveFocus()     // so that the keys still arrive somewhere
            notice: ["missing", "unreadable"].includes(main.today.logState) ? noticeView : null
        }
    }
    Component {
        id: noticeView
        Notice {
            today: main.today
            onRetry: main.today.saveNow()
            onChoose: main.desk.chooseFile()
        }
    }
    Component {
        id: settingsView
        SettingsPanel {
            desk: main.desk
            today: main.today
            settings: main.settings
            onChooseFile: main.desk.chooseFile()
        }
    }
    Component {
        id: logView
        LogQuestion {
            timer: main.timer
            onLogIt: main.log(true)
            onSkipIt: main.sure = true
        }
    }
    Component {
        id: sureView
        SkipQuestion {
            onBack: main.sure = false
            onSkipIt: main.log(false)
        }
    }
    Component {
        id: quitView
        QuitQuestion {
            today: main.today
            timer: main.timer
            onStay: main.stay()
            onQuit: main.reallyQuit()
        }
    }
}

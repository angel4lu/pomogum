import QtQuick
import Bunny
import Bunny.Controls

// The bunny and what is in its tummy. Places and sizes come from the approved design, in bunny pixels.
Item {
    id: main
    required property var desk
    required property var today
    required property var settings

    readonly property int u: Style.cell
    property string panel: settings.listOpen ? "list" : ""   // "", "list" or "settings"
    property string ask: ""            // "" or "quit"
    property string before: ""         // where the settings go back to
    readonly property string view: ask || panel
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
    Binding { target: Style; property: "showFocus"; value: main.desk.byKeyboard }

    function open(what: string) {
        if (what === "settings")
            before = panel
        panel = panel === what ? "" : what
    }
    function leaveSettings() {
        panel = before
        gear.forceActiveFocus()
    }
    function askQuit() {
        if (ask)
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
        if (today.saveNow() || quitSeen)
            return desk.quitApp()
        quitSeen = true      // the text now says that something can't be saved: let the user read it first
    }
    property bool quitSeen: false

    Component.onCompleted: viewChanged()
    onViewChanged: {
        if (panel !== "settings")
            settings.listOpen = panel === "list"
        if (view)
            shown = view
        quitSeen = view === "quit" && today.logState !== "connected"
        content.contentY = 0
        moving = desk.visible
        Qt.callLater(refit)
        if (view === "quit")
            Qt.callLater(() => content.item.begin())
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
    onUChanged: Qt.callLater(refit)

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
        else if (panel === "settings")
            leaveSettings()
        else
            event.accepted = false
    }

    // The bunny can be dragged by any part that isn't being typed in.
    DragHandler {
        target: null
        onActiveChanged: if (active) main.desk.startMove()
    }

    BunnyPicture {
        id: bunny
        cell: main.u
        stretch: Math.round(main.stretch)
        dark: Style.dark
        glasses: main.view === "settings"
    }

    PixelText {
        x: (main.offsetX + 26) * main.u
        width: 48 * main.u
        y: (main.offsetY + 80) * main.u - height / 2 + Style.px(2)
        horizontalAlignment: Text.AlignHCenter
        visible: main.ask === "quit"
        text: "Quit the app?"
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
        enabled: !main.ask
        onClicked: main.panel === "settings" ? main.leaveSettings() : main.open("settings")
    }
    PixelButton {
        id: quit
        objectName: "quit"
        x: (main.offsetX + 76) * main.u
        y: (main.offsetY + 61) * main.u
        visible: main.view !== "settings"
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
        enabled: !main.ask
        onClicked: main.panel === "settings" ? main.leaveSettings() : main.open("list")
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
        onLastChanged: if (contentY > last) contentY = last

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
            sourceComponent: main.shown === "list" ? listView : main.shown === "settings" ? settingsView : main.shown === "quit" ? quitView : null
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
        visible: main.view === "list" && content.last > 0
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
            today: main.today
            settings: main.settings
            onChooseFile: main.desk.chooseFile()
        }
    }
    Component {
        id: quitView
        QuitQuestion {
            today: main.today
            onStay: main.stay()
            onQuit: main.reallyQuit()
        }
    }
}

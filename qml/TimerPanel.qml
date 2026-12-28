import QtQuick
import Bunny.Controls

// The clock, the session's name and the buttons on the bunny's tummy, with the questions that take their place.
Item {
    id: panel
    required property var timer
    property string ask: ""            // "", "skip", "reset", "over", "quit", "end", "log" or "sure"
    property bool waits: false         // the log question waits while the list is used
    signal answer()
    signal keepGoing()
    signal confirmed()

    readonly property bool ready: timer.state === "ready"
    readonly property bool quiet: ready && !ask     // nothing runs and nothing is asked

    function focusMain() { main.forceActiveFocus() }
    // what Start, Pause and Resume do
    function go() {
        clock.close(true)
        if (timer.state === "running")
            timer.pause()
        else
            timer.start()
    }

    Column {
        anchors.centerIn: parent
        width: parent.width
        spacing: Style.px(5)

        Item {
            id: clock
            objectName: "clock"
            property bool editing: false
            readonly property int remaining: panel.ask === "end" ? 0 : panel.timer.left
            readonly property string minutes: String(Math.floor(remaining / 60)).padStart(2, "0")
            readonly property string seconds: String(remaining % 60).padStart(2, "0")
            readonly property int digit: Style.px(40 * .68)

            anchors.horizontalCenter: parent.horizontalCenter
            width: digits.width
            height: Style.px(40)
            Accessible.role: Accessible.StaticText
            Accessible.name: `${minutes}:${seconds} left`

            function edit() {
                editing = true
                field.text = panel.timer.minutes
                field.forceActiveFocus()
                field.selectAll()
            }
            function close(save: bool) {
                if (!editing)
                    return
                const back = field.activeFocus
                editing = false
                if (save && Number(field.text) > 0)
                    panel.timer.minutes = Number(field.text)
                if (back)
                    change.forceActiveFocus()
            }

            component Digit: Text {
                width: clock.digit
                height: clock.height
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.family: Style.digits
                font.pixelSize: Style.px(40)
                renderType: Text.NativeRendering
                color: Style.ink
                Accessible.ignored: true
            }

            Row {
                id: digits
                Item {
                    width: clock.digit * 2
                    height: clock.height
                    Digit { text: clock.minutes[0]; visible: !clock.editing }
                    Digit { x: clock.digit; text: clock.minutes[1]; visible: !clock.editing }
                    PixelField {
                        id: field
                        objectName: "minutesField"
                        anchors.fill: parent
                        visible: clock.editing
                        leftPadding: 0
                        rightPadding: 0
                        horizontalAlignment: TextInput.AlignHCenter
                        font.family: Style.digits
                        font.pixelSize: Style.px(40)
                        maximumLength: 2
                        validator: IntValidator { bottom: 0; top: 99 }
                        background: Rectangle { color: Style.tint }
                        Accessible.name: `Minutes for this session, ${panel.timer.least} to ${panel.timer.most}`
                        Keys.onReturnPressed: clock.close(true)
                        Keys.onEnterPressed: clock.close(true)
                        Keys.onEscapePressed: clock.close(false)
                        onActiveFocusChanged: if (!activeFocus) clock.close(true)
                    }
                }
                Digit { text: ":"; width: Style.px(40 * .36) }
                Digit { text: clock.editing ? "0" : clock.seconds[0] }
                Digit { text: clock.editing ? "0" : clock.seconds[1] }
            }
            // before a session, the dotted line shows that the minutes can be changed
            Row {
                x: Style.px(40 * .08)
                y: clock.height + Math.round(Style.cell * .5) - Style.cell
                visible: panel.quiet && !clock.editing
                spacing: over.hovered ? 0 : Style.cell
                Repeater {
                    model: over.hovered ? 12 : 6
                    Rectangle { width: Style.cell; height: Style.cell; color: Style.ink }
                }
            }
            TextButton {
                id: change
                objectName: "changeMinutes"
                anchors.fill: parent
                implicitHeight: 0
                visible: panel.quiet && !clock.editing
                contentItem: null
                text: `${clock.minutes}:${clock.seconds}. Change the time for this session`
                onClicked: clock.edit()
                HoverHandler { id: over }
            }
        }

        PixelField {
            id: name
            objectName: "sessionName"
            visible: panel.quiet
            width: parent.width
            height: Style.px(30)
            leftPadding: Style.px(4)
            rightPadding: Style.px(4)
            horizontalAlignment: TextInput.AlignHCenter
            maximumLength: 80
            placeholderText: "Name this session"
            Accessible.name: "What are you working on?"
            background: Rectangle {
                color: Style.fur
                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: Style.cell; color: Style.ink }
                FocusRing { shown: name.activeFocus }
            }
            function reload() { if (text !== panel.timer.name) text = panel.timer.name }
            Component.onCompleted: reload()
            onVisibleChanged: reload()
            onTextEdited: panel.timer.name = text
            onActiveFocusChanged: activeFocus ? selectAll() : reload()
            Keys.onReturnPressed: { panel.go(); main.forceActiveFocus() }
            Keys.onEnterPressed: { panel.go(); main.forceActiveFocus() }
            Connections {
                target: panel.timer
                function onChanged() { if (!name.activeFocus) name.reload() }
            }
        }
        PixelText {
            objectName: "message"
            visible: !panel.quiet
            width: parent.width
            height: Style.px(25)
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            text: ({skip: "Skip this session?", reset: "Reset this session?", over: "Start over?", quit: "Quit the app?", end: "Time’s up!",
                    log: "Log this session?", sure: "Skip without logging?"})[panel.ask] ?? panel.timer.name
            Accessible.role: panel.ask ? Accessible.AlertMessage : Accessible.StaticText
            Accessible.name: text
        }

        PixelText {
            visible: !panel.waits && (panel.ask === "log" || panel.ask === "sure")
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            color: Style.mute
            text: panel.timer.typeName + ", " + panel.timer.span
        }

        Row {
            id: squares
            readonly property string words: `${panel.timer.focusDone} of 4 focus sessions done. After 4 comes a long break.`
            visible: !panel.ask
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Style.px(5)
            Accessible.role: Accessible.StaticText
            Accessible.name: words
            Repeater {
                model: 4
                Rectangle {
                    required property int index
                    width: Style.cell * 3
                    height: width
                    color: index < panel.timer.focusDone ? Style.ink : "transparent"
                    border.width: Style.cell
                    border.color: Style.ink
                }
            }
            HoverHandler { id: overSquares }
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Style.px(6)
            visible: panel.waits || !["quit", "end", "log", "sure"].includes(panel.ask)
            PixelButton {
                id: main
                objectName: "mainButton"
                readonly property bool asking: ["skip", "reset", "over"].includes(panel.ask)
                go: true
                width: asking ? implicitWidth : Math.max(implicitWidth, Style.px(104))
                text: panel.waits ? "Answer" : asking ? (panel.timer.state !== "running" ? "Go back" : "Keep going") : panel.ready ? "Start" : panel.timer.state === "paused" ? "Resume" : "Pause"
                onClicked: panel.waits ? panel.answer() : asking ? panel.keepGoing() : panel.go()
            }
            PixelButton {
                visible: main.asking
                text: panel.ask === "skip" ? "Skip" : "Reset"
                onClicked: panel.confirmed()
            }
        }
    }

    // what the squares mean
    Rectangle {
        id: explanation
        visible: waited && !panel.ask
        property bool waited: false
        Timer { interval: 400; running: overSquares.hovered; onTriggered: explanation.waited = true }
        Connections { target: overSquares; function onHoveredChanged() { if (!overSquares.hovered) explanation.waited = false } }
        width: parent.width
        height: explained.implicitHeight + Style.px(12)
        y: parent.height - height - Style.px(66)
        color: Style.fur
        border.width: Style.cell
        border.color: Style.ink
        PixelText {
            id: explained
            anchors.centerIn: parent
            width: parent.width - Style.px(14)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            lineHeight: 1.05
            text: squares.words
        }
    }
}

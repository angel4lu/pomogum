import QtQuick
import Bunny.Controls

// The settings are always shown whole; they never scroll.
Column {
    id: panel
    required property var desk
    required property var today
    required property var settings
    signal chooseFile()

    function begin() { }

    Accessible.role: Accessible.Pane
    Accessible.name: "Settings"

    component Hint: PixelText {
        width: parent.width
        wrapMode: Text.Wrap
        lineHeight: 1.1
        topPadding: Style.px(4)
        color: Style.mute
    }

    // every line: its name on the left, its control on the right
    component Line: Item {
        id: line
        required property string label
        default property alias control: place.data
        width: parent.width
        height: Style.px(36)
        PixelText { anchors.verticalCenter: parent.verticalCenter; text: line.label }
        Item {
            id: place
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: childrenRect.width
            height: childrenRect.height
        }
    }
    component Switch: Line {
        id: turn
        required property bool on
        signal picked()
        MouseArea {
            parent: turn
            anchors.fill: parent
            z: -1
            cursorShape: Qt.PointingHandCursor
            onClicked: box.click()
        }
        PixelCheck {
            id: box
            text: turn.label
            checked: turn.on
            onClicked: {
                turn.picked()
                checked = Qt.binding(() => turn.on)
            }
        }
    }

    Section {
        first: true
        title: "Log"

        Switch {
            label: "Keep a log"
            on: panel.settings.logOn
            onPicked: panel.today.keepLog(!panel.settings.logOn)
        }
        Item {
            visible: panel.settings.logOn
            width: parent.width
            height: Style.px(46)
            Column {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - choose.width - Style.px(10)
                PixelText { text: "Log file"; height: Style.px(23) }
                PixelText {
                    width: parent.width
                    elide: Text.ElideMiddle
                    color: Style.mute
                    text: panel.today.logName || "None yet"
                }
            }
            PixelButton {
                id: choose
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                go: !panel.today.logName
                text: panel.today.logName ? "Change" : "Choose"
                onClicked: panel.chooseFile()
            }
        }
        Hint {
            text: !panel.settings.logOn ? "Off: tasks and sessions aren’t saved."
                : panel.today.logName ? "Saves your tasks and sessions." : "Any text or Markdown file works."
        }
    }

    Section {
        title: "Look and sound"

        Line {
            label: "Theme"
            PixelChoice {
                label: "Theme"
                options: [["system", "System"], ["light", "Light"], ["dark", "Dark"]]
                value: panel.settings.look
                onPicked: value => panel.settings.look = value
            }
        }
        Line {
            label: "Size"
            Row {
                spacing: Style.px(4)
                // at the last size, the focus goes to the other button
                function step(by: int, from: Item, other: Item) {
                    const focused = from.activeFocus
                    panel.desk.stepSize(by)
                    if (focused && !from.enabled)
                        other.forceActiveFocus()
                }
                PixelButton {
                    id: smaller
                    pixelIcon: "minus"
                    text: "Smaller"
                    enabled: panel.desk.canShrink
                    onClicked: parent.step(-1, smaller, larger)
                }
                Rectangle {
                    width: Style.px(44)
                    height: Style.px(32)
                    color: Style.fur
                    border.width: Style.cell
                    border.color: Style.ink
                    PixelText {
                        objectName: "size"
                        anchors.centerIn: parent
                        font.pixelSize: Style.px(18)
                        text: panel.desk.percent + "%"
                        Accessible.name: "Size: " + text
                    }
                }
                PixelButton {
                    id: larger
                    pixelIcon: "plus"
                    text: "Larger"
                    enabled: panel.desk.canGrow
                    onClicked: parent.step(1, larger, smaller)
                }
            }
        }
        Switch {
            label: "Sounds"
            on: panel.settings.sounds
            onPicked: panel.settings.sounds = !panel.settings.sounds
        }
        Switch {
            label: "Tick every second"
            on: panel.settings.tick
            enabled: panel.settings.sounds
            opacity: enabled ? 1 : .5
            onPicked: panel.settings.tick = !panel.settings.tick
        }
    }

    component Minutes: Line {
        id: row
        required property string type
        Stepper {
            label: row.label
            value: panel.settings[row.type + "Minutes"]
            least: panel.settings.least(row.type)
            most: panel.settings.most(row.type)
            onPicked: value => panel.settings.setMinutes(row.type, value)
        }
    }
    Section {
        title: "Default times"
        Minutes { type: "focus"; label: "Focus" }
        Minutes { type: "short"; label: "Short break" }
        Minutes { type: "long"; label: "Long break" }
        Line {
            label: "Day starts at"
            PixelField {
                objectName: "dayStart"
                width: Style.px(116)
                height: Style.px(32)
                horizontalAlignment: TextInput.AlignHCenter
                Accessible.name: "Day starts at"
                text: panel.settings.dayStart
                onEditingFinished: {
                    panel.settings.dayStart = text
                    text = Qt.binding(() => panel.settings.dayStart)
                }
            }
        }
    }
}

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

    // a box with its words beside it
    component Choice: Item {
        id: choice
        required property string label
        required property bool on
        property int role: Accessible.CheckBox
        signal picked()
        width: words.x + words.width
        height: Style.px(32)
        PixelCheck {
            id: pick
            anchors.verticalCenter: parent.verticalCenter
            text: choice.label
            Accessible.role: choice.role
            checked: choice.on
            onClicked: {
                choice.picked()
                checked = Qt.binding(() => choice.on)
            }
        }
        PixelText {
            id: words
            anchors.left: pick.right
            anchors.leftMargin: Style.px(6)
            anchors.verticalCenter: parent.verticalCenter
            text: choice.label
        }
        MouseArea { anchors.fill: words; cursorShape: Qt.PointingHandCursor; onClicked: pick.click() }
    }

    Section {
        first: true
        title: "Log"

        Item {
            width: parent.width
            height: Style.px(36)
            PixelText { anchors.verticalCenter: parent.verticalCenter; text: "Keep a log" }
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: keep.click() }
            PixelCheck {
                id: keep
                objectName: "keepLog"
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: "Keep a log"
                checked: panel.settings.logOn
                onClicked: {
                    panel.today.keepLog(!panel.settings.logOn)
                    checked = Qt.binding(() => panel.settings.logOn)
                }
            }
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
        id: look
        title: "Look and sound"
        endSpace: 14
        // the three choices fill the width; the sounds stand in the same columns
        readonly property int gap: Math.floor((width - choices.words) / 2 / Style.cell) * Style.cell

        Row {
            id: choices
            readonly property int words: children.reduce((sum, choice) => sum + choice.width, 0)
            spacing: look.gap
            Repeater {
                model: [["system", "System"], ["light", "Light"], ["dark", "Dark"]]
                Choice {
                    required property var modelData
                    label: modelData[1]
                    on: panel.settings.look === modelData[0]
                    role: Accessible.RadioButton
                    onPicked: panel.settings.look = modelData[0]
                }
            }
        }
        Item {
            width: parent.width
            height: Style.px(36)
            PixelText { anchors.verticalCenter: parent.verticalCenter; text: "Size" }
            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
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
        Row {
            spacing: look.gap
            Choice {
                label: "Sounds"
                on: panel.settings.sounds
                onPicked: panel.settings.sounds = !panel.settings.sounds
            }
            Choice {
                label: "Tick"
                on: panel.settings.tick
                enabled: panel.settings.sounds
                opacity: enabled ? 1 : .5
                onPicked: panel.settings.tick = !panel.settings.tick
            }
        }
    }

    component Minutes: Item {
        id: row
        required property string type
        required property string label
        width: parent.width
        height: Style.px(36)
        PixelText { anchors.verticalCenter: parent.verticalCenter; text: row.label }
        Stepper {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            label: row.label
            value: panel.settings[row.type + "Minutes"]
            least: panel.settings.least(row.type)
            most: panel.settings.most(row.type)
            onPicked: value => panel.settings.setMinutes(row.type, value)
        }
    }
    Section {
        title: "Default minutes"
        endSpace: 14
        Minutes { type: "focus"; label: "Focus" }
        Minutes { type: "short"; label: "Short break" }
        Minutes { type: "long"; label: "Long break" }
    }

    Section {
        title: "Day"
        endSpace: 14
        Item {
            width: parent.width
            height: Style.px(36)
            PixelText { anchors.verticalCenter: parent.verticalCenter; text: "Starts at" }
            PixelField {
                objectName: "dayStart"
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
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

import QtQuick
import Bunny.Controls

// The settings are always shown whole; they never scroll.
Column {
    id: panel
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
        Minutes { type: "focus"; label: "Focus" }
        Minutes { type: "short"; label: "Short break" }
        Minutes { type: "long"; label: "Long break" }
    }

    Section {
        title: "Day"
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

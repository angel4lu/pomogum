import QtQuick
import Bunny.Controls

// Asked before the app closes. It says what would be lost.
Column {
    id: question
    required property var today
    required property var timer
    signal stay()
    signal quit()

    readonly property int tasks: today.day.taskCount
    readonly property string tasksText: {
        const some = tasks === 1 ? "task" : tasks + " tasks"
        if (!tasks && !(today.logState !== "off" && today.hasUnsaved()))
            return ""
        switch (today.logState) {
        case "connected": return "Your tasks are saved."
        case "missing": return "Your log file is missing, so today’s changes will be lost."
        case "unreadable": return "Your log file can’t be read, so today’s changes will be lost."
        default: return `Your log is off, so today’s ${some} will be lost.`
        }
    }
    readonly property string sessionText: timer.state === "ready" ? ""
        : timer.state === "asking" ? "The log question will wait for you."
        : timer.type === "focus" ? "This session will stop and won’t be logged." : "This break will stop."
    readonly property var lines: {
        const some = [sessionText, tasksText].filter(Boolean)
        return some.length ? some : ["Nothing will be lost."]
    }
    function begin() { stayButton.forceActiveFocus() }

    Accessible.role: Accessible.Dialog
    Accessible.name: "Quit the app? " + lines.join(" ")

    Repeater {
        model: question.lines
        PixelText {
            required property string modelData
            width: question.width
            bottomPadding: Style.px(10)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            lineHeight: 1.1
            color: Style.mute
            text: modelData
        }
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: Style.px(6)
        PixelButton { id: stayButton; objectName: "stay"; go: true; text: "Stay"; onClicked: question.stay() }
        PixelButton { objectName: "quitNow"; danger: true; text: "Quit"; onClicked: question.quit() }
    }
    Item { width: 1; height: Style.px(14) }
}

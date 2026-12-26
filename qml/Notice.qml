import QtQuick
import Bunny.Controls

// Shown above the tasks when the log file can't be used.
Column {
    id: notice
    required property var today
    signal retry()
    signal choose()
    readonly property bool unreadable: today.logState === "unreadable"

    width: parent ? parent.width : 0
    spacing: Style.px(8)
    bottomPadding: Style.px(10)
    Accessible.role: Accessible.AlertMessage
    Accessible.name: title.text + ". " + words.text

    PixelText {
        id: title
        width: parent.width
        heading: true
        wrapMode: Text.Wrap
        text: notice.unreadable ? "Can’t read today’s part" : "Can’t find your log file"
    }
    PixelText {
        id: words
        width: parent.width
        wrapMode: Text.Wrap
        lineHeight: 1.15
        text: notice.unreadable
            ? `Today’s part of “${notice.today.logName}” was changed by hand. Repair it or choose another file. Your tasks and sessions wait here.`
            : `“${notice.today.logName}” was moved, deleted or locked. Your tasks and sessions wait here and are saved when it’s back.`
    }
    Flow {
        width: parent.width
        spacing: Style.px(6)
        PixelButton { go: true; text: "Try again"; onClicked: notice.retry() }
        PixelButton { text: "Choose file"; onClicked: notice.choose() }
    }
}

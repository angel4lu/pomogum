import QtQuick
import Bunny.Controls

// "Skip without logging?", so that nothing is lost by accident.
Column {
    id: question
    signal back()
    signal skipIt()

    function begin() { backButton.forceActiveFocus() }

    Accessible.role: Accessible.Dialog
    Accessible.name: "Skip without logging? It won’t be added to your log file."

    PixelText {
        width: parent.width
        topPadding: Style.px(4)
        bottomPadding: Style.px(10)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        lineHeight: 1.1
        color: Style.mute
        text: "It won’t be added to your log file."
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: Style.px(6)
        PixelButton { id: backButton; go: true; text: "Go back"; onClicked: question.back() }
        PixelButton { text: "Skip it"; onClicked: question.skipIt() }
    }
    Item { width: 1; height: Style.px(14) }
}

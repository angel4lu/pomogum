import QtQuick
import QtQuick.Templates as T

// Words that can be clicked to edit them.
T.Button {
    id: button
    property bool heading: false
    property bool struck: false
    property int align: Text.AlignLeft

    implicitWidth: label.implicitWidth
    implicitHeight: Math.max(Style.px(32), label.implicitHeight)
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    Accessible.name: text
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    background: Item { FocusRing { shown: button.activeFocus && Style.showFocus } }
    contentItem: PixelText {
        id: label
        text: button.text
        heading: button.heading
        color: button.struck ? Style.mute : Style.ink
        font.strikeout: button.struck
        font.underline: button.hovered && !button.struck
        wrapMode: Text.Wrap
        lineHeight: 1.05
        horizontalAlignment: button.align
        verticalAlignment: Text.AlignVCenter
    }
}

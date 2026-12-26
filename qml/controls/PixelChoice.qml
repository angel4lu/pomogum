import QtQuick
import QtQuick.Templates as T

// One of a few choices, joined in a row. The chosen one is pink, with its words in soft bold.
Row {
    id: choice
    required property var options       // [[value, words], ...]
    required property var value
    property string label: ""
    signal picked(var value)

    spacing: -Style.cell                // neighbours share a border
    Accessible.role: Accessible.Grouping
    Accessible.name: label

    Repeater {
        model: choice.options
        T.RadioButton {
            id: option
            required property var modelData
            text: modelData[1]
            checked: choice.value === modelData[0]
            autoExclusive: false
            implicitWidth: Style.px(64)
            implicitHeight: Style.px(32)
            focusPolicy: Qt.StrongFocus
            hoverEnabled: true
            z: activeFocus ? 1 : 0
            Accessible.name: choice.label ? choice.label + ": " + text : text
            Accessible.onToggleAction: click()
            Accessible.onPressAction: click()
            Keys.onReturnPressed: click()
            Keys.onEnterPressed: click()
            onClicked: {
                choice.picked(modelData[0])
                checked = Qt.binding(() => choice.value === option.modelData[0])
            }
            HoverHandler { cursorShape: Qt.PointingHandCursor }

            background: Rectangle {
                color: option.checked ? Style.pink : option.hovered ? Style.tint : Style.fur
                border.width: Style.cell
                border.color: Style.ink
                FocusRing { shown: option.activeFocus && Style.showFocus; ring: option.checked ? Style.ringOnPink : Style.ring }
            }
            contentItem: PixelText {
                text: option.text
                heading: option.checked
                color: option.checked ? Style.pinkInk : Style.ink
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }
    }
}

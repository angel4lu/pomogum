import QtQuick
import QtQuick.Templates as T

// An empty line that is always ready: click it, type, Enter. Escape empties it and stops typing.
Item {
    id: line
    property alias text: field.text
    property string label: ""
    signal accepted(string text)
    signal dismissed()

    implicitHeight: Style.px(32)

    // the tick box to come: a square of dots, four on each side, with one in every corner
    Item {
        id: box
        width: Style.cell * 6
        height: width
        anchors.verticalCenter: parent.verticalCenter
        function at(i: int): int { return Math.round(i * Style.cell * 5 / 3) }
        Repeater {
            model: 16
            Rectangle {
                required property int index
                readonly property int column: index % 4
                readonly property int row: Math.floor(index / 4)
                visible: column % 3 === 0 || row % 3 === 0
                x: box.at(column)
                y: box.at(row)
                width: Style.cell
                height: Style.cell
                color: Style.mute
            }
        }
        TapHandler { onTapped: field.forceActiveFocus() }
        HoverHandler { cursorShape: Qt.IBeamCursor }
    }
    T.TextField {
        id: field
        objectName: "newLine"
        anchors.left: box.right
        anchors.leftMargin: Style.px(10)
        anchors.right: parent.right
        height: parent.height
        color: Style.ink
        placeholderText: line.label
        placeholderTextColor: "transparent"     // drawn below, in the same pixels as the other texts
        selectionColor: Style.pink
        selectedTextColor: Style.pinkInk
        font.family: Style.family
        font.pixelSize: Style.text
        renderType: Text.NativeRendering
        verticalAlignment: TextInput.AlignVCenter
        selectByMouse: true
        maximumLength: 300
        Accessible.name: line.label
        onAccepted: line.accepted(text)
        Keys.onEscapePressed: {
            clear()
            line.dismissed()
        }
        HoverHandler { cursorShape: Qt.IBeamCursor }

        PixelText {
            anchors.fill: parent
            verticalAlignment: Text.AlignVCenter
            visible: !field.text
            text: line.label
            color: Style.mute
            Accessible.ignored: true
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: Style.cell
            color: Style.ring
            visible: field.activeFocus
        }
    }
}

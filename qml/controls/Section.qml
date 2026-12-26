import QtQuick

// A titled part of the settings or the list: clear space at its end, then a line.
Column {
    id: section
    property string title: ""
    property bool first: false

    width: parent ? parent.width : 0
    Accessible.role: Accessible.Grouping
    Accessible.name: title

    Item { width: 1; height: Style.px(18); visible: !section.first }
    Rectangle { width: parent.width; height: Style.cell; color: Style.tint; visible: !section.first }
    Item { width: 1; height: Style.px(14); visible: !section.first }
    PixelText {
        visible: section.title
        heading: true
        text: section.title
        height: Style.px(30)
        verticalAlignment: Text.AlignTop
    }
}

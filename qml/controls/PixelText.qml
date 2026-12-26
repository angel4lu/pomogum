import QtQuick

Text {
    // the pixel font has no bold: the letters are drawn twice, a little apart, so they stay crisp
    property bool heading: false

    color: Style.ink
    font.family: Style.family
    font.pixelSize: heading ? Style.heading : Style.text
    font.letterSpacing: heading ? Style.cell * .375 : 0
    textFormat: Text.PlainText
    renderType: Text.NativeRendering

    Text {
        visible: parent.heading
        x: Math.max(1, Math.round(Style.cell * .375))
        width: parent.width
        height: parent.height
        text: parent.heading ? parent.text : ""
        color: parent.color
        font: parent.font
        elide: parent.elide
        wrapMode: parent.wrapMode
        lineHeight: parent.lineHeight
        horizontalAlignment: parent.horizontalAlignment
        verticalAlignment: parent.verticalAlignment
        textFormat: parent.textFormat
        renderType: parent.renderType
        Accessible.ignored: true
    }
}

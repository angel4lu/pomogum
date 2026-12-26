import QtQuick

// A number with − and + beside it.
Row {
    id: stepper
    required property string label
    required property int value
    required property int least
    required property int most
    signal picked(int value)

    spacing: Style.px(4)

    function pick(n: int) {
        n = Math.max(least, Math.min(most, n))
        const onLess = less.activeFocus, onMore = more.activeFocus
        if (n !== value)
            picked(n)
        // at the end of the range, the focus goes to the other button
        if (n === least && onLess)
            more.forceActiveFocus()
        else if (n === most && onMore)
            less.forceActiveFocus()
    }

    PixelButton {
        id: less
        pixelIcon: "minus"
        text: "Shorter " + stepper.label.toLowerCase()
        enabled: stepper.value > stepper.least
        autoRepeat: true
        onClicked: stepper.pick(stepper.value - 1)
    }
    PixelField {
        id: field
        width: Style.px(44)
        height: Style.px(32)
        leftPadding: 0
        rightPadding: 0
        horizontalAlignment: TextInput.AlignHCenter
        inputMethodHints: Qt.ImhDigitsOnly
        validator: IntValidator { bottom: 0; top: 999 }
        Accessible.name: stepper.label + " minutes"
        text: stepper.value
        onEditingFinished: {
            stepper.pick(Math.round(Number(text)) || stepper.value)
            text = Qt.binding(() => stepper.value)
        }
        Keys.onUpPressed: stepper.pick(stepper.value + 1)
        Keys.onDownPressed: stepper.pick(stepper.value - 1)
    }
    PixelButton {
        id: more
        pixelIcon: "plus"
        text: "Longer " + stepper.label.toLowerCase()
        enabled: stepper.value < stepper.most
        autoRepeat: true
        onClicked: stepper.pick(stepper.value + 1)
    }
}

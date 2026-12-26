import QtQuick

Item {
    id: icon
    required property string name
    property color color: Style.ink
    property int dot: Math.max(1, Math.round(Style.cell * .75))

    readonly property var shapes: ({
        back: "..#...#...#####.#.....#..",
        x: "#...#.#.#...#...#.#.#...#",
        plus: "..#....#..#####..#....#..",
        minus: "..........#####..........",
        up: ".......#...###.#####.....",
        down: ".....#####.###...#.......",
        right: ".#....##...###..##...#...",
        check: "....#...#.#.#...#........",
        gear: "#.#.#.###.##.##.###.#.#.#"
    })
    implicitWidth: dot * 5
    implicitHeight: dot * 5

    Repeater {
        model: 25
        Rectangle {
            required property int index
            visible: (icon.shapes[icon.name] || "")[index] === "#"
            x: index % 5 * icon.dot
            y: Math.floor(index / 5) * icon.dot
            width: icon.dot
            height: icon.dot
            color: icon.color
        }
    }
}

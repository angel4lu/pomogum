import QtQuick
import QtTest
import Bunny
import Bunny.Controls

// Story 4: the look and the size, and settings that are always shown whole.
Item {
    id: root
    width: 1300
    height: 3000

    QtObject {
        id: fakeDesk
        readonly property var sizes: [75, 100, 125, 150]
        property int most: 3                    // the largest size that fits
        property int step: 1
        property int cell: 4
        property int freeCells: 245             // just enough for the settings
        property bool byKeyboard: true
        property bool dark: bench.settings.look === "dark"
        readonly property int percent: sizes[step]
        readonly property bool canGrow: step < most
        readonly property bool canShrink: step > 0
        property bool reducedMotion: true
        property bool visible: true
        property int room: 0
        signal quitAsked()
        signal fileChosen(string file)
        function stepSize(by) { step += by; cell = 3 + step }
        function makeRoom(stretch) { room = stretch }
        function startMove() {}
        function chooseFile() {}
        function quitApp() {}
    }
    Component { id: app; Main { desk: fakeDesk; today: bench.today; settings: bench.settings; timer: bench.timer } }

    TestCase {
        name: "Settings"
        when: windowShown
        property var main

        function init() {
            bench.renew()
            fakeDesk.step = 1
            fakeDesk.most = 3
            fakeDesk.cell = 4
            main = app.createObject(root)
            main.forceActiveFocus()
            wait(0)
        }
        function cleanup() { main.destroy(); wait(0) }

        function focused(): string {
            const i = root.Window.activeFocusItem
            return !i ? "" : i.text || ""
        }
        function go(label) {
            for (let i = 0; i < 100 && focused() !== label; i++)
                keyClick(Qt.Key_Tab)
            compare(focused(), label)
        }
        function press(label) { go(label); keyClick(Qt.Key_Space); wait(1) }

        function test_neverScrolls_data() {
            const rows = []
            for (const cell of [3, 4, 5, 6, 7, 8, 9, 10, 12])
                for (const log of ["off", "no file", "on", "missing"])
                    rows.push({tag: cell + " " + log, cell: cell, log: log})
            return rows
        }
        function test_neverScrolls(row) {
            if (row.log !== "off")
                bench.settings.logOn = true
            if (row.log === "on" || row.log === "missing")
                bench.settings.logFile = bench.file
            if (row.log === "missing")
                bench.hide()
            fakeDesk.cell = row.cell
            press("Settings")
            wait(120)                           // a change of size is measured a little later
            const content = findChild(main, "content")
            verify(content.height > 0)
            verify(content.contentHeight <= content.height, content.contentHeight + " in " + content.height)
            verify(110 + fakeDesk.room <= 232, "height: " + (110 + fakeDesk.room))
        }
        function test_columnsLineUp_data() { return [3, 4, 5, 6, 7, 8, 9, 10, 12].map(cell => ({tag: cell, cell: cell})) }
        function test_columnsLineUp(row) {
            fakeDesk.cell = row.cell
            press("Settings")
            wait(120)
            const at = {}
            for (const name of ["System", "Light", "Dark", "Sounds", "Tick"]) {
                go(name)
                at[name] = root.Window.activeFocusItem.mapToItem(root, 0, 0).x
            }
            compare(at.Sounds, at.System)
            compare(at.Tick, at.Light)
            verify(Math.abs((at.Dark - at.Light) - (at.Light - at.System)) < 24 * row.cell / 4)
        }
        function test_sounds() {
            press("Settings")
            press("Tick")
            compare(bench.settings.tick, true)
            press("Sounds")
            compare(bench.settings.sounds, false)
            compare(bench.settings.tick, true)   // remembered for when the sounds are back
            keyClick(Qt.Key_Tab)
            verify(focused() !== "Tick")         // nothing to choose while everything is silent
            press("Sounds")
            press("Tick")
            compare(bench.settings.sounds, true)
            compare(bench.settings.tick, false)
        }
        function test_sizeKeepsTheFocus() {
            press("Settings")
            press("Larger")
            compare(findChild(main, "size").text, "125%")
            compare(Style.cell, 5)
            compare(focused(), "Larger")
            keyClick(Qt.Key_Space)
            compare(fakeDesk.percent, 150)
            compare(focused(), "Smaller")       // the largest: the focus goes to the other button
            for (let i = 0; i < 3; i++)
                keyClick(Qt.Key_Space)
            compare(fakeDesk.percent, 75)
            compare(focused(), "Larger")
        }
        function test_onlySizesThatFit() {
            fakeDesk.most = 1
            press("Settings")
            for (let i = 0; i < 60; i++) {
                keyClick(Qt.Key_Tab)
                verify(focused() !== "Larger")
            }
        }
        function test_look() {
            press("Settings")
            press("Dark")
            compare(bench.settings.look, "dark")
            verify(Style.dark)
            press("Dark")                       // choosing it again changes nothing
            compare(bench.settings.look, "dark")
            press("Light")
            verify(!Style.dark)
            press("System")
            compare(bench.settings.look, "system")
        }
    }
}

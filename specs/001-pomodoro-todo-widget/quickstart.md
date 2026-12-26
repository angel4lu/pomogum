# Quickstart: build it and check that it works

## Prepare (once)

```bash
sudo apt install qt6-base-dev qt6-declarative-dev libxcb1-dev \
  qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-controls \
  qml6-module-qtquick-templates qml6-module-qttest
```

CMake, Ninja and g++ are already installed on this computer.

## Build, test, run

```bash
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/pomodoro-bunny
```

Install for the current user (needed for shortcuts): `cmake --install build --prefix ~/.local`

For trying things quickly, `./build/pomodoro-bunny --test-profile /tmp/bunny --minutes-as-seconds` uses separate settings and makes a 25-minute session last 25 seconds. Never use it with your real log file.

## Checks

Use a copy of a file with your own notes in it as the log file.

### Story 1: tasks
1. With the log off, add some tasks, tick one, then press ×. It warns that the tasks will be lost. Press Stay.
2. Turn on "Keep a log" and choose the file. The tasks appear in it, and your notes are unchanged (`diff` with the original shows only the new section).
3. Quit and open again: same tasks, order and times.
4. Rename the file while the app runs: "Can't find your log file" appears. Add a task and rename it back: the task is saved.

### Story 2: timer
5. Start a focus session: the bubble grows, thins from about half, and the eyes widen near the end. It pops with one notification and one sound. The break is ready but not started.
6. Pause: it pauses at once. Skip and Reset ask first, with "Keep going" preselected, and the time keeps running.
7. Kill the app during a session (`pkill -9 pomodoro-bunny`) and open it: the remaining time is right. Repeat with the computer asleep.
8. Click the clock, set 40, start, then reset: the next focus session is back at the default.

### Story 3: log question
9. Log one session with a note and skip the next one. Only the first is in the file.
10. With the question open, try to start with the shortcut: it doesn't start. Quit and open again: the question and typed text are back.

### Story 4: presence
11. Repeat the five prototype checks: on top, see-through with clicks passing, dragging, fullscreen video, same position.
12. Open the settings at every offered size, with the log on and off: never a scroll bar.
13. Switch the system between light and dark; the bunny follows when set to System.
14. The panel icon shows the time; its menu shows and hides the bunny; both shortcuts work from another app. The shortcuts need the installed app (`cmake --install build --prefix ~/.local`); the first time, the desktop asks which keys to use.
15. Leave a session running for 25 minutes: less than 1% processor (`pidstat -p $(pgrep pomodoro-bunny) 60 25`), and it ends within 1 second of a clock.

### Look
16. Compare every view with [the approved design](../../docs/design/20-final-look-quit-button.html) and [the final list](../../docs/design/25-softer-bold.html) (option 3), side by side, in light and dark.

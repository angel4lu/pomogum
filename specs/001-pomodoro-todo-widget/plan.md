# Implementation Plan: Pomodoro & Daily To-Do Desktop Widget

**Branch**: `001-pomodoro-todo-widget` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/001-pomodoro-todo-widget/spec.md`

## Summary

A see-through, always-on-top desktop window in the shape of a pixel bunny, with a focus/break timer, today's tasks, and an optional log in a text file the user picks. It is one Qt 6 program: a small C++ core without any UI (timer, day, log file), a few classes that talk to the desktop, and a QML interface that follows the approved design. On Wayland desktops it runs through XWayland, because that is what lets it stay on top and remember its place. This was proven on the user's desktop with `prototype/window_test.py`.

## Technical Context

**Language/Version**: C++20 and QML, Qt 6.8 or newer (developed on 6.10.2, from Ubuntu 26.04's own packages)

**Primary Dependencies**: Qt 6 only: Core, Gui, Widgets (panel icon and its menu), DBus, Quick, Test. No other libraries. Fonts VT323 and Silkscreen are bundled with their licences.

**Storage**: The user's own log file (optional, see [contracts/log-file.md](contracts/log-file.md)). Settings and timer state in two small files in the standard config and state folders ([data-model.md](data-model.md)).

**Testing**: Qt Test for the core and desktop classes, Qt Quick Test for the interface, both run with `ctest`. Window behaviour is checked in a separate, invisible GNOME session.

**Target Platform**: Linux with GNOME or KDE Plasma, on Wayland (through XWayland) or X11. GNOME needs an app-indicator extension for the panel timer; Ubuntu includes one.

**Project Type**: Desktop app

**Performance Goals**: Less than 1% of one processor while a timer runs or the widget is idle (SC-008); timer within 1 second of real time (SC-004, SC-005)

**Constraints**: Works offline; every change saved within 1 second; never a half-written log file; settings never scroll

**Scale/Scope**: One user, one window with 6 views (closed, list, settings, log question, confirmations, notices), about 100 tasks a day, a log file of up to a few MB

All open questions were resolved in [research.md](research.md).

## Constitution Check

*Checked against constitution 2.0.0 before research and again after the design.*

| Principle | Result | How the plan meets it |
|---|---|---|
| I. Notes Are Never Lost | Pass | Only the bytes between a day's two marks change; whole-file atomic replacement; a section that can't be read is never overwritten; failures show a notice; quitting asks first. The timer state file holds no tasks (see the note below). |
| II. Calm and Unobtrusive | Pass | The window opens without taking the keyboard; sessions never start on their own; the desktop's reduced-motion setting is read; one sound, at the end of a session. |
| III. Simple MVP First | Pass | One program, one dependency (Qt), stories built in priority order. The panel timer uses Qt's own icon class instead of a hand-written one. |
| IV. Design Before Build | Pass | Design approved (version 10) and linked from the spec; the desktop prototype passed. Each story ends with a comparison against the approved page. |
| V. Readable and Keyboard-Friendly | Pass | Colours come from the approved design (contrast measured there); every control can be reached with the keyboard; the panel icon shows the time while the settings are open. |
| VI. A Trustworthy Pomodoro Timer | Pass | Time is calculated from the clock, never by counting; the clock is replaceable in tests, so sleep, restart and day change are tested without waiting. |

**Note on Principle I**: while a session or log question is open, the timer state file keeps the session's name and typed note, so they survive a crash (FR-017). It is deleted from there once the question is answered.

**Panel click**: on Ubuntu's GNOME panel a single click always opens an icon's menu, so "Show bunny" / "Hide bunny" is its first available entry and a double click does it directly. The user approved this on 2026-12-25 and FR-034 says so.

## Project Structure

### Documentation (this feature)

```text
specs/001-pomodoro-todo-widget/
├── spec.md
├── plan.md              # this file
├── research.md          # decisions and why
├── data-model.md        # data, rules and states
├── quickstart.md        # how to build it and check that it works
├── contracts/
│   ├── log-file.md      # exact format and saving rules of the log
│   └── desktop.md       # what the app uses from the desktop
├── checklists/
└── tasks.md             # created by /speckit-tasks
```

### Source Code (repository root)

```text
CMakeLists.txt
src/
├── main.cpp
├── core/                # no UI; fully tested
│   ├── Clock.h          # the current time, replaceable in tests
│   ├── Day.*            # the tasks, for a QML list
│   ├── DayData.h        # one day as plain data
│   ├── DayClock.*       # which date is "today"
│   ├── PomodoroTimer.*  # sessions, cycle, states
│   ├── LogFormat.*      # section <-> text
│   ├── LogFile.*        # reading, merging, atomic saving, retrying
│   ├── Settings.*
│   ├── Today.*          # ties the day, the settings and the log file together
│   └── TimerStore.*     # timer state on disk
├── desktop/             # one small class per desktop feature
│   ├── BunnyWindow.*    # on top, outline, dragging, position
│   ├── FullscreenWatch.*# steps aside for fullscreen apps
│   ├── FilePicker.*     # the desktop's own file dialog
│   ├── ScreenScale.*    # screen pixels per bunny pixel
│   ├── DesktopSettings.*# dark mode, reduced motion
│   ├── Shortcuts.*
│   ├── PanelTimer.*
│   └── Notifier.*
└── art/
    ├── BunnyArt.*       # the approved pixel drawing, ported from the design page
    └── BunnyItem.*      # the same drawing for QML, and the outline for clicks
qml/
├── Main.qml             # the bunny and what is in its tummy
├── TimerPanel.qml
├── TaskList.qml, TaskRow.qml, EditLine.qml
├── LogQuestion.qml, SkipQuestion.qml, QuitQuestion.qml, Notice.qml
├── SettingsPanel.qml
└── controls/            # PixelButton, PixelCheck, PixelField, Stepper, PixelScrollBar, Section, colours and sizes
assets/                  # fonts, app icon, .desktop file
tests/
├── core/                # timer, day change, log format, log file
├── art/                 # drawings compared with images from the design page
├── qml/                 # interface behaviour
└── desktop/             # invisible GNOME session: on top, clicks, position
```

**Structure Decision**: One program with one internal library (`core`), so that the timer and the log file can be tested without a window. The other folders are only for order, not separate libraries.

## Build Order

Each step ends with something that works, its tests, and a comparison with the approved design.

1. **Foundation**: project setup, the bunny drawing, the window, sizes and scaling, and a minimal × that quits.
2. **Story 1, tasks**: the list, day change, the settings view with "Keep a log", the log file, and the quit question. *Already usable.*
3. **Story 2, timer**: sessions, bubble and pop, breaks, confirmations, notification and sound, timer state on disk, default minutes.
4. **Story 3, log question**: asking, saving sessions, skipping with confirmation.
5. **Story 4, presence**: panel timer, shortcuts, dark mode, size control, remembering everything.
6. **Finish**: all checks in [quickstart.md](quickstart.md), installing for the current user, README.

## Risks

| Risk | Answer |
|---|---|
| Bubble animation uses too much processor | The bunny is redrawn only when a pixel changes, in a tiny image that Qt enlarges. Measured in step 3. |
| Another program saves the log file at the same moment | The file is read again just before replacing it. A gap of a few milliseconds remains; no file format can close it completely. |
| KDE Plasma can't be tested on this computer | Only standard features are used there. It counts as untested until someone runs the quickstart on KDE. |
| The shortcut permission is refused | The widget works fully without shortcuts, and asks again only if the user removes and grants it in the system settings. |

## Complexity Tracking

No constitution violations to justify.

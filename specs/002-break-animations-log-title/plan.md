# Implementation Plan: Moving Breaks and a Fixed Session Title

**Branch**: `002-break-animations-log-title` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/002-break-animations-log-title/spec.md`

## Summary

The breaks get movement, each session gets an ending, and sessions lose their editable name. The bunny stays one small pixel picture: the drawing code learns a *step* (which picture of a loop), the fill level of the cup and how far the cup is lifted, and two new pictures for the end of a break. A small QML part counts the steps with one timer and stops whenever the session isn't running, the widget isn't seen, or the system asks for reduced motion. The cup level is calculated from the timer's remaining time, never counted. The name is removed from the timer, its saved state and the interface; the log file keeps its format.

## Technical Context

**Language/Version**: C++20 and QML, Qt 6.8 or newer (as the first feature)

**Primary Dependencies**: Qt 6 only: Core, Gui, DBus, Quick, Test. Nothing new

**Storage**: The timer state file loses two keys (`name`, `typedName`); old files are still read. The log file format doesn't change ([data-model.md](data-model.md))

**Testing**: Qt Test for the timer, its saved state and the drawings (compared pixel by pixel with pictures exported from design pages 36 and 37); Qt Quick Test for the interface; all with `ctest`

**Target Platform**: Linux with GNOME or KDE Plasma, on Wayland (through XWayland) or X11

**Project Type**: Desktop app

**Performance Goals**: Less than 1% of one processor while anything moves, and nothing while the widget is hidden or the screen is locked (FR-011). A loop changes the picture at most four times a second (FR-004)

**Constraints**: Offline; no new colours; the focus session, its pop and the waiting bunny stay pixel for pixel as they are (FR-012); the log question doesn't get taller (FR-019)

**Scale/Scope**: 5 loops, 2 new pictures, about 40 new reference pictures; 1 new QML file and 1 new small desktop class; changes in about 18 existing source files

All open questions were resolved in [research.md](research.md).

## Constitution Check

*Checked against constitution 3.0.0 before research and again after the design.*

| Principle | Result | How the plan meets it |
|---|---|---|
| I. Notes Are Never Lost | Pass | The log file format and the way it is saved don't change. The typed note is still kept in the timer state. An old timer state with a name is read without losing its times or its note. |
| II. Calm and Unobtrusive | Pass | Every loop has one slow pace (250 to 600 ms a step); a sip takes 1.2 seconds and comes at most every 6.7 seconds. With reduced motion nothing moves. Nothing takes the keyboard, and no sound is added. |
| III. Simple MVP First | Pass | Only what the spec says, in the order of the stories. No new dependency. One new class (locked screen) is needed by FR-011 and FR-023; keeping the drawn body is needed by the 1% limit ([research.md](research.md), 6 and 7). |
| IV. Design Before Build | Pass, one point open | Pages 36 and 37 were approved on 2026-12-29 and are named in the spec. One detail of page 37 was changed by this plan and needs the user's look: the blinking keeps the pace of the drips ([research.md](research.md), 3). Each story ends with a comparison against its page. The one new desktop behaviour (locked screen) is tried first, before anything is built on it, and has a harmless fallback. |
| V. Readable and Keyboard-Friendly | Pass | The time and the type stay as text. The cup level and the endings only repeat what the text says. The word under the clock leaves the keyboard order because it no longer does anything; every action is still possible with the keyboard. |
| VI. A Trustworthy Pomodoro Timer | Pass | The timer's states and times don't change. The cup level follows the timer's own remaining time. Tests cover the timer without names, the saved state of older versions, and the log entry. |

**After the design**: nothing changed in the table. The open point of principle IV stays until the user has seen page 37.

## Project Structure

### Documentation (this feature)

```text
specs/002-break-animations-log-title/
├── spec.md
├── plan.md              # this file
├── research.md          # decisions and why
├── data-model.md        # what changes in the data, and when the bunny moves
├── quickstart.md        # how to check that it works
├── contracts/
│   └── desktop.md       # locked screen; texts that showed a name
├── checklists/
└── tasks.md             # created by /speckit-tasks
```

### Source Code (repository root)

Only what is new or changes.

```text
src/
├── core/
│   ├── PomodoroTimer.*  # no name, no typed name; new: complete
│   ├── TimerStore.cpp   # two keys less; old files still read
│   └── Today.*          # the log entry's name is the type
├── desktop/
│   ├── ScreenLock.*     # NEW: whether the screen is locked
│   ├── BunnyWindow.*    # new: seen (shown and not locked)
│   ├── PanelTimer.cpp   # shows the type
│   └── Notifier.*       # shows the type
├── art/
│   ├── BunnyArt.*       # step, level, lift; pictures Sipped and Drowsy; the body is kept
│   └── BunnyItem.*      # the same values for QML
└── main.cpp
qml/
├── BunnyMotion.qml      # NEW: counts the steps, plays the sips and the one round
├── Main.qml             # which picture, and when it moves
├── TimerPanel.qml       # the word under the clock is plain text
└── LogQuestion.qml      # only the note
tests/
├── core/                # tst_timer, tst_timerstore, tst_logfile
├── art/                 # tst_bunnyart and new pictures in reference/
├── qml/                 # tst_timer, tst_logquestion, NEW tst_motion
└── desktop/             # tst_paneltimer
```

`docs/design/export-reference.mjs` (local, like the design pages) is extended to export the new reference pictures.

**Structure Decision**: The structure of the first feature stays. The movement is split the same way as the bubble: the timer says how far the session is, QML decides what to show, and the drawing code turns numbers into a picture.

## Build Order

Each step ends with something that works, its tests, and a comparison with the approved page.

1. **Foundation**: try the locked-screen value by hand, then `seen`. The drawing learns `step`, `level` and `lift` and keeps the body; today's pictures stay the same pixel for pixel (existing tests). The step counter (`BunnyMotion`).
2. **Story 1, short break**: steam, cup levels, sips. *Already usable.*
3. **Story 2, long break**: dreaming.
4. **Story 3, log question**: sessions without a name: timer, saved state, panel, notification, the word under the clock, the log question.
5. **Story 4, endings**: `complete`, the three endings, repeating with the log on, one round with the log off.
6. **Finish**: all checks in [quickstart.md](quickstart.md), a note in the first spec at the five places this feature changes, README pictures made again where they show something that changed, version 0.4.0.

## Risks

| Risk | Answer |
|---|---|
| The lock value doesn't change on this desktop | Found in step 1, before anything depends on it. The fallback is today's behaviour: the bunny moves behind the lock screen. |
| The movement costs more than 1% | The body is kept and only the head is redrawn. Measured in step 2 and again at the end (quickstart, check 9). |
| The window's outline changes with every Z | It is one small request to the desktop, 1.7 times a second. Measured with the long break in step 3. |
| A sip starts late and the break ends in the middle of it | The ending shows the empty cup in any case, so nothing looks wrong. |
| The user doesn't agree with the changed blinking on page 37 | The eyes get their own pace again and FR-004 is changed in the spec first. |
| KDE Plasma can't be tested on this computer | As in the first feature: it counts as untested until someone runs the quickstart there. |

## Complexity Tracking

No constitution violations to justify.

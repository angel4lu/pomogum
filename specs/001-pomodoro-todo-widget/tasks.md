# Tasks: Pomodoro & Daily To-Do Desktop Widget

**Input**: Design documents from `/specs/001-pomodoro-todo-widget/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/](contracts/), [quickstart.md](quickstart.md)

**Tests**: Included, because the constitution (Principle VI) requires them for the timer, the day change and the log file. Write each test before the code it checks, and see it fail first.

**Design**: "The design page" means design page 20. Every measure there is in bunny pixels (`--c` = 4 px at 100%). A story is done only after its views have been compared with that page (Principle IV).

## Format: `[ID] [P?] [Story] Description`

- **[P]**: can be done at the same time as other [P] tasks (different files, nothing unfinished needed)
- **[US1]–[US4]**: the user story in spec.md

---

## Phase 1: Setup

- [X] T001 Ask the user to install the Qt packages listed in `specs/001-pomodoro-todo-widget/quickstart.md`, then confirm with `qmake6 --version` that Qt is 6.8 or newer
- [X] T002 Create `CMakeLists.txt` with the program `pomogum`, the internal library `core` (Qt Core only), the QML module, and `ctest`; add a minimal `src/main.cpp` that starts and quits
- [X] T003 [P] Add VT323 and Silkscreen as TTF files with their OFL licence texts in `assets/fonts/`
- [X] T004 [P] Add `assets/io.github.pomogum.Pomogum.desktop` and an app icon made from the approved bunny in `assets/icons/`, with install rules in `CMakeLists.txt`

---

## Phase 2: Foundation (needed by every story)

**Purpose**: the bunny, empty, on the desktop, in the right size.

- [X] T005 [P] Save reference images from the design page at one pixel per bunny pixel: plain face, glasses, tea, nap, bubble at 4, 50, 86 and 99.5%, burst, gum left on the face, and a stretched tummy, in light and dark; commit the images to `tests/art/reference/`
- [X] T006 [P] Write `tests/art/tst_bunnyart.cpp`, comparing `BunnyArt` with every reference image, pixel by pixel
- [X] T007 Port the drawing code of the design page to `src/art/BunnyArt.h` and `src/art/BunnyArt.cpp` until T006 passes
- [X] T008 [P] Write `tests/desktop/tst_screenscale.cpp`: bunny pixel = `max(1, round(4 × size × scale))`, giving 5, 7, 8 and 10 at 167%; and a size is offered only if 245 bunny pixels fit the free screen height
- [X] T009 Implement `src/desktop/ScreenScale.h` and `.cpp`: GNOME's `DisplayConfig`, then text resolution / 96, then 1 (research.md, 4)
- [X] T010 Implement `src/core/Clock.h`: the current time, replaceable in tests
- [X] T011 [P] Write `tests/core/tst_settings.cpp`: defaults and limits from data-model.md ("Settings"); values outside the limits become the default
- [X] T012 Implement `src/core/Settings.h` and `.cpp`, saved in `~/.config/pomogum/settings.ini`
- [X] T013 Implement `src/desktop/BunnyWindow.h` and `.cpp`: forces XWayland, no Qt scaling, no frame, on top, opens without taking the keyboard, outline mask from the drawing, dragging, and a remembered position that is moved back if it is off the screen
- [X] T014 [P] Create the pixel controls in `qml/controls/`: `PixelButton.qml`, `PixelCheck.qml`, `PixelField.qml`, `PixelScrollBar.qml`, with the design page's borders, hover, disabled and visible keyboard focus, all measured in bunny pixels
- [X] T015 Create `qml/Main.qml`: the bunny, a tummy that stretches to its content in whole bunny pixels (180–260 ms, or at once with reduced motion), and the gear, × and + / − buttons in their approved places; connect it in `src/main.cpp`
- [X] T016 Implement single start in `src/main.cpp`: starting the app again shows the running bunny (contracts/desktop.md)
- [X] T017 Create `tests/desktop/gnome-session.sh` and `tests/desktop/window-check.sh`: in an invisible GNOME session at 150%, check on top, exact position, no keyboard taken, clicks beside the ears reaching the window behind, and dragging, with the tummy closed and open; register with `ctest`
- [X] T018 Remove `prototype/` once T017 passes, along with its lines in `.gitignore` and its mention in `spec.md`

**Checkpoint**: an empty bunny sits on the desktop, correct in size and look.

---

## Phase 3: User Story 1 - Plan and track today's tasks in phases (P1) 🎯 MVP

**Goal**: today's tasks in phases, optionally saved in the user's log file.

**Independent Test**: quickstart.md, checks 1–4.

### Tests

- [X] T019 [P] [US1] Write `tests/core/tst_dayclock.cpp`: "times before the day start belong to the previous date", changing at the day start, months, years and clock changes for summer time
- [X] T020 [P] [US1] Write `tests/core/tst_day.cpp`: every rule of Day, Phase and Task in data-model.md, including `"No phase" always exists, is always last, and can't be renamed or deleted`, moving tasks between phases, and deleting a phase moving its tasks
- [X] T021 [P] [US1] Write `tests/core/tst_logformat.cpp`: writing then reading gives the same day, and every "can't be understood" case in contracts/log-file.md
- [X] T022 [P] [US1] Write `tests/core/tst_logfile.cpp`: the rest of "Required tests" in contracts/log-file.md, the merge rules in data-model.md ("Log connection"), and saving late changes under their own date

### Implementation

- [X] T023 [P] [US1] Implement `src/core/DayClock.h` and `.cpp`
- [X] T024 [P] [US1] Implement `src/core/Day.h` and `.cpp` as list models for QML
- [X] T025 [US1] Implement `src/core/LogFormat.h` and `.cpp`: one day to text and back, exactly as in contracts/log-file.md
- [X] T026 [US1] Implement `src/core/LogFile.h` and `.cpp`: byte-exact replacement with `QSaveFile`, 200 ms delay, up to 5 tries when the file changed, merging on connect, and the states Off, Connected, Missing and Unreadable
- [X] T027 [P] [US1] Create `qml/TaskRow.qml`: tick with time, edit, move up or down (also into the next phase), delete
- [X] T028 [US1] Create `qml/PhaseGroup.qml`: fold, progress, edit, move, delete with confirmation, add a task (Enter adds and lets the user type another)
- [X] T029 [US1] Create `qml/TaskList.qml`: date, day name at the right (default "My day"), phases, "Add a phase", and scrolling only beyond 2.5 times the width or 95% of the free height
- [X] T030 [US1] Create `qml/SettingsPanel.qml` with the "Settings" title, glasses, back arrow, Escape, no scroll bar, and the sections Log (Keep a log, file, Choose/Change) and Day (Starts at)
- [X] T031 [P] [US1] Create `qml/Notice.qml` for the states Missing ("Can't find your log file") and Unreadable, with Try again and Choose file
- [X] T032 [US1] Create `qml/QuitQuestion.qml`: Stay preselected, Escape stays, red Quit, and the texts about lost tasks or unsaved changes; save once more before quitting
- [X] T033 [US1] Connect day, clock and log file in `src/main.cpp`: change the day at the day start time and after sleep
- [X] T034 [P] [US1] Write `tests/qml/tst_tasks.qml`: every action of this story using only the keyboard, where the focus goes after each, and the quit question
- [X] T035 [US1] Run quickstart checks 1–4, compare list, settings, notice and quit question with the design page in light, and fix the differences; record the result in `specs/001-pomodoro-todo-widget/design-review.md`

**Checkpoint**: a useful to-do widget. Show it to the user before going on.

---

## Phase 4: User Story 2 - Run named focus and break timers (P2)

**Goal**: focus and break sessions with the bubblegum bunny.

**Independent Test**: quickstart.md, checks 5–8.

### Tests

- [X] T036 [P] [US2] Write `tests/core/tst_timer.cpp`: every state and arrow in data-model.md ("States"); lengths `focus 5–60, short break 1–15, long break 5–60`; one-time length; long break after 4; pause, sleep and clock tests without real waiting
- [X] T037 [P] [US2] Write `tests/core/tst_timerstore.cpp`: coming back after a crash while running, paused and ended; quitting stops the session; a damaged file gives a fresh timer; no tasks in the file

### Implementation

- [X] T038 [US2] Implement `src/core/PomodoroTimer.h` and `.cpp`, calculating from `endsAt`
- [X] T039 [US2] Implement `src/core/TimerStore.h` and `.cpp`, saved atomically in `~/.local/state/pomogum/timer.json` at every change of state
- [X] T040 [US2] Create `qml/TimerPanel.qml`: clock that can be clicked to change this session's minutes, session name (empty goes back to the type), four squares with tooltip, Start / Pause / Resume, and Skip and Reset on the feet
- [X] T041 [US2] Add the confirmations for Pause and Skip in focus to `qml/TimerPanel.qml`: "Keep going" preselected, the timer keeps running, and the end of the session closes them
- [X] T042 [US2] Connect the drawing to the timer in `qml/Main.qml`: bubble by share, thinner from 55%, wide eyes from 80%, shiver and shut eyes in the last 10 seconds, one burst, gum, tea and nap; redraw only when a pixel changes
- [X] T043 [P] [US2] Implement `src/desktop/DesktopSettings.h` and `.cpp`: dark mode and reduced motion from the portal, with changes; use reduced motion in `qml/Main.qml` as in data-model.md
- [X] T044 [P] [US2] Implement `src/desktop/Notifier.h` and `.cpp`: the texts in contracts/desktop.md, one sound, `pw-play` if the desktop has no sound support, and a click that shows the bunny
- [X] T045 [US2] Add the section "Default minutes" to `qml/SettingsPanel.qml`, applying from the next session; create `qml/controls/Stepper.qml` (− value +) for it, also used by T060
- [X] T046 [US2] Add "This session will stop" to `qml/QuitQuestion.qml`
- [X] T047 [US2] Add `--test-profile` and `--minutes-as-seconds` to `src/main.cpp` (quickstart.md)
- [X] T048 [P] [US2] Write `tests/qml/tst_timer.qml`: confirmations, clock editing, names, and settings opened during a session
- [X] T049 [US2] Run quickstart checks 5–8, measure the processor use during a focus session (below 1%), compare with the design page, and add the results to `design-review.md`

**Checkpoint**: tasks and timer both work, each without the other.

---

## Phase 5: User Story 3 - Decide whether each session is logged (P3)

**Goal**: "Log this session?" after each session, when the log is on.

**Independent Test**: quickstart.md, checks 9–10.

- [X] T050 [P] [US3] Extend `tests/core/tst_timer.cpp` and `tests/core/tst_logfile.cpp`: the Asking state, no start while asking, turning the log off while asking, a session that began yesterday, order of sessions, ` · ` inside names and notes
- [X] T051 [US3] Add Asking to `src/core/PomodoroTimer.cpp` and the typed name and note to `src/core/TimerStore.cpp`
- [X] T052 [US3] Add saving a session to the section of the day it started in `src/core/LogFile.cpp`
- [X] T053 [US3] Create `qml/LogQuestion.qml`: name, optional note, Log it (Enter), Skip it (Escape), "Skip without logging?" with Go back preselected and typed text kept; it opens after the burst
- [X] T054 [US3] Add "The log question will wait for you" to `qml/QuitQuestion.qml`, and bring the question back when the app opens
- [X] T055 [P] [US3] Write `tests/qml/tst_logquestion.qml`: both answers, Go back, Enter and Escape, and gum that stays until the answer
- [X] T056 [US3] Run quickstart checks 9–10, compare with the design page, and add the results to `design-review.md`

**Checkpoint**: the log file is a full record of the day.

---

## Change: one simple list (2026-12-26, asked by the user)

Phases are removed from this version, so parts of T020, T022, T027–T029 no longer apply. The list is compared with design page 23.

- [X] T070 [US1] Remove phases from `src/core/DayData.h`, `Day.*` and `LogFormat.*`, and their tests; old sections with `#### ` lines are still read
- [X] T071 [US1] Add a late session to an earlier day without rewriting the rest of its section, in `src/core/LogFormat.cpp` and `LogFile.cpp`
- [X] T072 [US1] Replace `qml/PhaseGroup.qml` with one list in `qml/TaskList.qml`: an always ready line for a new task, and one count beside the date
- [X] T073 [US1] Rewrite `tests/qml/tst_tasks.qml`, compare with the design page and update `design-review.md`

- [X] T074 [US1] Move the count to the end of the list in `qml/TaskList.qml` and make titles softer in `qml/controls/PixelText.qml`, as in option 3 of design page 25
- [X] T075 [US2] Pause at once, and ask before Reset as well as Skip during focus, in `qml/Main.qml` and `qml/TimerPanel.qml`

---

## Phase 6: User Story 4 - Keep the widget present but unobtrusive (P4)

**Goal**: panel timer, shortcuts, dark mode and sizes.

**Independent Test**: quickstart.md, checks 11–15.

- [X] T057 [P] [US4] Implement `src/desktop/PanelTimer.h` and `.cpp`: minutes in the icon, seconds in the last minute, a menu whose first available entry is Show bunny / Hide bunny, double click, and Quit that asks (contracts/desktop.md)
- [X] T058 [P] [US4] Implement `src/desktop/Shortcuts.h` and `.cpp`: register with the portal, bind `toggle-bunny` (Ctrl+Alt+B) and `start-pause` (Ctrl+Alt+P), and work without them if refused
- [X] T059 [US4] Connect the shortcuts and the panel in `src/main.cpp`: pausing and resuming happen at once, and starting is refused while the log question is open
- [X] T060 [US4] Add the section "Look" to `qml/SettingsPanel.qml`: System / Light / Dark, and size 75–150%, offering only sizes that fit
- [X] T061 [US4] Apply dark colours and size changes at once in `qml/Main.qml` and `src/desktop/BunnyWindow.cpp`; use the largest size that fits when the screen changes
- [X] T062 [US4] Remember whether the list was open, in `src/core/Settings.cpp` and `qml/Main.qml`
- [X] T063 [P] [US4] Write `tests/qml/tst_settings.qml`: no scrolling at any offered size with the log on and off, and the focus staying on the size buttons
- [X] T064 [US4] Extend `tests/desktop/window-check.sh`: fullscreen windows stay above, position and size after a restart
- [ ] T065 [US4] Run quickstart checks 11–15 with the user, compare dark mode and all sizes with the design page, and add the results to `design-review.md`

Asked by the user after trying it (2026-12-26):

- [X] T076 [US4] Remove the system-wide shortcuts of T058 and T059 (`src/desktop/Shortcuts.*`, `src/main.cpp`)
- [X] T077 [US4] Offer every whole-pixel size from 60 to 150% in `src/desktop/ScreenScale.cpp`
- [X] T078 [US4] Fix the settings being cut off after a change of size (`src/desktop/BunnyWindow.cpp`, `qml/Main.qml`), with the check `window_sizes`
- [X] T079 [US4] Don't show the scroll bar while the tummy is still opening (`qml/Main.qml`)
- [X] T080 [US4] Tick sound "Pixel" (FR-049): a tick box in `qml/SettingsPanel.qml`, played with Qt Multimedia from `src/desktop/`; the settings must still fit without a scroll bar
- [X] T081 [US4] Panel icon: only the bunny face, grey while paused, the time in the menu (`src/desktop/PanelTimer.cpp`), as the user chose
- [X] T082 [US4] Logo A2 of design page 30 in `assets/icons/`, and the name **Pomogum**: app id `io.github.pomogum.Pomogum`, program `pomogum`, folders, texts, README and spec
- [X] T083 [US4] Pixel sounds (FR-050) in `src/desktop/Sounds.h` and `.cpp`, files in `assets/sounds/` made by `tools/sounds.py`; one line with "Sounds" and "Tick" in `qml/SettingsPanel.qml`; tests in `tests/desktop/tst_sounds.cpp`
- [X] T084 [US4] The logo as the panel icon (`src/desktop/PanelTimer.cpp`), "Sounds" and "Tick" in the same columns as "System" and "Light" (`qml/SettingsPanel.qml`), and one tick per second in sped-up test sessions too (`src/desktop/Sounds.cpp`)
- [X] T085 [US4] One layout for every line of the settings (`qml/SettingsPanel.qml`, `qml/controls/PixelChoice.qml`) and a larger panel icon (`assets/icons/panel.png`)
- [X] T086 [US4] After trying version 0.1: drag up to the panel also after hiding (`src/desktop/BunnyWindow.cpp`), ticks in breaks (`src/desktop/Sounds.cpp`), a larger app icon (`tools/icons/make.py`)
- [X] T087 [US1] The count of done tasks under the + button while the list is closed (`qml/Main.qml`)
- [X] T088 [US2] Skip and Reset before a session starts (FR-051): `src/core/PomodoroTimer.h` and `.cpp`, `qml/Main.qml`, `qml/TimerPanel.qml`; tests in `tests/core/tst_timer.cpp` and `tests/qml/tst_timer.qml`

**Checkpoint**: everything in the spec is built.

---

## Phase 7: Finish

- [X] T066 [P] Measure contrast in light and dark on the built app (WCAG 2.1 AA) and check names for screen readers in `qml/`; record in `design-review.md`
- [X] T067 Install for the current user with `cmake --install build --prefix ~/.local` and check that the app starts from the app menu with the right icon
- [X] T068 [P] Update `README.md`: a picture, how to install, use and remove it, and that KDE is untested
- [X] T069 Run all of `specs/001-pomodoro-todo-widget/quickstart.md` once more on the installed app, including check 17 and the full 25-minute session

---

## Dependencies

```text
Setup → Foundation → US1 → US2 → US3 → US4 → Finish
```

- **US1** needs only the foundation.
- **US2** needs only the foundation for its core (T036–T039). Its settings and quit texts (T045, T046) add to files from US1.
- **US3** needs the log file from US1 and the timer from US2.
- **US4**: the panel timer and shortcuts need US2. "Look" adds to the settings from US1.
- Inside a story: tests, then core, then interface, then the comparison with the design.

## What can be done at the same time

- **Foundation**: T005, T008, T011 and T014
- **US1**: T019–T022 together; then T023 and T024; T027 and T031
- **US2**: T036 and T037; then T043 and T044 next to T040
- **US3**: T050, then T055 next to T054
- **US4**: T057 and T058

## Strategy

1. **MVP**: Setup, Foundation and US1. Stop, show it to the user, and let them use it.
2. Add US2, US3 and US4 one at a time. Each ends with a working app, its checks, the comparison with the design, and a commit.
3. An idea that comes up on the way goes to the spec first (Principle III).

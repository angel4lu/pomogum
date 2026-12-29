# Tasks: Moving Breaks and a Fixed Session Title

**Input**: Design documents from `/specs/002-break-animations-log-title/`

**Prerequisites**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/desktop.md](contracts/desktop.md), [quickstart.md](quickstart.md)

**Tests**: Included, because the constitution (Principle VI) requires them for the timer and the log file, and the drawings are already tested against the design. Write each test before the code it checks, and see it fail first.

**Design**: "Page 36" is `docs/design/36-break-animations-log-title.html` (breaks, log question), "page 37" is `docs/design/37-session-endings.html` (endings). Both are kept locally, not in the repository. The chosen options are Sip by sip, Dreaming, Only the note, Dripping and blinking, A look into the cup and Still drowsy. A story is done only after its views have been compared with its page (Principle IV).

## Format: `[ID] [P?] [Story] Description`

- **[P]**: can be done at the same time as other [P] tasks (different files, nothing unfinished needed)
- **[US1]–[US4]**: the user story in spec.md

---

## Phase 1: Setup

- [X] T001 Build the app and run every test before any change, as in `specs/002-break-animations-log-title/quickstart.md`, and note the result: later failures must be new ones
- [X] T002 Extend `docs/design/export-reference.mjs` (local file) so that it also exports frames from pages 36 and 37 as 118 × 124 pictures, one pixel per bunny pixel, in the light and the dark look. Check that tea, nap and gum exported from page 37 have 0 different pixels from `tests/art/reference/`

---

## Phase 2: Foundation (needed by Stories 1, 2 and 4)

**Purpose**: the drawing can show a step, and something counts the steps only when it should. Nothing looks different yet.

- [ ] T003 Try the locked screen by hand: follow `LockedHint` of `org.freedesktop.login1` (`contracts/desktop.md`) with `busctl monitor` or a loop of `busctl get-property` while the user locks and unlocks the screen. Write the result in `specs/002-break-animations-log-title/research.md`, section 6. If the value doesn't change, keep the fallback and leave out T004
- [X] T004 Create `src/desktop/ScreenLock.h` and `src/desktop/ScreenLock.cpp`: reads `LockedHint` on the system bus once without blocking, follows `PropertiesChanged`, and says "not locked" when the service is missing. Add both files to `CMakeLists.txt`
- [X] T005 Add the property `seen` (the window is shown and the screen isn't locked) to `src/desktop/BunnyWindow.h` and `src/desktop/BunnyWindow.cpp`, with a signal when it changes
- [X] T006 In `src/art/BunnyArt.h` and `src/art/BunnyArt.cpp`, draw the body (tummy, ears, feet, tail) once for each look and stretch and keep it; `draw()` adds only the head's parts to a copy. All existing pictures in `tests/art/tst_bunnyart.cpp` must stay equal, pixel by pixel
- [X] T007 Add `step` (-1 is the still picture), `level` (0 to 9) and `lift` (0, 2 or 5) to `View` in `src/art/BunnyArt.h` and as properties of `BunnyPicture` in `src/art/BunnyItem.h`. With the defaults -1, 0 and 0 every picture stays as it is
- [X] T008 [P] Write `tests/qml/tst_motion.qml` for the step counter: it starts at step 0, moves on at the given pace, goes back to 0 after the last step, and gives -1 as soon as it isn't allowed to run
- [X] T009 Create `qml/BunnyMotion.qml`: one timer that counts the steps of the current loop at the pace and length in data-model.md ("The loops"), only while it is allowed to run. Add it to `CMakeLists.txt`. T008 passes

**Checkpoint**: all tests pass and the app looks exactly as before.

---

## Phase 3: User Story 1 - See a short break pass on the bunny (P1) 🎯 MVP

**Goal**: steam rises, and in nine sips the cup gets empty while a short break runs.

**Independent Test**: quickstart.md, checks 1–3.

### Tests

- [X] T010 [P] [US1] Export from page 36 to `tests/art/reference/`, light and dark: the resting cup at levels 3, 6 and 9 without steam; steam steps 0, 3 and 6 with two wisps (level 0) and step 3 with one wisp (level 3); the cup lifted by 2 and by 5. Add them to `tests/art/tst_bunnyart.cpp`
- [X] T011 [P] [US1] Write in `tests/qml/tst_motion.qml`, with `bench.pass()`: sip *k* is due "2 seconds before *k* ninths of the break are over; 0 before the start, 9 at the end", for breaks of 1, 5 and 15 minutes; paused time doesn't count; after a jump over several sips the level is right at once and no sip plays; with reduced motion the level goes down, lift stays 0 and step stays -1; ready and paused give step -1; hidden (`seen` false) gives step -1; Skip and Reset stop the movement at once

### Implementation

- [X] T012 [US1] Draw the cup scene in `src/art/BunnyArt.cpp`, ported from `cup()` and `steam()` on page 36: the level, the lift with pink cheeks and no steam, two wisps while the level is under 3, one until it is 9, none with an empty cup. T010 passes
- [X] T013 [US1] Add the cup to `qml/BunnyMotion.qml`: the level that is due from the timer's remaining time, and the sip ("lift 2 for 150 ms, lift 5 for 900 ms, lift 2 for 150 ms, then lift 0 and `level` = `due`") only when exactly one new sip is due and the loop runs
- [X] T014 [US1] Connect it in `qml/Main.qml`: a running short break uses the steam loop, 10 steps of 400 ms; `seen`, `reducedMotion` and the timer's state decide whether it runs. Add `seen: true` to the fake desks in `tests/qml/*.qml`. T011 passes
- [X] T015 [US1] Compare with page 36, option 5, side by side in the light and the dark look, at the smallest and the biggest size and with the list and the settings open: no text or button is covered (FR-005). Do checks 1–3 of quickstart.md and measure the processor (check 9, short break)

**Checkpoint**: short breaks move. Usable on its own.

---

## Phase 4: User Story 2 - See a long break pass on the bunny (P2)

**Goal**: Zs float away and a small dream with a tomato comes and goes while a long break runs.

**Independent Test**: quickstart.md, check 4.

### Tests

- [X] T016 [P] [US2] Export from page 36 to `tests/art/reference/`, light and dark: dream steps 0, 3, 6, 9, 10, 11, 12, 14, 17 and 19. Add them to `tests/art/tst_bunnyart.cpp`, with a check that no step from 0 to 19 draws on the outermost pixels of the picture
- [X] T017 [P] [US2] Write in `tests/qml/tst_motion.qml`: a running long break counts 20 steps of 600 ms; ready, paused, hidden and reduced motion give step -1; Skip and Reset stop the movement at once

### Implementation

- [X] T018 [US2] Draw the dream in `src/art/BunnyArt.cpp`, ported from `zed()`, `dream()` and the option "Dreaming" on page 36; step -1 stays today's two Zs. T016 passes
- [X] T019 [US2] Connect the long break in `qml/Main.qml`. T017 passes
- [X] T020 [US2] Compare with page 36, option 5, in the light and the dark look. Do check 4 of quickstart.md, also the click beside the Zs, and measure the processor (check 9, long break), because the window's outline changes with every Z

**Checkpoint**: both breaks move.

---

## Phase 5: User Story 3 - A log question with only the note to fill in (P3)

**Goal**: a session is always called by its type, and the log question only asks for the note.

**Independent Test**: quickstart.md, checks 5–7 and 13.

**Note**: T024 to T028 belong in one commit. The timer's name is used by all of them, so the app doesn't build in between.

### Tests

- [ ] T021 [P] [US3] Change `tests/core/tst_timer.cpp`: remove the checks of typed names; a logged session is announced with its type, its real times and its note
- [ ] T022 [P] [US3] Change `tests/core/tst_timerstore.cpp`: the state file has no `name` and no `typedName`; an old file that has them is read, and "all other values are kept", for a waiting, a running and an asking session, with the typed note
- [ ] T023 [P] [US3] Change `tests/qml/tst_timer.qml` and `tests/qml/tst_logquestion.qml`: Tab never reaches the word under the clock and a click on it changes nothing; clicking the clock still changes the time; the log question has no `logName`, the note has the keyboard when it opens, and Tab reaches only the note, Log it, Skip it and the buttons outside the question that are reachable today; Enter logs `- 10:42-11:07 · Focus · Focus · two done`; the note survives the task list, Skip it with Go back, and a restart; the question isn't taller than before

### Implementation

- [ ] T024 [US3] Remove `name`, `typedName` and everything that sets them from `src/core/PomodoroTimer.h` and `src/core/PomodoroTimer.cpp`; the signals `ended` and `logged` lose their name
- [ ] T025 [US3] Remove both keys from `src/core/TimerStore.cpp`; unknown keys in old files are ignored. T022 passes
- [ ] T026 [US3] In `src/core/Today.h` and `src/core/Today.cpp`, `logSession` takes the type, the times and the note, and writes the type as the name. The file format doesn't change. Update the calls in `src/main.cpp`, `tests/qml/main.cpp` and `tests/core/tst_logfile.cpp`; keep a test there that old lines with a name are read and stay as they are
- [ ] T027 [P] [US3] Show the type in `src/desktop/PanelTimer.cpp`, `src/desktop/Notifier.h` and `src/desktop/Notifier.cpp`, with the texts in contracts/desktop.md. Update `tests/desktop/tst_paneltimer.cpp`
- [ ] T028 [US3] In `qml/TimerPanel.qml`, turn the field under the clock into plain text with the same place, font, size and line; it takes no keyboard and no mouse. In `qml/LogQuestion.qml`, remove the Name label, its field and the gap below. T021 and T023 pass
- [ ] T029 [US3] Compare the starting screen before and after with two screenshots: no pixel differs. Compare the log question with page 36, option A. Do checks 5–7 and 13 of quickstart.md

**Checkpoint**: sessions have no names; the log file reads as before.

---

## Phase 6: User Story 4 - See a session end on the bunny (P4)

**Goal**: each kind of session has its own ending, which repeats until the log question is answered.

**Independent Test**: quickstart.md, check 8.

**Needs**: Story 1 (the empty cup) and Story 2 (the small z).

### Tests

- [ ] T030 [P] [US4] Export from page 37 to `tests/art/reference/`, light and dark: dripping steps 2, 5, 8, 10, 13, 15, 17 and 18; the look into the cup still and at steps 10 and 13; drowsy still and at steps 5, 8 and 9. Add them to `tests/art/tst_bunnyart.cpp`
- [ ] T031 [P] [US4] Write in `tests/core/tst_timer.cpp` and `tests/core/tst_timerstore.cpp`: `complete` is true in the log question after a full session and false after a skipped one, also after a restart and for a session that ended while the app was closed
- [ ] T032 [P] [US4] Write in `tests/qml/tst_motion.qml`: with the log on, each ending repeats while the question is open, also during "Skip without logging?" and with the task list open, and stops at once with Log it or Skip it; after focus it starts when the pop is over; a skipped session has no ending. With the log off it plays one round ("24 steps after focus, 20 after a short break, 15 after a long break"), then stands still; Start, Skip and Reset stop it; a late or unseen end has none. With reduced motion the still ending shows with the log on, and with the log off the bunny waits as today (FR-026)

### Implementation

- [ ] T033 [US4] Add `complete` to `src/core/PomodoroTimer.h` and `src/core/PomodoroTimer.cpp`: true while asking with no time left. It isn't saved. T031 passes
- [ ] T034 [US4] Draw the endings in `src/art/BunnyArt.h` and `src/art/BunnyArt.cpp`, ported from page 37: dripping gum and blinking eyes (drips every 24 steps, eyes every 20, one pace), and the new moods `Sipped` and `Drowsy`. Step -1 of the gum stays today's picture. Add the moods to `src/art/BunnyItem.h`. T030 passes
- [ ] T035 [US4] Add the endings to `qml/BunnyMotion.qml` and choose the picture in `qml/Main.qml`, as in data-model.md ("What the bunny shows" and "When a loop runs"), with the one round for the log off. T032 passes
- [ ] T036 [US4] Compare with page 37 (options 5, 4 and 5) in the light and the dark look. Do check 8 of quickstart.md and measure the processor (check 9, log question)

**Checkpoint**: every session moves, ends and then stands still.

---

## Phase 7: Finish

- [ ] T037 Do checks 10–12 of `specs/002-break-animations-log-title/quickstart.md`: locked and hidden, reduced motion, and a whole focus session as before
- [ ] T038 [P] Add a short note at the five places of `specs/001-pomodoro-todo-widget/spec.md` that this feature changes (spec.md, "Changes to the first spec"), pointing to feature 002; do the same for the panel and notification texts in `specs/001-pomodoro-todo-widget/contracts/desktop.md`
- [ ] T039 [P] Look through `README.md` and `docs/images/readme/` for texts and pictures that show the name field or say that breaks stand still; make those pictures again with `tools/readme/make.sh`
- [ ] T040 Run every test once more with `ctest --test-dir build --output-on-failure`, then set the version to 0.4.0 in `CMakeLists.txt`

---

## Dependencies

```text
Setup (T001-T002) ─► Foundation (T003-T009) ─► Story 1 ─► Story 2 ─► Story 4 ─► Finish
        └──────────► Story 3 (needs only Setup) ───────────────────────────────►┘
```

- **Story 1** needs the foundation. **Story 2** needs the foundation; it comes after Story 1 because both change `BunnyArt.cpp` and `Main.qml`.
- **Story 3** needs nothing from the others and could be done first.
- **Story 4** needs Stories 1 and 2. It changes the timer too, so it comes after Story 3.
- In each story: tests first, then drawing, then movement, then the comparison.

## What can be done at the same time

- **Foundation**: T008 beside T004–T007.
- **Story 1**: T010 and T011. **Story 2**: T016 and T017.
- **Story 3**: T021, T022 and T023; then T027 beside T025 and T026, after T024.
- **Story 4**: T030, T031 and T032.
- **Finish**: T038 and T039.

## Order of work

1. **First usable version**: Setup, Foundation and Story 1. Stop there and look at a real short break for a day if you like.
2. Then Story 2, Story 3 and Story 4, one after the other. Each one leaves an app that works.
3. Commit after each task or small group, in a state that builds and passes the tests.

## After trying the app (2026-12-30)

- [X] T041 [US2] Take the dream out of the long break, as the user asked: only the Zs move, 10 steps of 600 ms. This replaces the dream in T016, T017 and T018

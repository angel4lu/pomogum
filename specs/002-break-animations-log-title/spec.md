# Feature Specification: Moving Breaks and a Fixed Session Title

**Feature Branch**: `002-break-animations-log-title`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "i want a small new add and an adjustment on repo - add of animation in break sessions to be animated just as focus sessions is animated with a growing bubble. i would suggest just minimal but animated like small coffe movements on short sessions and moving "zzz" on log sessions. for designing animations we could use impeccable and u can propose me 5 options per each. - about adjustment is about when asking for logs make title (type of session) not be able to edit cause its kind of useless, anything user want to state can me bone in notes input. also un can propose me 5 options for this small refactor as involves a little ui change as well"

## Design

Approved by the user on 2026-12-29, from Break animations and the log title (design page 36). The design pages are not part of this repository.

- **Short break**: option 5, Sip by sip.
- **Long break**: option 5, Dreaming.
- **Log question**: option A, Only the note.

One detail was changed after the choice: in Sip by sip, one wisp of steam stays until the cup is empty. In the first drawing the steam stopped halfway, and in a real break the bunny would then have stood still between two sips.

Everything else keeps the look approved for the first spec (`specs/001-pomodoro-todo-widget/spec.md`). Where the page and this spec differ, this spec wins.

## Clarifications

### Session 2026-12-29

- Q: Can a session still be named before it starts? → A: No. A session is always called by its type, on the starting screen and in the log question. The starting screen keeps its look, with the line under the word.
- Q: How does the bunny move in a short break? → A: Sip by sip (option 5 of design page 36).
- Q: How does the bunny move in a long break? → A: Dreaming (option 5).
- Q: How does the log question show the session? → A: Only the note (option A): the name field goes away.

## Changes to the first spec

This feature changes four things that the first spec says:

- FR-039 says that the tea and the nap "are still images". They move while the break runs (User Stories 1 and 2).
- FR-019 and Story 3 say that the log question shows "the editable session name". The name can no longer be changed there (User Story 3).
- FR-013 and Story 2 (its text, its test and scenarios 1 and 2) say that a session can be named before it starts, and an Edge Case says what happens to a name typed for a skipped session. Sessions can no longer be named (FR-017).
- The Edge Case "System set to reduce motion" covers only the bubble. It now covers the breaks too (FR-006).

Everything else in the first spec stays as it is. Requirements named "of the first spec" below are from that file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See a short break pass on the bunny (Priority: P1)

During a focus session the bunny's bubble grows, so one look at the bunny says that the session is running. During a short break the bunny only holds its cup, and the picture never changes. Now the cup scene moves a little while the short break runs, so the break feels alive too, without asking for attention.

**Why this priority**: It is the user's main wish, and short breaks are the most common break: three of every four.

**Independent Test**: Start a short break and watch the bunny for 30 seconds: the cup scene moves as approved and the clock stays readable. Pause, and check that nothing moves. Turn on the system's reduced-motion setting and check that only the drink goes down, step by step.

**Acceptance Scenarios**:

1. **Given** a short break is running, **When** the user looks at the bunny, **Then** the cup scene moves as approved (FR-001), and the remaining time is fully readable below it.
2. **Given** a short break is ready but not started, **When** the user looks at the bunny, **Then** it holds its full cup without moving, as today.
3. **Given** a short break is running, **When** the user pauses it, **Then** the movement stops at once and the bunny holds its cup still. Resume starts the movement again.
4. **Given** a short break is running, **When** it ends, or the user presses Skip or Reset, **Then** the movement stops at once and the widget continues as it does today.
5. **Given** the system is set to reduce motion, **When** a short break runs, **Then** nothing moves; the drink only goes down step by step.
6. **Given** a short break is running, **When** the user opens the list or the settings, **Then** the cup scene keeps moving in the same way, and no word or button is covered.

---

### User Story 2 - See a long break pass on the bunny (Priority: P2)

During a long break the bunny naps under two Zs that stand still. Now the Zs move while the long break runs.

**Why this priority**: It is the same wish for the other break. A long break comes once every four focus sessions, so it is seen less often than the short one.

**Independent Test**: Reach a long break (for example by skipping four focus sessions), start it and watch the bunny for 30 seconds: the nap moves as approved. Pause, and check that nothing moves.

**Acceptance Scenarios**:

1. **Given** a long break is running, **When** the user looks at the bunny, **Then** the nap moves as approved (FR-002), and the remaining time is fully readable.
2. **Given** a long break is ready but not started, or paused, **When** the user looks at the bunny, **Then** it naps under two Zs that stand still, as today.
3. **Given** a long break is running, **When** it ends, or the user presses Skip or Reset, **Then** the movement stops at once and the widget continues as it does today.
4. **Given** the system is set to reduce motion, **When** a long break runs, **Then** nothing moves.

---

### User Story 3 - A log question with only the note to fill in (Priority: P3)

When "Keep a log" is on and a session ends, the widget asks "Log this session?" with two fields: the session's name and a note. The name is nearly always the session's type, and changing it is of no use: whatever the user wants to say about the session fits in the note. Now a session is always called by its type, also before it starts, and the question only shows what the session was. The note is the one thing to type.

**Why this priority**: It is a small tidy-up of a screen that already works. It only matters when the log is on.

**Independent Test**: With the log on, end a focus session and a break. For each, check that its title can't be changed before Start and that the starting screen looks as before, that the question shows what the session was, that nothing but the note can be typed, and that the line in the log file has the right type, times, name and note.

**Acceptance Scenarios**:

1. **Given** the log is on, **When** a session ends or is skipped, **Then** the log question shows what the session was and when, an empty note field that is ready to type in, and Log it and Skip it. Nothing in it lets the user change the session's name.
2. **Given** the log question is open, **When** the user presses Log it (or Enter), **Then** the entry in the log file has the type, the real start and end times, the type again as its name, and the note if there is one, as today.
3. **Given** a session is ready but not started, **When** the user clicks the word under the clock ("Focus", "Short break" or "Long break") or presses the Tab key through the widget, **Then** the word can't be changed or reached, and it looks as today, with the line under it.
4. **Given** the log question is open, **When** the user presses the Tab key through it, **Then** the note, Log it and Skip it can be reached, and no name field.
5. **Given** the log question is open with a note typed, **When** the user opens the task list and returns, or presses Skip it and then Go back, or quits and opens the app again, **Then** the note is still there, as today.

---

### Edge Cases

- **A break is paused in the middle of a movement** (for example with the cup at the bunny's mouth): the bunny goes back to its resting picture at once.
- **A break ended while the screen was locked or the computer was asleep**: nothing is replayed; the widget shows what it shows today.
- **The widget comes back during a running break**, after a lock, sleep, crash or restart: the movement goes on. The cup is as full as the time that has really passed says.
- **The reduced-motion setting is changed while a break runs**: it applies at once.
- **A break of 1 minute or of 60 minutes**: the nine sips are spread over the whole break, whatever its length. The steam and the dream look the same at every length.
- **The widget is hidden from the panel during a break**: nothing is drawn; when it is shown again, the movement goes on.
- **The settings are open during a break**: the bunny wears its glasses, as today, and the break keeps moving.
- **The log question is asked after a break**: the bunny shows that break's still picture, as today, because the break is over.
- **Dark look**: the animations use the dark look's colours. Zs float outside the bunny, so on a dark wallpaper they are as hard to see as today's still Zs; this feature does not change that.
- **A session was already named, or a log question was waiting, when the app is updated**: the name is dropped and the session is called by its type. The time and the typed note are kept.
- **The log file holds sessions that were named with an earlier version**: they stay as they are.
- **The log is off**: no question is asked, as today.

## Requirements *(mandatory)*

### Functional Requirements

**Breaks that move**

- **FR-001**: While a short break is running, the bunny's cup scene MUST move: steam rises from the cup, and nine times, spread evenly over the break, the bunny lifts the cup, drinks with pink cheeks and puts it down again. Each sip lowers the drink by one step, and the ninth empties the cup at the end of the break. Two wisps of steam rise at first, and one from the third sip on, until the cup is empty.
- **FR-002**: While a long break is running, the bunny's nap MUST move: Zs leave the bunny, grow as they float up, and fade. Then two puffs and a small cloud with a tomato in it appear, the tomato bobs, and the dream goes away again. This repeats about every 12 seconds.
- **FR-003**: The breaks MUST move only while they are running. A break that is ready but not started MUST show today's still picture: a full cup, or two Zs. A paused break MUST stand still in its resting picture: the cup held low, as full as it was and without steam, or two Zs.
- **FR-004**: The movement MUST be calm. Only the cup, the steam, the bunny's face, the Zs and what floats beside them may move; the bunny's body, ears, feet and tail MUST NOT. A loop MUST NOT change the picture more than four times a second. One quicker movement, such as a sip, MUST be over within 2 seconds and MUST NOT come more often than once every 5 seconds.
- **FR-005**: The movement MUST NOT cover the remaining time, the session's type, a button, or anything in the list or the settings, at any size.
- **FR-006**: When the system is set to reduce motion, nothing in a break MUST move. The drink in the cup MUST still go down with the time, in its nine steps, without the cup being lifted. A long break then shows today's still picture.
- **FR-007**: How full the cup is MUST show the share of the short break that has passed, without the paused time, also after a lock, sleep or restart, as the bubble does (FR-037 of the first spec). The steam and the dream may begin again at their start.
- **FR-008**: The animations MUST be decoration only: the remaining time and the kind of session MUST still be shown as text, as today (FR-040 of the first spec).
- **FR-009**: The animations MUST use only the colours that the break pictures already have, in the light and in the dark look.
- **FR-010**: When a break ends, or is skipped or reset, the movement MUST stop at once. Nothing new is shown or played at the end of a break: no end animation and no new sound.
- **FR-011**: The animations MUST keep the widget within the limit of the first spec (SC-008: less than 1% of the processor on a typical laptop), and MUST NOT cost anything while the widget is hidden.
- **FR-012**: The focus session, the waiting bunny and the popped gum MUST stay exactly as they are.

**Log question**

- **FR-013**: The log question MUST NOT let the user change the session's name, with the mouse or with the keyboard.
- **FR-014**: The log question MUST show what will be logged about the session besides the note: its type and its start and end times. They MUST be on the line under "Log this session?", as today (for example "Focus, 10:42 to 11:07"). The name field and its label MUST go away, so that only the note and the two buttons are below.
- **FR-015**: The note MUST be the only thing to type in the log question, and MUST be ready to type in when the question opens. It stays optional.
- **FR-016**: Log it MUST add the same entry as today: the session's type, real start time, real end time, name and note. The name MUST be the session's type. The format of the log file MUST NOT change, and files written by earlier versions MUST still be read.
- **FR-017**: A session MUST always be called by its type: "Focus", "Short break" or "Long break". Before it starts, the word under the clock MUST NOT be editable, with the mouse or with the keyboard, and MUST NOT react as if it were. The starting screen MUST otherwise look exactly as today, with the line under the word. Changing the time by clicking the clock stays.
- **FR-018**: Everything else about the log question MUST stay as it is: it comes after every session that ends or is skipped while the log is on; Enter means Log it and Escape means Skip it; Skip it asks "Skip without logging?"; the task list can be opened in its place; the next session waits for the answer; and the typed note survives a lock, a restart and quitting (FR-019 to FR-021 of the first spec).
- **FR-019**: The log question MUST NOT be taller than it is today.

### Key Entities

- **Session**: one focus or break run. It has no name of its own any more; it is called by its type.
- **Log entry**: type, start, end, name and note of a logged session. Unchanged; only the note is typed when the session is over.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a running break, the bunny's picture visibly changes at least once in any 10 seconds, so a look at the widget shows that the break is running and not waiting.
- **SC-002**: In a break that is waiting or paused, nothing but the clock changes on the widget, checked over 60 seconds.
- **SC-003**: With the system set to reduce motion, no movement is shown in 100% of a break.
- **SC-004**: The remaining time is fully readable during 100% of a break, at every offered size and in both looks.
- **SC-005**: During a running break the widget uses less than 1% of the processor on a typical laptop, as during a focus session.
- **SC-006**: Logging a finished session takes at most 2 user actions (optionally typing a note, then confirming), and the question has exactly one place to type.
- **SC-007**: 100% of new logged entries carry the session's type as their name, and a log file written by an earlier version is read without any change to it.
- **SC-008**: The log question takes no more room than today: the bunny is never taller with it than it is now.

## Assumptions

- **One animation per kind of break.** The user picks each one once, on the design page; they are not offered as a setting.
- **No setting to turn the animations off.** The system's reduced-motion setting is the switch, as for the bubble.
- **The log line stays the same.** A session is written with its type twice ("Focus · Focus"), as one without a name is today. Shortening that line would change the log file's format and is not part of this feature.
- **The cup is the same cup.** The user called it coffee; the first spec calls it tea. The drawing is not changed, only moved.
- **Breaks end as today.** The "Wake-up" sound and the notification stay; no end animation is added.
- **Out of scope**: moving the waiting bunny or the settings bunny, new sounds, other characters, a choice of animations in the settings, renaming a session after it has ended, changes to the log file's format.

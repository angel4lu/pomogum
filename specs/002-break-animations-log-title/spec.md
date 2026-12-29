# Feature Specification: Moving Breaks and a Fixed Session Title

**Feature Branch**: `002-break-animations-log-title`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "i want a small new add and an adjustment on repo - add of animation in break sessions to be animated just as focus sessions is animated with a growing bubble. i would suggest just minimal but animated like small coffe movements on short sessions and moving "zzz" on log sessions. for designing animations we could use impeccable and u can propose me 5 options per each. - about adjustment is about when asking for logs make title (type of session) not be able to edit cause its kind of useless, anything user want to state can me bone in notes input. also un can propose me 5 options for this small refactor as involves a little ui change as well"

## Design

Approved by the user on 2026-12-29, from Break animations and the log title (design page 36). The design pages are not part of this repository.

- **Short break**: option 5, Sip by sip.
- **Long break**: option 5, Dreaming, but only its Zs. The dream (the cloud with the tomato) was taken out on 2026-12-30, after trying the app.
- **Log question**: option A, Only the note.

One detail was changed after the choice: in Sip by sip, one wisp of steam stays until the cup is empty. In the first drawing the steam stopped halfway, and in a real break the bunny would then have stood still between two sips.

**Endings**, approved by the user on 2026-12-29, from Session endings (design page 37). The user chose the ones that repeat, so that the bunny keeps moving a little for as long as the log question is open.

- **A focus session ends**: option 5, Dripping and blinking.
- **A short break ends**: option 4, A look into the cup.
- **A long break ends**: option 5, Still drowsy.

Everything else keeps the look approved for the first spec (`specs/001-pomodoro-todo-widget/spec.md`). Where the page and this spec differ, this spec wins.

## Clarifications

### Session 2026-12-29

- Q: Can a session still be named before it starts? → A: No. A session is always called by its type, on the starting screen and in the log question. The starting screen keeps its look, with the line under the word.
- Q: How does the bunny move in a short break? → A: Sip by sip (option 5 of design page 36).
- Q: How does the bunny move in a long break? → A: Dreaming (option 5), later only its Zs, without the dream.
- Q: How does the log question show the session? → A: Only the note (option A): the name field goes away.
- Q: Should the bunny also move when a session ends? → A: Yes, for all three kinds of session: for example gum that drips after a focus session, and a bunny that tries to open its sleepy eyes after a long break. (This replaces "no end animation" in the first version of this spec.)
- Q: What does the bunny do when a focus session, a short break and a long break end? → A: Dripping and blinking (option 5 of design page 37), A look into the cup (option 4) and Still drowsy (option 5).
- Q: How long does an ending go on? → A: It repeats for as long as the log question is open, until the session is logged or skipped and the next session waits.
- Q: When does the bunny stand still? → A: While a session waits to be started, while a session is paused, and when the system is set to reduce motion.
- Q: What does the bunny show when a session ends with the log off and the system set to reduce motion? → A: What it shows today: the plain bunny after a break, the gum after a focus session. No still ending picture is shown for a few seconds.

## Changes to the first spec

This feature changes five things that the first spec says:

- FR-039 says that the tea and the nap "are still images". They move while the break runs (User Stories 1 and 2).
- FR-019 and Story 3 say that the log question shows "the editable session name". The name can no longer be changed there (User Story 3).
- FR-013 and Story 2 (its text, its test and scenarios 1 and 2) say that a session can be named before it starts, and an Edge Case says what happens to a name typed for a skipped session. Sessions can no longer be named (FR-017).
- FR-043 and Story 2 (scenario 9) say that the popped gum only stays on the bunny, and nothing is said about the end of a break. Each kind of session now has an ending (User Story 4).
- The Edge Case "System set to reduce motion" covers only the bubble. It now covers the breaks and the endings too (FR-006, FR-026).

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
4. **Given** a short break is running, **When** the user presses Skip or Reset, **Then** the movement stops at once and the widget continues as it does today. (When the break reaches its end, see User Story 4.)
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
3. **Given** a long break is running, **When** the user presses Skip or Reset, **Then** the movement stops at once and the widget continues as it does today. (When the break reaches its end, see User Story 4.)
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

### User Story 4 - See a session end on the bunny (Priority: P4)

Today a focus session ends with a pop and gum that sticks, and a break ends with nothing: the bunny keeps holding its cup or keeps napping while the log question waits. Now each kind of session has its own small ending: the gum drips and the bunny blinks, the bunny looks into its empty cup, and the bunny is still drowsy after its nap. The ending repeats, calmly, for as long as the log question is open. Once the question is answered and the next session waits to be started, the bunny stands still again.

**Why this priority**: It rounds off Stories 1 and 2 and needs them: the endings start from the empty cup and from the nap. The widget is complete without it.

**Independent Test**: Let a focus session, a short break and a long break each run to their end, once with the log on and once with it off, and check that each shows its ending, that it repeats until the log question is answered, and that the bunny then stands still. Skip a session and check that no ending is shown. Turn on reduced motion and check that nothing moves.

**Acceptance Scenarios**:

1. **Given** a focus session reaches its end, **When** the bubble has popped, **Then** the gum drips and the bunny blinks (FR-020), again and again, and the log question can be answered meanwhile.
2. **Given** a short break reaches its end, **When** the bunny has taken its last sip, **Then** it opens its eyes and, now and then, looks down into the empty cup and blinks (FR-021).
3. **Given** a long break reaches its end, **When** the user looks at the bunny, **Then** the Zs are over and the bunny is drowsy: its eyes are half open, fall shut and open halfway again (FR-022).
4. **Given** the log is off, **When** a session reaches its end, **Then** its ending plays once, and after that the next session waits with a bunny that stands still.
5. **Given** a session is skipped, **When** the log question or the next session appears, **Then** no ending is shown, as there is no pop today.
6. **Given** an ending is playing, **When** the user logs or skips the session, or starts the next one, **Then** the ending stops at once, nothing has to be waited for, and the next session waits with a bunny that stands still.
7. **Given** the system is set to reduce motion, **When** a session reaches its end, **Then** the bunny shows one still picture of its ending, without movement.

---

### Edge Cases

- **A session reached its end while the screen was locked, the computer was asleep or the widget was hidden**: the pop is not replayed, as today. If the log question is still open when the widget is seen again, the ending is moving.
- **The log question is left open for a long time**: the ending goes on calmly until the answer, also while "Skip without logging?" is asked.
- **"Show tasks" is used while the log question waits, or the settings are opened with the log off**: the ending goes on in the same way.

- **A break is paused in the middle of a movement** (for example with the cup at the bunny's mouth): the bunny goes back to its resting picture at once.
- **The widget comes back during a running break**, after a lock, sleep, crash or restart: the movement goes on. The cup is as full as the time that has really passed says.
- **The reduced-motion setting is changed while a break runs**: it applies at once.
- **A break of 1 minute or of 60 minutes**: the nine sips are spread over the whole break, whatever its length. The steam and the Zs look the same at every length.
- **The widget is hidden from the panel during a break**: nothing is drawn; when it is shown again, the movement goes on.
- **The settings are open during a break**: the bunny wears its glasses, as today, and the break keeps moving.
- **Dark look**: the animations use the dark look's colours. Zs float outside the bunny, so on a dark wallpaper they are as hard to see as today's still Zs; this feature does not change that.
- **A session was already named, or a log question was waiting, when the app is updated**: the name is dropped and the session is called by its type. The time and the typed note are kept.
- **The log file holds sessions that were named with an earlier version**: they stay as they are.
- **The log is off**: no question is asked, as today.

## Requirements *(mandatory)*

### Functional Requirements

**Breaks that move**

- **FR-001**: While a short break is running, the bunny's cup scene MUST move: steam rises from the cup, and nine times, spread evenly over the break, the bunny lifts the cup, drinks with pink cheeks and puts it down again. Each sip lowers the drink by one step, and the ninth empties the cup at the end of the break. Two wisps of steam rise at first, and one from the third sip on, until the cup is empty.
- **FR-002**: While a long break is running, the bunny's nap MUST move: Zs leave the bunny one after another, grow as they float up, and fade. This repeats about every 6 seconds.
- **FR-003**: The breaks MUST move only while they are running. A break that is ready but not started MUST show today's still picture: a full cup, or two Zs. A paused break MUST stand still in its resting picture: the cup held low, as full as it was and without steam, or two Zs.
- **FR-004**: The movement MUST be calm. Only the cup, the steam, the bunny's face, the Zs and what floats beside them may move; the bunny's body, ears, feet and tail MUST NOT. A loop MUST NOT change the picture more than four times a second. One quicker movement, such as a sip, MUST be over within 2 seconds and MUST NOT come more often than once every 5 seconds.
- **FR-005**: The movement MUST NOT cover the remaining time, the session's type, a button, or anything in the list or the settings, at any size.
- **FR-006**: When the system is set to reduce motion, nothing in a break MUST move. The drink in the cup MUST still go down with the time, in its nine steps, without the cup being lifted. A long break then shows today's still picture.
- **FR-007**: How full the cup is MUST show the share of the short break that has passed, without the paused time, also after a lock, sleep or restart, as the bubble does (FR-037 of the first spec). The steam and the Zs may begin again at their start.
- **FR-008**: The animations MUST be decoration only: the remaining time and the kind of session MUST still be shown as text, as today (FR-040 of the first spec).
- **FR-009**: The animations MUST use only the colours that the break pictures already have, in the light and in the dark look.
- **FR-010**: When a break is skipped or reset, its movement MUST stop at once. When it reaches its end, its ending follows (FR-021, FR-022).
- **FR-011**: The animations MUST keep the widget within the limit of the first spec (SC-008: less than 1% of the processor on a typical laptop), and MUST NOT cost anything while the widget is hidden.
- **FR-012**: The focus session, its pop and the waiting bunny MUST stay exactly as they are.

**Endings**

- **FR-020**: After the bubble has popped at the end of a focus session, the gum on the bunny MUST drip: a drip grows on its head, lets go and falls; then one on its ear does the same; then the one at its mouth stretches and pulls back. Meanwhile the bunny MUST blink now and then, and look up at the gum on its head. One round of drips takes about 7 seconds.
- **FR-021**: When a short break reaches its end, the bunny MUST open its eyes and keep holding the empty cup, and about every 5 seconds it MUST look down into the cup and blink.
- **FR-022**: When a long break reaches its end, the Zs MUST be over and the bunny MUST be drowsy: its eyes are half open, fall shut with one small z, and open halfway again, about every 6 seconds.
- **FR-023**: An ending MUST be shown only when a session reaches its full length while the widget is shown. A skipped session MUST NOT have one. If the session ended while the screen was locked, the computer was asleep or the widget was hidden, the ending starts when the widget is seen again, if the log question is still open.
- **FR-024**: An ending MUST NOT make the user wait: the log question appears as early as today, and answering it or starting the next session MUST stop the ending at once.
- **FR-025**: An ending MUST repeat for as long as the log question is open, also while "Skip without logging?" is asked or the task list is used in its place. When the session is logged or skipped, the ending MUST stop and the next session waits with a bunny that stands still. With the log off there is no question, so the ending MUST play one round, at most 10 seconds; then the next session waits with a bunny that stands still (after a focus session, with the gum on it, as today).
- **FR-026**: When the system is set to reduce motion, an ending MUST NOT move. The bunny then shows one still picture: the gum as it is today, open eyes above the empty cup, or half-open eyes. With the log off there is no question to show it beside, so the next session waits at once with the bunny of today: plain after a break, with the gum after a focus session.
- **FR-027**: The limits for the breaks hold for the endings too: calm (FR-004), nothing covered (FR-005), decoration only (FR-008), no new colours (FR-009), the same low cost (FR-011). The endings add no sound.

**When the bunny stands still**

- **FR-028**: While a session waits to be started and no log question is open, nothing on the bunny MUST move, apart from an ending that is playing its one round with the log off (FR-025). While a session is paused, nothing MUST move.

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
- **SC-003**: With the system set to reduce motion, no movement is shown in 100% of a break and of an ending.
- **SC-004**: The remaining time is fully readable during 100% of a break, at every offered size and in both looks.
- **SC-005**: During a running break the widget uses less than 1% of the processor on a typical laptop, as during a focus session.
- **SC-006**: Logging a finished session takes at most 2 user actions (optionally typing a note, then confirming), and the question has exactly one place to type.
- **SC-007**: 100% of new logged entries carry the session's type as their name, and a log file written by an earlier version is read without any change to it.
- **SC-008**: The log question takes no more room than today: the bunny is never taller with it than it is now.

- **SC-009**: An ending never delays the user: the log question can be answered, and the next session started, as soon after the end of a session as today.
- **SC-010**: With the log off, the bunny stands still at the latest 10 seconds after a session has ended.

## Assumptions

- **One animation per kind of break.** The user picks each one once, on the design page; they are not offered as a setting.
- **No setting to turn the animations off.** The system's reduced-motion setting is the switch, as for the bubble.
- **The log line stays the same.** A session is written with its type twice ("Focus · Focus"), as one without a name is today. Shortening that line would change the log file's format and is not part of this feature.
- **The cup is the same cup.** The user called it coffee; the first spec calls it tea. The drawing is not changed, only moved.
- **Sounds and notifications stay as they are.** The endings are silent; the pop and the "Wake-up" sound are played as today.
- **One ending per kind of session**, picked once on the design page, as for the breaks.
- **Out of scope**: moving the waiting bunny or the settings bunny, new sounds, other characters, a choice of animations in the settings, renaming a session after it has ended, changes to the log file's format.

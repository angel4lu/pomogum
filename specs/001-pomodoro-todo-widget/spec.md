# Feature Specification: Pomogum, a Focus Timer & Daily To-Do Desktop Widget

**App name**: Pomogum, chosen by the user on 2026-12-26. It names the gum and not the bunny, because later versions may add other creatures. **Logo**: A2 of round 3 (design page 30), a gum bubble in the shape of a bunny's head with tomato leaves.

**Feature Branch**: `001-pomodoro-todo-widget`

**Created**: 2026-11-16

**Status**: Draft

**Input**: User description: "A small always-on-top desktop widget that combines a daily to-do list organised in phases with a focus/break timer. Everything is written as plain Markdown files into the user's Obsidian vault, one file per day, which is the only place data is stored (no database). The widget shows today's list, lets the user plan tomorrow, and lets the user decide, at the end of every focus or break, whether that session is logged, with a name and an optional note."

## Approved Design

The look and behaviour were approved on 2026-12-25: Final look, version 10 (design page 20). The design pages are not part of this repository. Changed on 2026-12-26: phases were removed from this version. The list is now as in Final list (design page 23), but with the count at the end and softer titles, as in option 3 of Softer bold (design page 25); everything else is still as in version 10. Where the page and this spec differ, this spec wins.

A window prototype (since replaced by the app) passed on the user's desktop the same day: always on top, see-through, clicks passing around the bunny, dragging, fullscreen and position.

## Clarifications

### Session 2026-12-25

- Q: Should the to-do list and the timer be one window or two separate ones? → A: One window (recommended option, adopted at the user's request).
- Q: Does the widget have a character that reacts? → A: Yes; for the MVP, only a bunny blowing a bubblegum bubble that grows during the session and pops when the time is up.
- Q: Are the timer lengths fixed? → A: No; the defaults follow the Pomodoro Technique (25 min focus) and the user can change them.
- Q: Can a focus session be paused when something interrupts it? → A: Yes, Pause and Skip stay available, but each asks for confirmation in a pop-up first, so that interrupting a session is a deliberate choice. (Changed on 2026-12-26: Pause no longer asks; Skip and Reset do.)
- Q: Can the next session start while the log prompt is unanswered? → A: No; the prompt appears after every focus and break session, and the user must choose Log or Skip before the next one can start.
- Q: Can the user plan tomorrow in the MVP? → A: No; the MVP has no Tomorrow feature. Everything in the widget belongs to today. (This replaces "lets the user plan tomorrow" in the original input above.)
- Q: How does the bubblegum show that time is running out? → A: "Stretched thin" (option 3 of design page 10): the bubble grows until it covers the bunny's whole face, the gum gets thinner until it is see-through, the bunny's eyes widen and finally squeeze shut, and the popped gum stays on its face and ear until the log prompt is answered. (This extends the earlier answer about the character.)
- Q: Is saving to Obsidian required? → A: No. Saving is an optional feature called "Keep a log", off by default. The user connects any existing text or Markdown file, which may be in an Obsidian vault. On: today's tasks and logged sessions are saved in that file, and the log question is asked. Off: neither is saved, and nothing is asked. (This replaces "one file per day" and "the only place data is stored" in the original input, and limits the earlier answers about the log prompt to when the log is on.)
- Q: Are sessions shown with the tasks? → A: No; logged sessions appear only in the log file.
- Q: Can the time be changed for one session? → A: Yes; clicking the clock before starting changes that session only. The settings hold the defaults.
- Q: What is a session called if the user doesn't name it? → A: Its type: Focus, Short break or Long break.
- Q: Does skipping the log question ask for confirmation? → A: Yes: "Skip without logging?", with Go back preselected.
- Q: Does the widget open at login? → A: No; there is no such option.
- Q: How does the bunny look during breaks? → A: No gum: it drinks tea in a short break and naps in a long break.
- Q: Can the widget's size be changed? → A: Yes, in the settings. Everything scales together. (2026-12-26: more sizes than the first four, see FR-047.)
- Q: Can the settings scroll? → A: No, never. Only a long task list scrolls. A size at which the settings would not fit on the screen is not offered.
- Q: How is the app closed? → A: With a × at the top right of the main view. It always asks "Quit the app?" first, with Stay preselected and a red Quit button. The settings close with a back arrow, so × only ever means quit.
- Q: What does a click on the panel timer do? → A: It shows or hides the bunny. On Ubuntu's GNOME a single click always opens a menu, so there it is the first available menu entry, and a double click does it directly.

### Session 2026-12-27

- Q: Can a session be skipped, or the cycle started over, before a session is started? → A: Yes, with the same Skip and Reset, which until now did nothing while the timer was waiting. Skip goes to the next session, and a skipped focus session fills its square, because the widget can't know why it was skipped. Reset goes back to the first focus session of the cycle (FR-051).

### Session 2026-12-28

- Q: Can the task list be used while the log question is open? → A: Yes. The question still comes by itself, but "Show tasks" opens the list in its place. "Log this session?" stays on the tummy, with an Answer button where Start is. Answer or "Hide tasks" brings the question back. The next session still can't start before the answer. (Design page 35.)
- Q: What does Escape do while a task is being written? → A: It always stops the typing. In the line being typed in, the words are thrown away. If the keyboard is already elsewhere, the open line closes and its words are kept.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan and track today's tasks (Priority: P1)

The user opens the widget and sees today's date and an optional name for the day. They add tasks to one simple list, and tick them off as they finish them. If they turned on "Keep a log", every change is also saved to the text file they connected, where they can read it like any other note.

**Why this priority**: This is the core value: a daily to-do list that is always in view. On its own it is already a useful product, even without the timer.

**Independent Test**: Add a few tasks, complete some, and check their state in the widget. Then connect a file that already has other text in it, restart the widget, and check that the widget shows the same state, that the file contains the date, day name, tasks and completion times, and that its other text is unchanged.

**Acceptance Scenarios**:

1. **Given** the log is on and the file has nothing for today, **When** the user adds the first task, **Then** a section for today containing that task is added to the file, and the rest of the file is unchanged.
2. **Given** today has tasks, **When** the user marks a task done, **Then** the task shows as done with its completion time, in the widget and, if the log is on, in the file.
3. **Given** a done task, **When** the user marks it not done, **Then** its completion time is removed.
4. **Given** a list of 3 tasks, **When** all of them are done, **Then** the count at the end of the list reads "3/3" and is shown as complete.
5. **Given** the log is on and today has tasks, **When** the user closes and reopens the widget, **Then** the same tasks, order and completion states are shown.
6. **Given** the user types a day name, **When** they confirm it, **Then** it appears at the right of the date in the widget and, if the log is on, in the file.
7. **Given** the log is off and today has at least one task, **When** the user presses ×, **Then** the quit question warns that the tasks will be lost, and the app closes only if they press Quit.
8. **Given** the log is off and today has tasks, **When** the user connects a file, **Then** those tasks are saved in it, and anything the file already holds for today is kept too.

---

### User Story 2 - Run named focus and break timers (Priority: P2)

*(Changed by [002](../002-break-animations-log-title/spec.md): sessions can no longer be named; and each has an ending on the bunny.)*

The user can name what they are about to do, and starts a focus timer (25 minutes by default). While it runs, a bunny blows a bubblegum bubble that grows until the time is up and then pops. They can pause, resume, skip or reset it. When it ends they get a notification and sound, and the widget offers the next phase (a short or long break), which only starts when the user starts it. The timer works independently of the task list.

**Why this priority**: The timer is the second half of the product. It is useful even without logging (Story 3).

**Independent Test**: Start a focus session with a name, pause and resume it, let it end, and check that the notification appears and that a break is offered but not started automatically. Lock the screen during a session and check that the timer is still correct afterwards.

**Acceptance Scenarios**:

1. **Given** the timer is idle on a focus phase, **When** the user looks at the name field, **Then** it says "Focus" and can be edited; if it is left empty, it goes back to "Focus".
2. **Given** the timer is idle on a break phase, **When** the user looks at the name field, **Then** it says "Short break" or "Long break" and can be edited in the same way.
3. **Given** a session is running, **When** the user pauses, which happens at once, and later resumes, **Then** the remaining time and the bubble continue from where they were paused.
4. **Given** a focus session reaches zero, **When** it ends, **Then** the user gets a desktop notification and a sound, and the next phase is shown ready but not started.
5. **Given** the 4th focus session of a cycle ends, **When** the next phase is offered, **Then** it is a long break (15 min by default); after other focus sessions it is a short break (5 min by default).
6. **Given** a session is running, **When** the user presses Reset (and confirms it if it is a focus session), **Then** the same phase restarts from its full length and nothing is asked about logging.
7. **Given** a session is running, **When** the screen is locked, or the widget comes back after a crash or a restart of the computer, **Then** the session continues, and on return the remaining time is correct.
8. **Given** a focus session is running, **When** time passes, **Then** the bunny's bubble grows steadily from small at the start until it is slightly bigger than the bunny's face at the end, without touching the clock, and the gum becomes more see-through in steps.
9. **Given** a focus session reaches zero, **When** it ends, **Then** the bubble pops once, together with the notification and sound, and the gum stays on the bunny's face and ear until the log question is answered or, with the log off, until the next session starts.
10. **Given** the user changed the focus length to 30 minutes in settings, **When** the next focus session starts, **Then** it lasts 30 minutes.
11. **Given** a focus session is running or paused, **When** the user presses Skip or Reset, **Then** a pop-up asks them to confirm, with "Keep going" ("Go back" if paused) as the preselected choice, and a running timer keeps running until they confirm.
12. **Given** the confirmation pop-up is open, **When** the user chooses "Keep going" or presses Escape, **Then** the pop-up closes and the session is unaffected.
13. **Given** a break is running, **When** the user presses Pause, Skip or Reset, **Then** it happens immediately, without a pop-up.
14. **Given** a focus session is in its last fifth, **When** the user looks at the bunny, **Then** its widened eyes are visible through the thin gum, and the remaining time is still fully readable below the bubble.
15. **Given** a focus session is running, **When** 10 seconds remain, **Then** the bubble shivers and the bunny squeezes its eyes shut until the pop.
16. **Given** the timer is idle and the default focus length is 25 minutes, **When** the user clicks the clock, types 40 and presses Start, **Then** this session lasts 40 minutes and the next focus session is 25 minutes again.
17. **Given** a short or long break is the current session, **When** the user looks at the bunny, **Then** it is drinking tea (short) or napping (long), without gum.
18. **Given** a short or long break is ready but not started, **When** the user presses Skip, **Then** the next focus session is ready at once, and nothing is asked or logged.
19. **Given** a focus session is ready but not started, **When** the user presses Skip, **Then** its square is filled, nothing is asked or logged, and a break is ready: a long one if four squares are now filled, otherwise a short one.
20. **Given** at least one square is filled and a session is ready but not started, **When** the user presses Reset, **Then** "Start over?" appears with Go back preselected. Confirming empties the squares and makes the first focus session ready; Go back (or Escape) changes nothing.
21. **Given** the first focus session of a cycle is ready with no square filled, **When** the user looks at Reset, **Then** it is not available, because there is nothing to start over.
22. **Given** a break is running, **When** the user presses Reset twice, **Then** the first press makes the same break ready again and the second one asks "Start over?".

---

### User Story 3 - Decide whether each session is logged (Priority: P3)

*(Changed by [002](../002-break-animations-log-title/spec.md): sessions can no longer be named; the log question only asks for the note.)*

When "Keep a log" is on and a focus or break session ends (or is skipped), the widget asks "Log this session?". The user can edit the name, add an optional note, and press Log it, or press Skip it and confirm to log nothing. With the log off, nothing is asked. Logged sessions appear in the log file, under that day, as a chronological list with real start and end times, so overruns and pauses are visible from the times alone.

**Why this priority**: Logging turns the timer into a record of the day, but it builds on Stories 1 and 2.

**Independent Test**: With the log on, end one session and log it with a note, end another and skip it, then check that only the first appears in the file with correct start/end times, name and note. Turn the log off, end a session, and check that nothing is asked.

**Acceptance Scenarios**:

1. **Given** the log is on, **When** a session ends or is skipped, **Then** the log question shows the session name (editable), an empty note field, and Log it and Skip it.
2. **Given** the log question is open, **When** the user presses Log it (or Enter), **Then** an entry with type, actual start, actual end, name and note is added to the section of the day the session started.
3. **Given** the log question is open, **When** the user presses Skip it (or Escape), **Then** "Skip without logging?" appears with Go back preselected. Confirming writes nothing and makes the next session ready; Go back (or Escape) returns to the question with the typed text kept.
4. **Given** the log question is open, **When** the user tries to start the next session (also from the panel menu), **Then** it does not start until the question is answered.
5. **Given** a session was paused for 10 minutes, **When** it is logged, **Then** the start and end times show the full real time span.
6. **Given** the log prompt is open, **When** the screen is locked, or the widget is closed and opened again, **Then** the question is still there afterwards with the same session details.
7. **Given** the log is off, **When** a session ends or is skipped, **Then** nothing is asked and the next session is ready to start.
8. **Given** the log question is open, **When** the user presses "Show tasks", **Then** the list opens and can be used, with "Log this session?" and Answer on the tummy. Answer or "Hide tasks" returns to the question with the typed text kept.

---

### User Story 4 - Keep the widget present but unobtrusive (Priority: P4)

The widget floats above other windows. The bunny is see-through around its outline, with no box. The user can close the list (bunny, timer and controls only) or open it: the bunny's tummy stretches to hold the tasks. A gear opens the settings. The widget remembers where it was placed, follows the system light/dark appearance (or a manual override), and sits in the system panel/tray as its logo, with the remaining time in its menu.

**Why this priority**: These behaviours make the widget pleasant all day, but Stories 1–3 deliver value without them.

**Independent Test**: Place the widget, open and close the list, change the size and the system theme, restart, and check that position, list, size and theme are correct and that the panel menu works while another app has focus.

**Acceptance Scenarios**:

1. **Given** another application is focused, **When** the user works in it, **Then** the widget stays visible above it.
2. **Given** an application is in fullscreen, **When** it is active, **Then** the widget does not cover it.
3. **Given** the list is open, **When** the user closes it, **Then** only the bunny, the timer, the session name, the cycle squares and the controls are shown.
4. **Given** the user moved the widget, changed its size and opened the list, **When** the widget is closed and opened again, **Then** it reopens in the same position and size with the list open.
5. **Given** theme mode "follow system", **When** the system switches between light and dark, **Then** the widget follows.
6. **Given** a session is running, **When** the user opens the menu of the logo in the system panel/tray, **Then** the remaining time is shown, and clicking the logo shows or hides the widget, directly or through the first available entry of its menu.
7. *Removed on 2026-12-26 (system-wide shortcuts).*
8. **Given** the user opens the settings, in any log state and at any offered size, **When** they look at them, **Then** every setting is visible at once without a scroll bar.
9. **Given** a session is running and the settings are open, **When** the user closes them (with the back arrow, the gear or Escape), **Then** the previous view returns and the session has kept running.
10. **Given** more tasks than fit, **When** the list is open, **Then** the bunny stops growing at its limit and only the task list scrolls.
11. **Given** the main view, **When** the user presses ×, **Then** "Quit the app?" appears with Stay preselected and a text saying what would be stopped or lost. Stay (or Escape) returns to where they were; Quit closes the app completely.

---

### Edge Cases

- **Day boundary while a session runs**: the session continues; when it is logged, it goes into the section of the day it started.
- **Working after midnight**: before the configured day start time (default 04:00), the widget still shows the previous calendar date as "today".
- **Computer asleep when a session ends**: on wake, the session is shown as ended at its scheduled end time, and the log question appears if the log is on.
- **Log file missing or not writable**: the widget shows "Can't find your log file", keeps working, retries, and saves everything once the file is back. It never creates a replacement file. The quit question warns if something is still unsaved.
- **Today's section was edited outside the widget and can no longer be understood**: the widget does not overwrite it; it shows an error and keeps the tasks in the widget.
- **The file is changed by another program while the widget saves**: the widget reads the new version and saves again on top of it, so the other change is kept.
- **Log turned off during the day**: what was already saved stays in the file; the tasks stay in the widget until it is closed or the day ends. An open log question closes without logging.
- **Log on but no file chosen yet**: works as if the log were off, and the settings ask for a file.
- **The widget is moved to a smaller screen**: if its size no longer fits, it uses the largest size that does.
- **Today's section was written by an earlier version, with phases**: all its tasks are kept in one list, in the same order; the phase names go away with the next change. Sections of earlier days keep their phases.
- **Words are still in the new-task line when the list is closed or replaced**: they become a task, so they are not lost.
- **Empty task text or empty day name**: empty task text is not saved; an empty day name goes back to "My day".
- **Focus session reaches zero while the confirmation pop-up is open**: the pop-up closes and the session ends normally.
- **Pause chosen in the panel menu while the widget is hidden**: the session pauses at once and the widget stays hidden; the panel/tray shows that it is paused.
- **Session ends while the quit question is open**: the quit question closes and the session ends normally.
- **Quitting while the log question is open**: the log question, with what was typed, is there again the next time the app opens.
- **Quitting during a session**: the session stops and is not logged; the next time, the same type of session is ready from its full length. This differs from a crash, restart or logout, after which the session continues (FR-017).
- **Settings opened while a session ends**: if the log is on, the log question replaces the settings; if it is off, the settings stay open and the next session is ready.
- **Timer lengths changed while a session runs**: the running session keeps its length; the new lengths apply from the next session.
- **Session ended while the screen was locked or the computer asleep**: the bubble is shown already popped, with the gum on the bunny's face and ear; the pop is not replayed.
- **System set to reduce motion**: the bubble changes size and thickness without animation, does not shiver, and the pop is shown as a still image. *(Changed by [002](../002-break-animations-log-title/spec.md): this now also covers the breaks and the endings.)*
- **Trying to start a session while the log prompt is open**: not possible; the question must be answered first (see Story 3).
- **Skip or Reset while the popped gum is still on the bunny's face**: the gum goes away.
- **Name or time typed for a session that is then skipped before it starts**: both are forgotten; the next session has its default name and length.
- **Start chosen in the panel menu while "Start over?" is open**: the question closes, nothing is reset, and the waiting session starts.

## Requirements *(mandatory)*

### Functional Requirements

**Day & tasks**

- **FR-001**: The widget MUST show only today's list. No other day can be viewed or planned in the widget.
- **FR-002**: The widget MUST show the day's date and an editable day name (default "My day"), aligned to the right, at the top of the list.
- **FR-003**: "Today" MUST be determined by a configurable day start time (default 04:00): times before it belong to the previous date. At that time the widget MUST switch to the new day automatically.
- **FR-004**: Today's tasks MUST be one simple list. (Phases were removed from this version on 2026-12-26.)
- **FR-005**: The list MUST end with an empty line that is always ready to type a new task in; Enter MUST add the task and leave the line ready for the next one.
- **FR-006**: Users MUST be able to add, edit, delete and reorder tasks.
- **FR-007**: Users MUST be able to mark a task done or not done. Marking it done MUST record the completion time; marking it not done MUST clear it.
- **FR-008**: While there are tasks, the list MUST show one count (done/total) at the end of the list, on the line for a new task, and show it as complete when all tasks are done. While the list is closed, the same count MUST be under the button that opens it. (Closed count added after the user tried version 0.1.)
- **FR-010**: Unfinished tasks MUST NOT be carried over to the next day; each new day starts with an empty list. Logged sessions MUST NOT be listed with the tasks.
- **FR-009**: The main view MUST have a × that quits the app. It MUST always ask "Quit the app?" first, with Stay preselected (Escape = Stay) and Quit in red, the only use of red. The question MUST say if a session will stop, and if tasks or changes will be lost because the log is off or its file can't be reached. The timer MUST keep running until Quit is pressed. Quitting from the panel/tray MUST ask the same question.

**Timer**

- **FR-011**: The timer MUST support focus, short break and long break phases, with a long break after every 4th focus session. Default lengths are 25, 5 and 15 minutes. The user MUST be able to change each length in whole minutes: focus 5–60, short break 1–15, long break 5–60. Changes apply from the next session. Before a session starts, clicking the clock MUST let the user change the length of that session only, within the same limits.
- **FR-012**: The timer MUST support Start, Pause/Resume, Skip and Reset.
- **FR-013**: A session's name MUST default to its type ("Focus", "Short break" or "Long break") and be editable. An empty name MUST go back to the default. *(Changed by [002](../002-break-animations-log-title/spec.md): a session is always called by its type and can't be named.)*
- **FR-014**: The timer MUST NOT start the next phase automatically; it MUST show the next phase ready and wait for the user.
- **FR-015**: When a session ends, the widget MUST show a desktop notification and play its own sound (FR-050).
- **FR-016**: While a session is running or paused, Skip MUST, once confirmed where FR-041 requires it, end the current session and continue as if it had ended (log question if the log is on, then next phase). Reset MUST, once confirmed where FR-041 requires it, restart the current phase from its full length without a log prompt.
- **FR-017**: The timer and any pending log prompt MUST survive screen locking, sleep, crashes, and restarts of the computer or the desktop session, without losing time accuracy.
- **FR-018**: The timer MUST be independent of the task list: sessions are not attached to tasks.
- **FR-044**: The widget MUST show four small squares, filled for each focus session completed towards the next long break, with a tooltip that explains them.
- **FR-051**: While a session is ready but not started, Skip MUST make the next session ready at once, without asking, logging or writing anything to the log file. A skipped focus session MUST fill its square, as one skipped after it started does, because the widget can't know why it was skipped; the fourth one leads to a long break. Skipping a long break MUST empty the squares, as finishing it does. Reset MUST start the cycle over: the first focus session ready with its default name and length, and all squares empty. It MUST first ask "Start over?" in the same pop-up as FR-041, with "Go back" preselected, and MUST NOT be available when no square is filled. Neither MUST change tasks or logged sessions, or start a session. A double click MUST NOT skip two sessions.

- **FR-041**: During a focus session, running or paused, Skip and Reset MUST each show a confirmation pop-up inside the widget, with the list open or closed. The choice that changes nothing MUST be preselected ("Keep going", or "Go back" while paused), and a running timer MUST keep running until the user confirms. Pause and Resume, and Skip and Reset during breaks, MUST NOT ask for confirmation.

**Character**

- **FR-037**: The widget MUST show a bunny blowing a bubblegum bubble. During a focus session the bubble's size MUST reflect the share of the session that has elapsed (paused time excluded, so the bubble stays still while paused), including after a lock, sleep or restart.
- **FR-038**: When a focus session reaches its full length, the bubble MUST pop once. Reset MUST return it to its starting size, and Skip MUST remove it without a pop and without leaving gum on the bunny.
- **FR-039**: Outside focus sessions (idle or break), the bunny MUST be shown without a bubble. The popped gum (FR-043) is not a bubble. The bunny MUST drink tea during short breaks and nap during long breaks; both are still images. *(Changed by [002](../002-break-animations-log-title/spec.md): they move while the break runs.)*
- **FR-040**: The bunny MUST be decorative only: the remaining time and phase MUST also be shown as text, in the widget or, while the settings are open, in the panel/tray. Animations MUST respect the system's reduced-motion setting.
- **FR-042**: The bubble and the bunny MUST signal that a focus session is close to its end. At full size the bubble MUST be slightly bigger than the bunny's face, and it MUST never cover the remaining time. The gum MUST become more see-through in steps: slightly from just over half of the session, and clearly from 80%, when the bunny's eyes also widen. In the last 10 seconds the gum MUST be at its thinnest, the bubble MUST shiver, and the bunny MUST squeeze its eyes shut. The bubble MUST NOT shiver at any other time, or while paused.
- **FR-043**: After the pop, the gum MUST stay on the bunny's face and one ear until the log question is answered or, with the log off, until the next session starts or the waiting one is skipped or reset. *(Changed by [002](../002-break-animations-log-title/spec.md): each kind of session now has an ending; the gum drips.)*

**Session logging**

- **FR-019**: When the log is on and a session ends or is skipped, the widget MUST ask "Log this session?" with the editable session name, an optional note, and Log it and Skip it (Enter = Log it, Escape = Skip it). Skip it MUST ask "Skip without logging?" with Go back preselected. The question MUST NOT block the task list: the list can be opened in its place, and meanwhile the main view MUST keep showing that the question waits, with a button that returns to it. (Changed 2026-12-28.) *(Changed by [002](../002-break-animations-log-title/spec.md): only the note can be typed.)*
- **FR-020**: Log it MUST add an entry with the session type, actual start time, actual end time, name and note to the section of the day the session started. A confirmed Skip it MUST write nothing.
- **FR-021**: When the log is on, the question MUST appear after every focus and break session that ends or is skipped. The next session MUST NOT start until it is answered; it MUST NOT close or expire on its own while the log stays on. When the log is off, the question MUST NOT appear.
- **FR-022**: Sessions MUST NOT record interruption reasons or pause counts; pauses and overruns are only visible through the start and end times.

**Keep a log**

- **FR-023**: "Keep a log" MUST be optional and off by default. When it is off, tasks and sessions MUST NOT be saved anywhere. When it is on, today's tasks and logged sessions MUST be saved in the connected file and nowhere else.
- **FR-024**: The user MUST connect an existing text or Markdown file, anywhere on the computer. The widget MUST NOT create, rename or move it.
- **FR-025**: The file MUST contain one section per day with content, between a start mark and an end mark that carry the date. A section MUST contain the date, the day name, the tasks in order, each task's done state and completion time, and the logged sessions in chronological order. It MUST be readable in any text editor, and in Obsidian without plugins.
- **FR-026**: Every change MUST be saved automatically, within 1 second, while the log is on.
- **FR-027**: The widget MUST read today's section at startup, when a file is connected and when the day changes. Connecting a file that already has a section for today MUST keep both its content and the widget's current tasks.
- **FR-028**: The widget MUST only change the section between a day's two marks. Everything else in the file MUST stay exactly as it was, including edits made while the widget runs. Editing inside the marks is not supported, and the widget MUST NOT overwrite a section it cannot understand (see Edge Cases).
- **FR-029**: A write MUST never leave the file half-written, even if the computer crashes during the save.

**Widget presence**

- **FR-030**: The widget MUST stay above normal application windows and MUST NOT cover fullscreen applications.
- **FR-031**: The widget MUST be a single window in the shape of the bunny, see-through around it, that contains the timer, the to-do list and the settings. The list MUST open and close, and the bunny's tummy MUST stretch to hold it. Clicks outside the bunny's outline MUST reach whatever is behind.
- **FR-032**: The widget MUST be movable by dragging, up until its head touches the top panel, also after it was hidden and shown again, and MUST remember its position, size and whether the list was open between restarts.
- **FR-033**: The widget MUST offer light and dark appearances, following the system setting by default, with a manual override.
- **FR-034**: The widget MUST show its logo in the system panel/tray, grey while a session is paused, with the remaining time in its menu and tooltip. (Changed 2026-12-26: the user first chose a bunny face over a number, which was too small to read, and then the logo.) Clicking it MUST show or hide the widget or, where the desktop always opens a menu on a click (such as Ubuntu's GNOME), open a menu whose first available entry does so; a double click MUST then do it directly.
- **FR-035**: *Removed on 2026-12-26: no system-wide keyboard shortcuts in this version.*
- **FR-036**: The settings MUST contain: Keep a log and its file; appearance (System, Light, Dark); size; sounds and tick; default focus, short break and long break lengths; and day start time.
- **FR-045**: The settings MUST look clearly different from the main view: a "Settings" title, the bunny's glasses (hidden while it has gum) and a back arrow, without the timer, Start, Skip, Reset, squares or the quit ×. The back arrow, the gear and Escape MUST return to the previous view. A running session MUST continue.
- **FR-046**: The settings MUST always be shown whole, without a scroll bar.
- **FR-047**: The widget MUST offer every size from 60 to 150% (default 100) at which all bunny pixels are equally large, scaling everything together. Which ones these are depends on the screen, for example 63, 75, 88, 100 and 113%. A size MUST NOT be offered if the settings would not fit in the free screen height at that size.
- **FR-048**: With the list open, the bunny MUST grow with its tasks up to 2.5 times its width or 95% of the free screen height, whichever is smaller. Beyond that, only the task list MUST scroll.
- **FR-049**: The settings MUST offer a tick sound, off by default: one short "Pixel" tick per second, while a focus session or a break is running (not while paused). (Added 2026-12-26; breaks tick too since the user tried version 0.1.)
- **FR-050**: The widget MUST play one short pixel sound, chosen by the user on 2026-12-26 from Logo, sounds and names (design page 31), when: a focus session reaches its full length ("Pop and plop", together with the pop), a break reaches its full length ("Wake-up"), a session starts ("Blip"; not on Resume), and a task is ticked off ("Bloop"; not when unticked). Skip and Reset MUST be silent. The settings MUST offer to turn all sounds off, on by default; the widget is then completely silent, the tick included.

### Key Entities

- **Day**: one logical day (based on the day start time). Has a date, a name, an ordered list of tasks, and logged sessions. Saved as one section of the log file when the log is on.
- **Task**: a short text with a done state and, when done, a completion time.
- **Session**: one focus or break run. Has a type, a name, a planned length, and an actual start and end. Becomes a **Log entry** (type, start, end, name, note) only if the user chooses to log it.
- **Timer state**: the current phase, position in the 4-focus cycle, planned length, remaining time, paused/running state, session name, and any pending log question. Kept only so the timer survives locks, crashes and restarts; it is not user data.
- **Settings**: whether the log is on, the log file, day start time, default timer lengths, appearance, size, sounds and tick on or off, last window position, and whether the list was open.

#### Illustrative section of the log file

Shows the content required by FR-025; the exact formatting is decided during planning.

```markdown
<!-- bunny 2026-12-25 -->
## Fri 25 Dec 2026: Thesis chapter 2

### Tasks
- [x] Read the three key papers ✅ 10:42
- [ ] Summarise findings
- [ ] Buy coffee

### Sessions
- 09:00-09:25 · Focus · Key papers · finished paper 1
- 09:25-09:31 · Short break · Short break
<!-- /bunny 2026-12-25 -->
```

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A user can add a task in under 5 seconds from the moment the widget is visible.
- **SC-002**: Logging a finished session takes at most 2 user actions (optionally typing a note, then confirming).
- **SC-003**: With the log on, 100% of task changes and logged sessions appear in the file within 1 second and survive closing the widget, and 100% of the text outside the widget's sections is unchanged.
- **SC-004**: After a screen lock, sleep or restart of the widget, the remaining timer time differs from the real elapsed time by no more than 1 second in 100% of tests.
- **SC-005**: The timer stays within 1 second of real time over a 25-minute session.
- **SC-006**: The log file reads correctly in a plain text editor, and in Obsidian with no plugins installed.
- **SC-007**: The widget stays visible above other application windows in 100% of normal (non-fullscreen) use.
- **SC-008**: Running all day, the widget does not noticeably slow the computer: while a timer runs or the widget is idle, it uses less than 1% of the processor on a typical laptop.
- **SC-009**: All settings are visible without scrolling at every offered size, on screens from 768 pixels high.

## Assumptions

- **Single user, single computer.** No accounts, sync or sharing; syncing the log file (if any) is handled by the user's own tools.
- **Target desktops.** Primarily Linux desktops (GNOME and KDE Plasma on Wayland); other operating systems are welcome but not required for this version. The technology choice is made at planning time.
- **Obsidian is optional.** The log is a normal text file; Obsidian is one way to read it.
- **Smallest screen**: 768 pixels high, with at least 735 free for windows. At 75% the widget is then at its smallest.
- **Deliberate deviations from the Pomodoro Technique**: the original technique does not allow pausing and does not count interrupted sessions. This widget allows pausing, and a skipped focus session counts towards the long break, even if it never started, and can be logged if it did. A break can also be skipped before it starts (FR-051). The confirmation pop-up (FR-041) is there to discourage interruptions.
- **The long-break interval is fixed** at every 4 focus sessions; only the three lengths are configurable.
- **Out of scope for this version**: phases or other groups of tasks, planning tomorrow or any other day, calendar or history browsing, carry-over of tasks, filters, tags, priorities, task estimates, per-task pomodoro counters, links between sessions and tasks, interruption tracking, end-of-day summaries, adjustable opacity, other characters, character reactions beyond those in FR-037 to FR-043 (such as cheering when a task is done), opening at login, a view of logged sessions in the widget, editing the widget's sections outside the widget.

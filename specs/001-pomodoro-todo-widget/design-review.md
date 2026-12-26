# Design comparison

The built app next to [the approved page](../../docs/design/20-final-look-quit-button.html), at the same size, with the same tasks.

## Story 1: tasks and log (2026-12-25, light)

| View | Result |
|---|---|
| Closed, list, adding a task | Same |
| Editing a phase, deleting a phase | Same, after fixing the space above and the height of Delete |
| Settings, log on and off | Same for Log and Day. Look and Default minutes come with their stories |
| Log file missing | Same, after fixing the line spacing |
| Quit question | Same. The clock above it comes with story 2 |

Also checked: bunny pixels of 6 and 7 screen pixels, settings without a scroll bar, a list of 40 tasks scrolling.

Differences on purpose:
- The space for the clock is empty until story 2.
- After adding tasks, Escape puts the focus back on + (the page lost it).
- If the log file disappears while the quit question is open, pressing Quit first shows the new warning; pressing it again quits.
- Changed after the user tried it: without phases the tasks are a simple list with "Add a task"; "No phase" only appears next to phases, when it has tasks.

## Story 2: timer (2026-12-25, light)

| View | Result |
|---|---|
| Ready, running, paused | Same |
| Bubble at 50% and 86%, last 10 seconds, gum left on the face | Same |
| Short break | Same |
| Pause question, quit during a session | Same |
| Settings with Default minutes | Same. Look comes with story 4 |

Measured in the invisible GNOME session: 0.2% of one processor core during focus (limit: 1%), about 5% in the last 10 seconds, while the bubble shivers. After `kill -9`, the remaining time is exact. Reduced motion follows GNOME's setting.

Not checked yet: real sleep of the computer (only simulated), and hearing the sound.

Differences on purpose:
- Gum that would be cut by the edge of the window is left out while it flies.
- The explanation of the four squares is a pixel box instead of the browser's tooltip.

## Story 3: log question (2026-12-25, light)

| View | Result |
|---|---|
| "Log this session?" with gum on the face | Same |
| "Skip without logging?" | Same |
| Quit while the question is open | Same |

Also checked in the invisible GNOME session: the question and the typed note come back after quitting with × and after `kill -9`, and one logged session appears once in the file, with the existing notes unchanged.

Not checked yet: starting with the shortcut while the question is open (quickstart check 10). The shortcuts come with story 4; the timer itself already refuses to start.

## Change: one simple list (2026-12-26, light)

Compared with [the final list](../../docs/design/23-final-list.html), which replaces the list of version 10.

| View | Result |
|---|---|
| The list with the count, all done, empty day | Same |
| Editing a task | Same |
| Typing a new task | Same |

Also checked in the invisible GNOME session, with a copy of a real file from before the change: today's tasks and sessions are kept and only the `#### No phase` line goes away; an earlier day with phases stays byte for byte the same.

Differences on purpose:
- The dots of the empty tick box are square, like every other pixel (the browser draws them round). Same number, size and places, after fixing two missing corners the user noticed.
- Words still in the new-task line when the list closes become a task.

### Later the same day: count at the end, softer titles

Compared with option 3 of [Softer bold](../../docs/design/25-softer-bold.html): the list, typing a task, all done and the settings are the same (Look comes with story 4). The title of the "missing file" message uses the same soft bold.

### Questions during a focus session (2026-12-26, asked by the user)

On purpose different from version 10: Pause happens at once. "Reset this session?" looks like "Skip this session?". While paused, the preselected button says "Go back" instead of "Keep going", because the session stays paused.

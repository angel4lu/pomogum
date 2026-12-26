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

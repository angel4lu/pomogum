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

## Story 4: presence (2026-12-26, light and dark)

| View | Result |
|---|---|
| Settings with Look, light and dark at 100% | Same, with the softer titles chosen later |
| Settings at 75% and 125%, light and dark | In proportion, everything visible, no scroll bar |
| Main view in dark | The approved dimmed bunny |

The panel icon first showed the minutes; the user chose a plain bunny face instead (option B of `docs/design/27-sound-icon-logo-name.html`).

Also checked in the invisible GNOME session: "System" follows the desktop at once; 150% isn't offered where the settings wouldn't fit, and is used when the screen's scale changes; place, size and open list after a restart; the panel menu; both shortcuts from another app, also after a restart; Ctrl+Alt+P with an open log question shows the question and starts nothing (quickstart check 10). The settings never scroll, tested with the log on, off, without a file and with a missing file. A running session used 0.16% of one processor core, measured for 25 seconds.

Found and fixed: the bunny covered fullscreen apps. The earlier note that it stays behind them was wrong. It now steps aside and comes back afterwards.

Not checked yet: the user's own desktop (quickstart checks 11 to 15), a real film in fullscreen, two screens, and KDE.

### After the user tried it (2026-12-26)

Fixed: the settings were sometimes cut off after a change of size (about 1 in 14 times in the test session; 24 quick changes in a row are right now), and a scroll bar flashed while the list opened. Shortcuts removed. More sizes: 63, 75, 88, 100 and 113% on a screen like the user's, all without a scroll bar.

### Name, logo and sounds (2026-12-26)

The app is called Pomogum, with logo A2. Sounds as chosen on [page 31](../../docs/design/31-logo-sounds-names.html): Pop 4, Break 2, Start 1, Task 2, and the Pixel tick.

Different from the picture on page 31, on purpose: the line with "Sounds" and "Tick" is in the part "Look and sound" instead of under its own title "Sound", and the space above the dividers in the settings is 14 px instead of 18. With its own title, the settings would no longer fit at 113% on the user's screen. While Sounds is off, Tick is dimmed.

Checked by recording the app in a private sound server: start, one tick per second of the clock, the pop when the time is up, start, and the end of the break. A running session with the tick on used about 0.1% of one processor core, measured for 25 seconds.

After the user tried it: the logo replaced the bunny face in the panel, and the choices in "Look and sound" now stand in shared columns that fill the width. In a normal session the tick was recorded at one per second.

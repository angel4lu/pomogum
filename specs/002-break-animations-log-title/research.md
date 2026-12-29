# Research: Moving Breaks and a Fixed Session Title

**Date**: 2026-12-29. "Checked here" means it was tried on the user's computer: Ubuntu 26.04, GNOME on Wayland. The technology is the one of the first feature (Qt 6, C++ core, QML interface); nothing new is added.

## 1. Who counts the time of an animation

- **Decision**: The drawing code gets one number, the *step*: which picture of the loop to draw. Step -1 is the still picture. A small QML part counts the steps with one timer; the C++ drawing knows what each step looks like.
- **Rationale**: The drawing stays a plain function from numbers to a picture, so every step can be compared with a picture from the design page, as the bubble is today. The counting is a few lines and can be tested with the keyboard-only interface tests.
- **Alternatives**: Qt's own animations on separate parts (cup, steam, Zs as separate items): the bunny is one small image that also gives the window its outline, so separate items would need their own outlines. A timer inside the C++ picture: harder to stop for paused, hidden and reduced motion, which the QML side already knows.

## 2. Where the pictures come from

- **Decision**: The steps are ported from design pages 36 and 37, and the tests compare them pixel by pixel with pictures exported from those pages, in the light and the dark look.
- **Rationale**: Checked here: the tea, the nap and the gum exported from page 37 are the same as today's reference pictures, with 0 different pixels in both looks. So the pages and the app draw the same bunny, and their frames can be used as they are.
- **Consequence**: `docs/design/export-reference.mjs` (kept locally, like the design pages) learns to export frames from pages 36 and 37. Only the exported PNG files go into the repository, as today.

## 3. One pace for each loop

- **Decision**: Each loop has one pace, and the picture changes only on its ticks:

  | Loop | Pace | Length |
  |---|---|---|
  | Steam (short break) | 400 ms | 10 steps, 4 s |
  | Zs (long break) | 600 ms | 10 steps, 6 s |
  | Dripping and blinking (after focus) | 300 ms | drips 24 steps (7.2 s), eyes 20 steps (6 s) |
  | A look into the cup (after a short break) | 250 ms | 20 steps, 5 s |
  | Still drowsy (after a long break) | 400 ms | 15 steps, 6 s |

- **Changed from the design page**: on page 37 the blinking had its own pace (250 ms) beside the drips (300 ms). In some seconds the picture then changed five or six times, more than FR-004 allows (four). The eyes now keep the pace of the drips: a blink lasts 300 ms instead of 250, and comes every 6 seconds instead of every 5. Page 37 was updated on 2026-12-29 to show this. The user agreed on 2026-12-29.
- **Rationale**: One timer, one counter, and FR-004 holds in every second, not only on average.
- **Alternatives**: Two timers (breaks FR-004 now and then). Dropping the blinking (the user chose option 5 because it has both).

## 4. When the bunny sips

- **Decision**: Sip number *k* (1 to 9) starts 2 seconds before *k* ninths of the break are over. The sip takes 1.2 seconds (cup up, drink, cup down); then the drink is one step lower.
- **Rationale**: The ninth sip must be finished when the break ends (FR-001), and the ending starts with the empty cup. The timer already tells the remaining seconds, so no new clock is needed.
- **The level is never counted**: it is calculated from the remaining time, like the bubble. After a pause, a lock, sleep or a restart it is right at once, without replaying missed sips (FR-007).
- **A sip is only played** when exactly one new sip is due while the break is running, the widget is seen and motion is allowed. In every other case the drink just goes down. This also gives FR-006 (reduced motion).
- **Alternatives**: Sipping exactly at each ninth: the last sip would be cut off by the end of the break.

## 5. Knowing that a session reached its end

- **Decision**: The timer tells whether the session in the log question ran its full length (`complete`). It is read from what is already saved: a session that ended by itself has no time left, a skipped one has.
- **Rationale**: The ending must come back after a restart while the log question is open (FR-023), and a skipped session must not get one. No new saved field is needed.
- **With the log off** there is no question, so the interface remembers the end only for one round of the ending, and only if the widget was seen at that moment (FR-025).
- **With the log off and reduced motion** a break ends as it does today: the plain bunny waits at once. A still "ending picture" for a few seconds would be a change that tells nothing. After a focus session the gum stays, as today. The user confirmed this on 2026-12-29, and FR-026 now says it.

## 6. "Hidden" also means a locked screen

- **Decision**: The loops stop while the bunny's window is hidden (Hide bunny) and while the screen is locked. The lock is read from the login service (`org.freedesktop.login1`, the session's `LockedHint`), with Qt D-Bus, which the app already uses.
- **Rationale**: FR-011 says the animations cost nothing while the widget is hidden, and FR-023 names the locked screen. Without this the steam would be drawn behind the lock screen for the whole break.
- **Checked here**: the property is there and says "not locked". That it changes when the screen is locked is **still to be checked by hand** (quickstart, check 10). GNOME and KDE both set it.
- **Also behind a fullscreen app** (2026-12-30): the loops stop there too. GNOME makes a covered window that keeps drawing wait, so a moving bunny came back 0.3 to 1.7 seconds late after a fullscreen app. Now it takes 0.3 seconds at most. This needed the repaired check for fullscreen apps (two helper windows, see the desktop contract of 001): the earlier one gave false alarms, which would have stopped every animation.
- **If it's missing**: the screen counts as not locked. The loops then run behind the lock screen, and nothing else changes.
- **Alternatives**: `org.gnome.ScreenSaver` (GNOME only). `org.freedesktop.ScreenSaver` (not on GNOME). Not noticing the lock (breaks FR-011).

## 7. Cost of drawing

- **Measured here** (optimised build): drawing the whole bunny takes 1.0 ms with a closed tummy and 2.7 ms with the longest list. At 3.3 pictures a second that is 0.3% to 0.9% of one processor, before showing the picture. Too close to the 1% limit (FR-011).
- **Decision**: The body (tummy, ears, feet, tail) is drawn once and kept. A step draws only what is on the head on a copy of it. A step that looks the same as the one before draws nothing.
- **Rationale**: The design pages work this way too (body below, face above), and the result is the same picture (see 2). Only the head ever moves (FR-004).
- **Measured in the finished app** (2026-12-29, invisible desktop on this computer, with its AMD graphics): 0.5 to 0.9% of one processor in a short break, 0.5% in a long break, 0.5 to 0.85% for the endings, under 0.1% while hidden, 0 while a session waits. One measurement of 12 seconds gave 1.0%. The bunny's own drawing is under 0.1 ms a picture; nearly all the rest is Qt showing a new picture.

## 8. The window's outline

- **Decision**: As today, the window's outline follows the picture. The Zs are part of it while they are drawn.
- **Rationale**: On X11 the outline also cuts the drawing, so what is outside can't be seen. Today's two Zs are already in it.
- **Checked from the design**: everything stays inside the picture. A test checks that no step touches the edge.

## 9. Sessions without a name

- **Decision**: The name is removed from the timer, from its saved state and from the interface. Where a name is still needed (the log line, the notification, the panel menu) the type is used.
- **Rationale**: FR-016 and FR-017. Removing it is simpler and safer than keeping a field that can't be filled.
- **Old data**: a saved timer state from an older version may hold a name. It is ignored when read; the session's times and the typed note are kept (edge case of the spec). The log file is not touched: old lines with a name stay and are read as before.
- **The word under the clock** becomes plain text with the same line under it. It can't get the keyboard and doesn't react to the mouse (FR-017).
- **The log question** loses its Name label and field. The line "Focus, 10:42 to 11:07" is already there today, so nothing has to be added (FR-014).

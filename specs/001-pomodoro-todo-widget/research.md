# Research: Pomodoro & Daily To-Do Desktop Widget

**Date**: 2026-12-25. "Checked here" means it was tried on the user's computer: Ubuntu 26.04, GNOME 50.1 on Wayland, 3456×2160 at 167%.

## 1. Technology: Qt 6, QML and C++

- **Decision**: Qt 6 with a C++ core and a QML interface, built with CMake and Ubuntu's own packages.
- **Rationale**: One toolkit covers the window, drawing, files, D-Bus and the panel icon on both GNOME and KDE. C++ keeps the all-day memory and processor use low, and needs no separate Python installation.
- **Alternatives**: PySide6 (faster to write, but ships about 260 MB of libraries; good enough for the prototype). GTK 4 (has no way to stay on top). Electron or Tauri (heavy, or the same window limits). A GNOME extension (GNOME only, and breaks between versions).

## 2. Staying on top and remembering the position

- **Decision**: Always run through XWayland (`QT_QPA_PLATFORM=xcb`), with the "stay on top" and "tool window" flags.
- **Rationale**: Wayland doesn't let an app stay on top or choose its place; XWayland windows still can. Checked here: on top, exact position, no keyboard taken.
- **Corrected on 2026-12-26**: this section used to say that the window stays behind fullscreen video. It doesn't: GNOME keeps "stay on top" windows above fullscreen apps. The app now notices a fullscreen app on its screen and steps aside (see contracts/desktop.md).
- **Alternatives**: Plain Wayland (not possible). Layer-shell (KDE only, not GNOME).

## 3. See-through window and clicks

- **Decision**: A transparent window whose mask is the outline of the current drawing, updated whenever the drawing changes shape.
- **Rationale**: Checked here with the user's own screen, and with simulated clicks in an invisible session: clicks beside the ears reach the window behind, closed and open.

## 4. Size on scaled screens

- **Decision**: Turn off Qt's own scaling and work in real screen pixels. One bunny pixel is `max(1, round(4 × size × scale))` screen pixels, and every measure, including text, is a multiple of it.
- **Scale**: On GNOME, the screen's width in XWayland pixels divided by its logical width (`org.gnome.Mutter.DisplayConfig`). Elsewhere, the X11 text resolution divided by 96. If neither is known, 1.
- **Rationale**: XWayland reports 200% on a 167% screen, so the prototype was 20% too big. Whole pixels keep the art crisp. On this screen the sizes become 5, 7, 8 and 10 pixels; 100% is then 5% bigger than the design, instead of 20%.
- **Consequence**: only sizes that give whole pixels are offered: 63, 75, 88, 100 and 113% on this screen, where XWayland draws at twice the size.

## 5. Drawing the bunny

- **Decision**: Port the approved drawing code from the design page to C++. It draws one screen pixel per bunny pixel into a small image, which Qt enlarges without smoothing.
- **Rationale**: A few thousand pixels are cheap to redraw. Tests compare the result pixel by pixel with images exported from the approved page, so the look can't drift.
- **Alternatives**: Ready-made image files (too many: the tummy has any height, the bubble 100 steps). Running the page's JavaScript in QML (slower on every frame). SVG (Qt cut the large paths short; seen in the prototype).

## 6. Timer that is always right

- **Decision**: Store when the session ends, in real clock time, and calculate the remaining time from it. The screen updates once a second. After sleep or a restart, the same calculation gives the right answer.
- **Rationale**: Nothing is counted, so nothing can drift. A paused session stores the remaining time instead.
- **Limit**: If the user changes the computer's clock during a session, the session changes with it. Accepted for the MVP.

## 7. Saving to the log file

- **Decision**: Work on the file's bytes. Read it, replace only the part between today's marks, compare the file with what was read, and replace it in one step with `QSaveFile`, without its direct-write fallback. Retry when something else changed it.
- **Rationale**: Checked here: a linked file stays a link, permissions are kept, bytes that aren't valid text survive, and a folder that can't be written gives an error instead of damage.
- **Alternatives**: Adding lines at the end (tasks change during the day). A database (against the constitution).

## 8. Panel timer

- **Decision**: Qt's `QSystemTrayIcon`, showing a bunny face (first the minutes were drawn in the icon; the user found them too small). The menu shows the exact time, Show/Hide bunny, Start/Pause and Quit.
- **Rationale**: Part of Qt, and works on Ubuntu's GNOME and on KDE. Reading the code of Ubuntu's panel extension showed that a single click opens the menu and only a double click reaches the app.
- **Alternatives**: A hand-written indicator with a text label (`XAyatanaLabel`): shows full time on Ubuntu, but not on KDE, and needs its own menu protocol. Could be added later.

## 9. System-wide shortcuts

- **Removed on 2026-12-26**: built and working through the desktop portal, but the user doesn't want them in this version. The panel menu starts, pauses, shows and hides.

## 10. Dark mode and reduced motion

- **Decision**: Read both from the portal's settings (`color-scheme`, `reduced-motion`) and follow changes.
- **Rationale**: Checked here: both are available. Qt's own reduced-motion setting only exists from 6.12, newer than Ubuntu's version.

## 11. Notification and sound

- **Decision**: One standard desktop notification without a sound, and the app's own short pixel sounds with Qt Multimedia's `QSoundEffect` (changed 2026-12-26; before, the desktop played its `complete` sound).
- **Rationale**: The user chose sounds that go with the Pixel tick. `QSoundEffect` is made for short sounds: loaded once, played without delay.
- **Alternatives**: `pw-play` starts a new program for every sound, too heavy for a tick every second.

## 12. Choosing the log file

- **Decision**: Qt's normal file dialog, for existing files only.
- **Rationale**: Gives the desktop's own dialog. The widget never creates the file (FR-024).

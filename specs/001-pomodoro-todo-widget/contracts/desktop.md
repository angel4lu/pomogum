# Contract: what the app uses from the desktop

App id: `io.github.pomogum.Pomogum` (also the name of the `.desktop` file). Only one copy runs: starting it again shows the bunny.

| Feature | Interface | If it's missing |
|---|---|---|
| Window | X11 through XWayland: on top, tool window, no frame, mask = outline, `_GTK_FRAME_EXTENTS` = the empty part above the head | The app says it needs XWayland and closes |
| Fullscreen apps | Two tiny see-through helper windows, one of type "dock" and one of type "normal", outside the bunny's window group. GNOME moves docks behind normal windows while an app is fullscreen; the order of the two in `_NET_CLIENT_LIST_STACKING` then tells the bunny to step aside, with `_NET_RESTACK_WINDOW` | The desktop decides |
| Screen scale | `org.gnome.Mutter.DisplayConfig.GetCurrentState`, or the X11 text resolution | Scale 1 |
| Dark mode, reduced motion | `org.freedesktop.portal.Settings`, `org.freedesktop.appearance` | Light, with motion |
| Panel timer | `QSystemTrayIcon` (StatusNotifierItem) | No panel icon |
| Notification | `org.freedesktop.Notifications`, hint `suppress-sound`: the app plays its own | The bunny still shows the end of the session |
| Sounds | Qt Multimedia (PipeWire or PulseAudio); "Pomogum" has its own volume in the desktop's sound settings | Silent |

## Panel icon

- Shows the logo, grey while a session is paused. The remaining time is the first line of the menu, and the tooltip.
- Menu: the session name and exact time (not clickable), Show bunny or Hide bunny, Start / Pause / Resume, Quit.
- Double click on GNOME, or single click on KDE, shows or hides the bunny.
- Quit shows the bunny with "Quit the app?".

## Notification

| End of | Title | Text |
|---|---|---|
| Focus | Time's up! | "Key papers" is done. Next: short break. |
| Break | Break's over | Ready for the next focus session. |

Clicking it shows the bunny. A session that ended while the computer slept gives one notification on waking.

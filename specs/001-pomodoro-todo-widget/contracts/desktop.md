# Contract: what the app uses from the desktop

App id: `io.github.pomodoro_bunny.PomodoroBunny` (also the name of the `.desktop` file). Only one copy runs: starting it again shows the bunny.

| Feature | Interface | If it's missing |
|---|---|---|
| Window | X11 through XWayland: on top, tool window, no frame, mask = outline, `_GTK_FRAME_EXTENTS` = the empty part above the head | The app says it needs XWayland and closes |
| Fullscreen apps | A tiny see-through helper window of type "dock". GNOME moves docks to the back while an app is fullscreen; the order in `_NET_CLIENT_LIST_STACKING` then tells the bunny to step aside | The desktop decides |
| Screen scale | `org.gnome.Mutter.DisplayConfig.GetCurrentState`, or the X11 text resolution | Scale 1 |
| Dark mode, reduced motion | `org.freedesktop.portal.Settings`, `org.freedesktop.appearance` | Light, with motion |
| Shortcuts | `org.freedesktop.host.portal.Registry`, then `org.freedesktop.portal.GlobalShortcuts` | No shortcuts |
| Panel timer | `QSystemTrayIcon` (StatusNotifierItem) | No panel icon |
| Notification | `org.freedesktop.Notifications`, hint `sound-name=complete` | The bunny still shows the end of the session |

## Shortcuts

| Id | Description | Suggested keys |
|---|---|---|
| `toggle-bunny` | Show or hide the bunny | Ctrl+Alt+B |
| `start-pause` | Start, pause or resume | Ctrl+Alt+P |

- The desktop asks the user once which keys to use. After Cancel, the app doesn't ask again (`shortcutsRefused` in `settings.ini`; delete that line to be asked again).
- They need the installed `.desktop` file with the full path of the program. Without it, the app doesn't ask at all.
- `start-pause` pauses and resumes at once, also while the bunny is hidden.
- While the log question is open, it shows the bunny with that question.

## Panel icon

- Shows the remaining minutes, rounded up; in the last minute, the seconds (`:42`). Pink while running, white while paused. With no session running, it shows a small bunny.
- Menu: the session name and exact time (not clickable), Show bunny or Hide bunny, Start / Pause / Resume, Quit.
- Double click on GNOME, or single click on KDE, shows or hides the bunny.
- Quit shows the bunny with "Quit the app?".

## Notification

| End of | Title | Text |
|---|---|---|
| Focus | Time's up! | "Key papers" is done. Next: short break. |
| Break | Break's over | Ready for the next focus session. |

Clicking it shows the bunny. A session that ended while the computer slept gives one notification on waking.

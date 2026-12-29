# Contract: what changes in what the app uses from the desktop

Only the changes. Everything else is in the [contract of the first feature](../../001-pomodoro-todo-widget/contracts/desktop.md).

## New: locked screen

| Feature | Interface | If it's missing |
|---|---|---|
| Locked screen | System bus, service `org.freedesktop.login1`, `GetSession("auto")` for the session's own path, there the interface `org.freedesktop.login1.Session`: the property `LockedHint`, and `PropertiesChanged` to follow it. (Changes are announced on the session's own path, not on `session/auto`) | The screen counts as not locked: the bunny keeps moving behind the lock screen. Nothing else changes |

The app only reads this value. It is used for one thing: the bunny's loops stop while the screen is locked.

## Changed: session names

Sessions have no name of their own any more, so these texts always show the type:

| Place | Text |
|---|---|
| Panel menu, first line and tooltip | `Focus, 24:10`, `Short break, 04:59`, `Long break, 15:00` |
| Notification after a focus session | Title "Time's up!", text: "Focus" is done. Next: short break. |

The notification after a break doesn't change.

## Not changed

- The [log file format](../../001-pomodoro-todo-widget/contracts/log-file.md). A logged session is written as before; its name is its type.
- Sounds: the endings are silent, and no sound is added to the breaks.

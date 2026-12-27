# Data Model

Where data lives:

| Data | Place | When |
|---|---|---|
| Tasks and logged sessions | The user's log file ([format](contracts/log-file.md)) | Only when the log is on |
| Settings | `~/.config/pomogum/settings.ini` | Always |
| Timer state | `~/.local/state/pomogum/timer.json` | Always; never contains tasks |

## Day

| Field | Rules |
|---|---|
| date | The logical date: times before the day start belong to the previous date |
| name | Default "My day"; empty goes back to the default |
| tasks | Ordered. Shown with one count, `done / total`, complete when total > 0 and all are done |
| sessions | Logged sessions, in order of start time |

At the day start time the widget saves the old day, then shows an empty new one. Changes that could not be saved yet stay in memory under their own date until the file is back.

## Task

| Field | Rules |
|---|---|
| text | Not empty, one line; `<!--` and `-->` are removed |
| doneAt | Empty, or the time it was ticked (HH:MM). Unticking clears it |

## Session

| Field | Rules |
|---|---|
| type | Focus, Short break or Long break |
| name | Default: the type |
| length | Minutes: focus 5–60, short break 1–15, long break 5–60. Fixed once the session starts |
| startedAt, endedAt | Real times, pauses included |
| note | Optional, one line |

It becomes a line in the log only through "Log it".

## Timer

| Field | Rules |
|---|---|
| state | See below |
| type, name, length | Of the current session |
| endsAt | While running: the clock time when it ends |
| remaining | While paused |
| startedAt, endedAt | For the log |
| focusDone | 0–4, the filled squares; back to 0 after a long break |
| gum | Whether popped gum is on the face |
| typedName, typedNote | The log question's fields while it is open |

### States

```text
Ready ──Start──► Running ──Pause──► Paused ──Resume──► Running
                    │                  │
                    └── time is up, or Skip ──┐
                                              ▼
                      log on:  Asking ──Log it / Skip it (confirmed)──► Ready (next type)
                      log off: ─────────────────────────────────────► Ready (next type)

Skip  (Ready)             ► Ready, next type; never logged
Reset (Running or Paused) ► Ready, same type
Reset (Ready, confirmed)  ► Ready, first focus session, focusDone 0; only if focusDone > 0
Quit  (Running or Paused) ► Ready, same type, next time the app opens
Quit  (Asking)            ► Asking, next time the app opens
```

- Next type: after focus, a short break, or a long break when `focusDone` is 4; after any break, focus.
- A skipped focus session counts as done for the squares, started or not (a deliberate deviation, recorded in the spec).
- Skipping or resetting a started focus session asks first, and so does starting the cycle over; pausing does not. The question is part of the interface; the timer keeps running and its end closes the question.
- Turning the log off while Asking goes to Ready without logging.
- When the app opens with a Running state whose `endsAt` has passed, the session ended at `endsAt`; the pop is not replayed.
- Gum appears when a focus session reaches its end (not on Skip). It goes when the log question is answered or, with the log off, when the next session starts or the waiting one is skipped or reset.

### What the bunny shows

| Situation | Drawing |
|---|---|
| Focus, running or paused | Bubble, by elapsed share: thinner from 55%, wide eyes and see-through gum from 80%, thinnest, shivering and eyes shut in the last 10 seconds |
| Just popped | One burst, then gum on face and ear |
| Short break / long break | Tea / nap |
| Settings open, no bubble or gum | Glasses |
| Otherwise | Plain face |

With reduced motion: no shiver, no burst, no stretching animation, and the bubble grows in 10 steps.

## Settings

| Key | Default | Allowed |
|---|---|---|
| logOn | false | |
| logFile | empty | An existing file |
| focusMinutes / shortMinutes / longMinutes | 25 / 5 / 15 | 5–60 / 1–15 / 5–60 |
| dayStart | 04:00 | 00:00–23:59 |
| look | system | system, light, dark |
| size | 100 | 60 to 150, only whole-pixel sizes at which the settings fit the screen |
| position, listOpen | top right, false | Moved back onto the screen if it's outside |

Values outside these limits are replaced by the default when read.

## Log connection

| State | Meaning | What the user sees |
|---|---|---|
| Off | Log off, or on without a file | Nothing is saved, nothing is asked |
| Connected | Last read and save worked | Normal |
| Missing | File gone, locked or not writable | "Can't find your log file"; retried every 2 seconds and with "Try again" |
| Unreadable | Today's section can't be understood | The same notice with a different text; nothing is written until it is fixed or another file is chosen |

Connecting a file that already has today's section merges the two: the file's tasks come first; a task that is in both (same text) appears once, and is done if either was; the widget's day name wins unless it is the default.

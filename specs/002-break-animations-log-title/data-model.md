# Data Model: Moving Breaks and a Fixed Session Title

Only what changes. Everything else is in the [data model of the first feature](../001-pomodoro-todo-widget/data-model.md).

## Session

| Field | Change |
|---|---|
| name | **Removed.** A session is called by its type: "Focus", "Short break" or "Long break" |

A log entry still has a name ([log file format](../001-pomodoro-todo-widget/contracts/log-file.md), unchanged). It is always the type: `- 10:42-11:07 · Focus · Focus · note`.

## Timer

| Field | Change |
|---|---|
| name | **Removed** |
| typedName | **Removed.** `typedNote` stays |
| complete | **New, not saved.** While the log question is open: the session ran its full length (no time is left). False for a skipped session |

States and transitions don't change.

### Timer state file (`~/.local/state/pomogum/timer.json`)

The keys `name` and `typedName` are no longer written. A file that has them is read without them; all other values are kept.

## What the bunny shows

The picture gets three new numbers and two new pictures.

| Value | Meaning |
|---|---|
| step | Which picture of the loop; -1 is the still picture |
| level | Short break: sips taken, 0 (full cup) to 9 (empty) |
| lift | Short break: how far the cup is raised: 0, 2 or 5 bunny pixels. Raised: pink cheeks, no steam |

| Situation | Picture | Still picture (step -1) |
|---|---|---|
| Short break: ready, running, paused, or skipped with the log question open | Tea, with `level` and `lift` | The cup held low, as full as `level` says, no steam |
| Long break: the same | Nap | Today's two Zs |
| Focus ended by itself | Gum (after the pop, as today) | Today's gum |
| Short break ended by itself | **New: Sipped.** Open eyes, empty cup | Open eyes above the empty cup |
| Long break ended by itself | **New: Drowsy** | Half-open eyes |

Focus sessions (bubble, pop) and the plain waiting bunny don't change.

### The loops

The exact pixels are on design page 36 (breaks) and 37 (endings).

| Loop | Pace | What the steps show |
|---|---|---|
| Steam | 400 ms, 10 steps | Wisps rise from the cup: two while `level` is under 3, one until it is 9, none with an empty cup |
| Dreaming | 600 ms, 20 steps | Steps 0 to 9: Zs leave, grow and fade. Steps 10 to 19: two puffs, then a cloud with a tomato that bobs, then the puffs again |
| Dripping and blinking | 300 ms | Drips, every 24 steps: head (grows, falls), ear (grows, falls), mouth (stretches, pulls back). Eyes, every 20 steps: one blink, one look up |
| A look into the cup | 250 ms, 20 steps | Eyes open; steps 8 to 12 they look down; step 13 a blink |
| Still drowsy | 400 ms, 15 steps | Eyes half open, lower, shut with a small z that rises, lower, half open |

### When a loop runs

A loop counts its steps only while **all** of these are true. Otherwise the picture is the still one.

1. The widget is seen: its window is shown, the screen isn't locked and no app is fullscreen on its screen.
2. The system doesn't ask for reduced motion.
3. For a break: the timer is running.
   For an ending: the log question is open for a complete session, or one round is playing (below). After a focus session it starts when the pop is over.

A loop starts at step 0 each time.

**One round, with the log off**: when a session ends by itself, isn't late (the computer didn't sleep through its end) and rule 1 and 2 hold, the ending plays once: 24 steps after focus (7.2 s), 20 after a short break (5 s), 15 after a long break (6 s). Starting, skipping or resetting the waiting session stops it. After it, the bunny shows what it shows today: the gum, or the plain face.

### The cup

- `due` = how many sips should have been taken: sip *k* is due 2 seconds before *k* ninths of the break are over; 0 before the start, 9 at the end. It is calculated from the timer's remaining time, so paused time doesn't count.
- When `due` grows by one while the steam loop runs, a sip plays: lift 2 for 150 ms, lift 5 for 900 ms, lift 2 for 150 ms, then lift 0 and `level` = `due`. The steam goes on after it.
- In every other case (not running, not seen, reduced motion, more than one sip due, after a restart) `level` = `due` at once and `lift` = 0.

## Desktop

| Value | Meaning |
|---|---|
| seen | **New.** The window is shown, the screen isn't locked and no app is fullscreen ([contract](contracts/desktop.md)) |

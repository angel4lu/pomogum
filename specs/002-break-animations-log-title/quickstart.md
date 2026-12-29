# Quickstart: check that the moving breaks and the fixed title work

Preparing the computer is described in the [quickstart of the first feature](../001-pomodoro-todo-widget/quickstart.md).

## Build, test, run

```bash
cmake -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/pomogum --test-profile /tmp/bunny
```

`--test-profile` keeps these checks away from your real settings and log. Use a copy of a file with your own notes as the log file.

To see things quickly, set in the settings: focus 5 minutes, short break 1 minute, long break 5 minutes. For the endings after a focus session, `--minutes-as-seconds` makes 5 minutes last 5 seconds. Don't use it for the short break: nine sips don't fit into a few seconds.

## Checks

Open design page 36 (breaks, log question) and page 37 (endings) beside the widget, and compare in the light and the dark look.

### Story 1: short break
1. Press Skip until a short break waits: a full cup with no steam, and nothing moves. Start it: steam rises in two wisps. In one minute the bunny sips nine times, about every 7 seconds; each sip lowers the drink. From the third sip on there is one wisp. The cup is empty just before the end.
2. Pause between two sips: the cup stays as full as it was, no steam, nothing moves. Resume: the steam is back.
3. Kill the app in the middle of the break (`pkill -9 pomogum`) and open it: the cup is as empty as the time says.

### Story 2: long break
4. Start a long break: Zs leave, grow and fade, then a small cloud with a tomato comes and goes, about every 12 seconds. Click beside the Zs: the click reaches the window behind. Pause: today's two Zs, nothing moves.

### Story 3: log question and the word under the clock
5. Turn on "Keep a log". Before starting, press Tab through the widget: the word "Focus" never gets the keyboard. Click it: nothing happens. It looks as before, with its line. Clicking the clock still changes the time.
6. Let a session end: the question shows "Focus, 10:42 to 11:07" (your times), the note, Log it and Skip it, and no name field. The note is ready to type in. Type a note and press Enter: the file has `- 10:42-11:07 · Focus · Focus · your note`, and your own notes are unchanged (`diff` with the original).
7. With the question open and a note typed, quit and open again: the question and the note are back.

### Story 4: endings
8. With the log on, let each kind of session end:
   - Focus: after the pop the gum drips (head, ear, mouth, about 7 seconds a round) and the bunny blinks and looks up.
   - Short break: open eyes, the empty cup; about every 5 seconds a look into the cup and a blink.
   - Long break: half-open eyes that fall shut with a small z and open halfway again, about every 6 seconds.

   Each one repeats while the question is open, also during "Skip without logging?" and with the task list open. Log it or Skip it stops it at once, and the next session waits with a bunny that stands still.

   Then skip a running session instead: no ending.

   Then turn the log off and let a session end: the ending plays once, and the bunny stands still within 10 seconds.

### Cost and calm
9. Measure during a running short break, a running long break and an open log question after a focus session, each with the task list open: `pidstat -p $(pgrep pomogum) 30 4` stays under 1%.
10. During a running short break, lock the screen (Super+L) for a minute while `pidstat -p $(pgrep pomogum) 60 1` runs in a terminal started before: about 0%. Unlock: the cup shows the right level. Do the same with "Hide bunny" in the panel menu.
11. Turn on "Reduce motion" in the system's accessibility settings: in a short break nothing moves, but the drink goes down in nine steps. In a long break: today's two Zs. After each kind of session: one still picture (gum, open eyes above the empty cup, half-open eyes).
12. Watch a whole focus session: the bubble, the pop and the waiting bunny are as before.

### Older data
13. Close the app while a log question with a typed note is open. In `/tmp/bunny/timer.json` add `"name": "Papers"` and `"typedName": "Key papers"`, as an older version would have written them. Open the app: the question is back with its note and its times, and Log it writes the session as "Focus".

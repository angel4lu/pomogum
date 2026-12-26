# <img src="assets/icons/128x128/io.github.pomogum.Pomogum.png" width="48" alt=""> Pomogum

A small always-on-top desktop widget that combines a **daily to-do list** with a **focus/break timer**, held by a retro pixel bunny that blows bubblegum while you focus. It can also keep a log in any text file you choose.

> **Status:** all four parts work: today's tasks, the timer, the log file, and dark mode, sizes and the panel timer. The final checks come next.

## Features (planned)

- **Today's tasks** in one simple list, with completion times and a count
- **Focus/break timer** (25 / 5 / 15 min by default; click the clock to change one session): start, pause, skip, reset; never starts on its own
- **Bubblegum bunny**: its bubble grows as you focus and pops when time is up
- **Keep a log (optional, off by default)**: connect any text or Markdown file, also one in Obsidian. It saves today's tasks and asks after each session whether to log it. When it's off, nothing is saved
- **Day starts at 04:00** (configurable), so late nights stay on the same day
- **Always on top** and see-through around the bunny, several sizes, light/dark, panel/tray timer
- **Pixel sounds** for start, pop, end of a break and finished tasks, and an optional tick each second

## What the log looks like

The widget adds one section per day and changes nothing else in the file:

```markdown
<!-- bunny 2026-12-25 -->
## Fri 25 Dec 2026: Thesis chapter 2

### Tasks
- [x] Read the three key papers ✅ 10:42
- [ ] Summarise findings

### Sessions
- 09:00-09:25 · Focus · Key papers · finished paper 1
<!-- /bunny 2026-12-25 -->
```

You can write anything you like outside those two marks. Don't edit between them. The exact format is in the [log file contract](specs/001-pomodoro-todo-widget/contracts/log-file.md).

## Try it

```bash
cmake -B build -G Ninja && cmake --build build
./build/pomogum
```

The packages to install first are in the [quickstart](specs/001-pomodoro-todo-widget/quickstart.md). To see a whole session in 25 seconds: `./build/pomogum --test-profile /tmp/bunny --minutes-as-seconds`. To add the app to your apps menu: `cmake --install build --prefix ~/.local`

## Target platforms

Linux desktops first (GNOME and KDE Plasma, on Wayland). Windows and macOS are possible later. Built with Qt 6, QML and C++.

## About the name

Pomogum works with focus sessions and breaks, like the Pomodoro Technique®. It is an independent project, not connected to or endorsed by the owner of that trademark.

## Documentation

| Document | Contents |
|---|---|
| [Feature spec](specs/001-pomodoro-todo-widget/spec.md) | User stories, requirements, success criteria |
| [Spec checklist](specs/001-pomodoro-todo-widget/checklists/requirements.md) | Spec quality validation |
| [Implementation plan](specs/001-pomodoro-todo-widget/plan.md) | Technology, structure and build order |
| [Design comparison](specs/001-pomodoro-todo-widget/design-review.md) | How the built app compares with the approved look |
| [Approved look](docs/design/20-final-look-quit-button.html) | The interactive design. To try it with a real test file: `python3 docs/design/try-it.py` |
| [Project principles](.specify/memory/constitution.md) | Rules every plan and feature must follow |

## Development workflow

This project uses [Spec Kit](https://github.com/github/spec-kit):

1. `/speckit-constitution`: project principles ✅
2. `/speckit-specify`: feature spec ✅
3. `/speckit-clarify`: resolve open points ✅
4. Design: final look ✅, small window test on the desktop ✅
5. `/speckit-plan`: technology and architecture ✅
6. `/speckit-tasks`: task list ✅
7. `/speckit-implement`: build it, one story at a time (tasks and log ✅, timer ✅, log question ✅, presence ✅, final checks)

# <img src="assets/icons/128x128/io.github.pomogum.Pomogum.png" width="48" alt=""> Pomogum

A focus timer and a small to-do list for your Linux desktop, held by a pixel bunny. It blows a bubblegum bubble while you focus. When the time is up, the bubble pops.

![Four views of Pomogum: focusing with a growing bubble, today's tasks with the bubble almost popping, the question after a session with gum on the bunny's face, and a tea break in dark mode](docs/images/pomogum.png)

## What it does

- **Focus and breaks**: 25, 5 and 15 minutes, or your own times. Click the clock to change one session. Nothing starts on its own.
- **Today's tasks**: one simple list for today, with the time you finished each task. Every day starts empty, at 04:00 or when you choose.
- **A log, if you want it**: connect any text or Markdown file, for example one in Obsidian. Pomogum keeps your tasks in it and asks after each session whether to add it. It is off until you turn it on, and while it is off nothing is saved.
- **Always there, never in the way**: it stays above other windows, clicks beside the bunny reach the window behind, and it steps aside for fullscreen apps.
- **Your taste**: light, dark or like your system, several sizes, pixel sounds you can turn off, and an optional tick every second.
- **Private**: no account, no internet, no tracking.

## Where it works

| System | |
|---|---|
| Ubuntu 26.04 with GNOME 50 (Wayland) | Built and tested here |
| Other Linux desktops with GNOME | Should work, not tested. The panel icon may need an extension such as AppIndicator |
| KDE Plasma | Not tested yet |
| Windows, macOS | Not yet |

It needs Qt 6.8 or newer, and XWayland, which most Wayland desktops include.

## Install

There is no ready-made package yet, so you build it yourself. On Ubuntu:

```bash
sudo apt install cmake ninja-build g++ libxcb1-dev \
  qt6-base-dev qt6-declarative-dev qt6-multimedia-dev \
  qml6-module-qtquick qml6-module-qtquick-window qml6-module-qtquick-controls \
  qml6-module-qtquick-templates qml6-module-qttest
```

Then, in the project folder:

```bash
cmake -B build -G Ninja
cmake --build build
cmake --install build --prefix ~/.local
```

Pomogum is now in your apps.

## Use

- **Start** begins a focus session. **Skip** and **Reset** are on the bunny's feet.
- **+** opens today's tasks, the gear opens the settings, and **×** quits.
- Drag the bunny to move it.
- The icon in the panel shows the time in its menu, and hides or shows the bunny.

To see a whole session in 25 seconds, with separate settings:

```bash
~/.local/bin/pomogum --test-profile /tmp/pomogum-test --minutes-as-seconds
```

## Remove

In the project folder:

```bash
xargs rm < build/install_manifest.txt
```

Your settings stay in `~/.config/pomogum` and `~/.local/state/pomogum`. Delete those two folders too if you don't want them any more. Your log file is never touched.

## What the log looks like

Pomogum adds one section per day and changes nothing else in the file:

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

Write anything you like outside those two marks, but don't edit between them. The exact format is in the [log file contract](specs/001-pomodoro-todo-widget/contracts/log-file.md).

## How it is made

Qt 6, QML and C++. Run the tests with `ctest --test-dir build`. They include checks of the real window in an invisible GNOME session.

The project follows [Spec Kit](https://github.com/github/spec-kit): first the text, then the design, then the code.

| Document | Contents |
|---|---|
| [Feature spec](specs/001-pomodoro-todo-widget/spec.md) | What it does, and why |
| [Plan](specs/001-pomodoro-todo-widget/plan.md) | Technology and structure |
| [Quickstart](specs/001-pomodoro-todo-widget/quickstart.md) | How to check that everything works |
| [Design review](specs/001-pomodoro-todo-widget/design-review.md) | The built app compared with the approved designs in `docs/design/` |
| [Principles](.specify/memory/constitution.md) | The rules every change follows |

## Credits

The fonts are VT323 and Silkscreen, under the SIL Open Font License ([VT323](assets/fonts/VT323-OFL.txt), [Silkscreen](assets/fonts/Silkscreen-OFL.txt)).

Pomogum works with focus sessions and breaks, like the Pomodoro Technique®. It is an independent project, not connected to or endorsed by the owner of that trademark.

# Pomodoro Desktop Widget Constitution

## Core Principles

### I. Notes Are Never Lost

- Saving is optional. When it is on, tasks and sessions MUST be saved only in the text file the user
  connected, in plain Markdown.
- The widget MUST NOT change anything in that file outside its own marked sections, and MUST NOT
  write user data to any other file.
- A save MUST either complete fully or leave the previous file intact.
- A section the widget cannot understand MUST NOT be overwritten.
- Save failures MUST be shown to the user.
- Closing the widget MUST ask first if it would lose today's tasks.

Rationale: the file may hold personal notes that matter more than the widget.

### II. Calm and Unobtrusive

- The widget MUST NOT take keyboard focus unless the user opens it or acts on it.
- Sessions MUST NOT start on their own.
- Animation MUST be slow or brief, and MUST respect the system's reduced-motion setting.
- Sounds MUST be short and quiet, and the user MUST be able to turn them off. The tick MUST be off by
  default.

Rationale: a focus tool that distracts defeats its purpose.

### III. Simple MVP First

- Only behaviour described in the spec MUST be built; new ideas go to the spec first.
- User stories MUST be delivered in priority order, each usable on its own.
- Every new dependency or abstraction MUST be justified in the plan by a current requirement.

Rationale: this is a personal project; small finished steps beat a large unfinished one.

### IV. Design Before Build

- Every screen and state MUST have a mockup approved by the user before its UI is built.
- Approved designs MUST be linked from `spec.md`, so that planning and implementation read them.
- A UI story is done only when the built screen has been compared with its approved mockup.
- Risky desktop behaviour (always-on-top, position, transparency) MUST be proven in a small
  prototype before the implementation plan is written. If it shows that the approved design is not
  possible, the design MUST be changed and approved again.

Rationale: the look is a core part of this product, and the desktop limits what is possible.

### V. Readable and Keyboard-Friendly

- Text MUST meet WCAG 2.1 AA contrast in both light and dark appearance.
- Every action MUST be possible with the keyboard, with a visible focus indicator.
- Information MUST NOT be conveyed only by colour or by the character's animation; the remaining
  time MUST always be available as text, in the widget or, while its settings are open, in the
  system panel.

Rationale: the character adds charm, but the widget has to stay usable at a glance.

### VI. A Trustworthy Pomodoro Timer

- Defaults MUST follow Francesco Cirillo's Pomodoro Technique.
- Any deviation from the technique MUST be recorded in the spec as a deliberate decision.
- Remaining time MUST be calculated from real clock time, not by counting ticks.
- Automated tests MUST cover the timer (including sleep, lock and restart), the day boundary, and
  reading and writing the log file.

Rationale: a timer or log that is sometimes wrong will not be used.

## Constraints

- Linux desktops on Wayland (GNOME and KDE Plasma) are the primary target.
- The widget MUST work fully offline, with no account and no telemetry.
- The technology stack is chosen in the implementation plan, not in the spec.

## Development Workflow

1. Clarify the spec.
2. Design: visual direction, then the final look with every screen and state.
3. The user approves the design, and it is linked from the spec. The desktop prototype follows.
4. Plan, create tasks, and check consistency.
5. Implement one user story at a time, with its tests and design comparison, then converge.

## Governance

- This constitution takes precedence over other project practices.
- Amendments are made by editing this file with the user's approval, and MUST update the version
  and the amendment date.
- Versioning: MAJOR for removed or redefined principles, MINOR for new principles or sections,
  PATCH for clarifications.
- Every plan MUST check its design against these principles; any exception MUST be justified in the
  plan.

**Version**: 3.0.0 | **Ratified**: 2026-12-25 | **Last Amended**: 2026-12-26

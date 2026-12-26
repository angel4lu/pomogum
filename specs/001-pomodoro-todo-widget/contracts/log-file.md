# Contract: the log file

The user can rely on this format. Changing it later needs a spec change.

## One section per day

```markdown
<!-- bunny 2026-12-25 -->
## Fri 25 Dec 2026: Thesis chapter 2

### Tasks
- [x] Read the three key papers ✅ 10:42
- [ ] Summarise findings
- [ ] Buy coffee

### Sessions
- 09:00-09:25 · Focus · Key papers · finished paper 1
- 09:25-09:31 · Short break · Short break
<!-- /bunny 2026-12-25 -->
```

| Part | Rule |
|---|---|
| Marks | Exactly as shown, each on its own line, with the logical date (YYYY-MM-DD) |
| Title | `## ` weekday, day, month, year in English, `: `, day name |
| `### Tasks` | Always present |
| Task | `- [ ] text`, or `- [x] text ✅ HH:MM` |
| `### Sessions` | Left out when there are none |
| Session | `- start-end · type · name`, and ` · note` if there is one. 24-hour times; an end after midnight is simply smaller than the start |

Inside names and notes, ` · ` is written as ` - `, line breaks become spaces, and `<!--` and `-->` are removed, so a section can always be read back.

## Rules for writing

1. Only the bytes from a day's start mark to its end mark change. Everything else stays byte for byte the same, including line endings and characters that aren't valid UTF-8.
2. A new section goes at the end of the file, after an empty line. It uses the file's line endings.
3. The section is created with the first task, day name or logged session of that day.
4. Before replacing the file, it is read again. If it changed, the section is put into the new version; after 5 failed tries the state becomes Missing.
5. The replacement is atomic and keeps permissions and symbolic links. The file is never created, renamed or moved.
6. Saving starts at most 200 ms after a change and is finished within 1 second.

## Rules for reading

- Today's section is read at startup, when a file is connected, and when the day changes.
- The section can't be understood, and is not written, when: a mark is missing or appears twice for the same date, `### Tasks` is missing, or a line is none of the forms above. Empty lines are ignored.
- Sections of other days are never changed. The one exception is a session that started yesterday and is logged today: only its line is added to yesterday's section; the rest of that section stays the same.
- Sections from before 2026-12-26 can have `#### ` lines (phases). They are understood: the tasks are read in order as one list. Today's section loses those lines with its next change.

## Required tests

Writing then reading gives the same day; text around the section is unchanged (including CRLF, no final line break, invalid UTF-8 and an empty file); an edit made by another program between two saves is kept; missing, locked and read-only files; every "can't be understood" case leaves the file untouched; symbolic link and permissions kept; a simulated crash before the replacement leaves the old file whole.

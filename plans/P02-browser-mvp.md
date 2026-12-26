# P02: Directory browser and navigation MVP

- **Phase:** PH02
- **Status:** in progress. 0.2.0–0.2.2 built 2026-12-11 and waiting for
  Fred to try them. The file opener remains planned.
- **Versions:** 0.2.0–0.2.2. Linkage tests used 0.2.3 and 0.2.4.

## Goal

Fast, daily-usable directory browsing, sorting/filtering, and file
opening.

## Versions

- **0.2.0:**
  - Incremental/streaming directory loading with `stat`/`lstat` metadata
    and stable entry identity.

- **0.2.1:**
  - Sorting (natural, alphabetical, size, mtime, extension) with
    directories first and per-folder sort/filter persistence.
  - Incremental case-insensitive filtering with cursor-safe empty results.

- **0.2.2:**
  - Navigation (`h`/`j`/`k`/`l`, arrows, `gg`/`G`, `~`, `-`), incremental
    find, and parent/current pane movement.
  - Type-ahead path entry and capped directory history.

- **0.3.0:**
  - Drawing, lists, status line, prompts, menus, help, keys and mouse
    move to `libtam-tui`
    ([P12](https://github.com/greenermoose/libtam/blob/dev/plans/P12-terminal-interface.md)).
    Long folders scroll. Find narrows the list, taking the place of both
    the old filter and the old jumping find. `q` quits.

- **0.3.1:**
  - `..` is the first row of the current folder and opens the folder
    above. It was only a heading over the parent pane.

- **0.3.2:**
  - Entries of `/` are listed with a leading slash, as `/boot/`, to show
    that there is no folder above them.

- **0.3.3:**
  - The parent pane is empty at `/` and takes no focus. It listed `/` a
    second time.

- **File opener (version unassigned)**
  - File opener rules via `tam_exec` (MIME/extension dispatch) and
    `--cwd-file` for shell `cd`-on-exit integration.

## Acceptance

- Directory browsing, sorting, filtering, and `--cwd-file` pass unit and
  PTY tests under ASan/UBSan.

## Dependencies

`libtam` (static) and POSIX libc only.

## Risks

- Unreadable or slow filesystems blocking the UI; keep directory reads
  incremental.

## Open points

- None.

# P02: Directory browser and navigation MVP

- **Phase:** PH02
- **Status:** in progress. Fred accepted 0.3.6 on 2026-12-27. Files open
  since 0.3.9; `--cwd-file` remains planned.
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

- **0.3.4** (Fred's design of 2026-12-26, in place of the layout above):
  - Left: folders only. The first row stays in view and is the folder that
    holds the others: `..` goes up, and at the top it is `/`. The folder
    shown in the center always has a row here, hidden or not.
  - Center: what is in the folder chosen on the left. Choosing a folder in
    the center makes it the folder shown on the left.
  - Right: a file's details, and its text below them. Up to 1 MiB is read,
    a part at a time. Pipes, devices and the kernel's own files are never
    read. A link shows where it goes.
  - The pointer chooses. A click on a folder on the left, or on a file in
    the center, locks it: the choice moves but what is shown stays. Another
    click unlocks it. A click on a folder in the center moves into it, and
    a click on a link goes to its destination.
  - Needs `libtam` 0.46.0.

- **0.3.5:**
  - In the left column the left arrow goes up a level, and does nothing at
    `/`. `h` there does the same.

- **0.3.6:**
  - In the center the right arrow opens a folder, or a link to one. On a
    file it goes to the right column, which has text to scroll.

- **0.3.7** (Fred, 2026-12-27):
  - Plain `g` opens the help and closes it. In a prompt or menu, where `g`
    is text, `Ctrl+G` does, and closing it goes back to the prompt.
  - The bottom row shows `g Help` and `q Quit`. `g g` is gone; `Home` goes
    to the first row.
  - Needs `libtam` 0.47.0.

- **0.3.8** (Fred, 2026-12-27):
  - `G`, `h` and `l` are gone. `End`, the left arrow and `Enter` do those
    jobs. `j` and `k` stay beside the arrows.
  - Go to the parent folder stays in the menu, without a key of its own.

- **0.3.9** (2026-12-27):
  - `Enter`, `Ctrl+O` and the menu's Open show a file through `tam-open`,
    which chooses the program. The folder is read again afterwards, and the
    row, lock and find stay.
  - A link to a file opens that file from here; it used to go to the file's
    folder. A click still goes there.
  - Needs `libtam` 0.47.1 and `tam-open` 0.3.1.

- **Shell folder (version unassigned)**
  - `--cwd-file` for shell `cd`-on-exit integration. File rules are
    `tam-open`'s job, not this program's.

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

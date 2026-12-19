# Ideas from shfm

## What it is

- **Maintainer:** Dylan Araps (same author as dfm and fff).
  **Language:** POSIX shell. **Licence:** MIT per survey/package
  metadata; licence file not read this run, treat as unverified.
  **Status:** packaged 0.4.2 per survey; upstream activity
  unverified.
- **Repo:** <https://github.com/dylanaraps/shfm>
- **Layout:** single-file shell TUI; keys `j/k/l/h/g/G`, `:` cd,
  `/` search, `-` last dir, `~` home, `!` shell, `.` hidden, `?`
  help. Partial redraw, works at very small terminal sizes.
- **Size:** “tiny, single file, no compilation” per README; no
  byte figure. Its real dependency claim is the interesting one:
  POSIX shell plus `[`, `printf`, `dd`, `stty` only.
- **Grade for tam-file: B− — the dependency floor and filename
  hygiene lessons are excellent; the shell implementation is a
  dead end tam-file already passed (dfm is its own successor).**

## Ideas worth taking

- **Dependency floor stated as a list — adopt as a review rule
  (PH01).** shfm names exactly four external utilities and
  justifies avoiding `tput` (POSIX specifies only three operands;
  terminfo names vary by implementation — README portability
  notes). Tam-file's equivalent floor is “POSIX libc + libtam”
  (PH01 decision), and the review rule transfers: every added
  external call (PH04 tools) must be named, optional, and have a
  fallback. The tput argument also supports hand-rolled VT100
  output in libtam over terminfo assumptions on `TERM=linux`.
- **Hostile filenames handled correctly — adopt (PH02/PH03).**
  shfm “correctly handles files with funky names (newlines,
  etc)”. Tam-file must pass the same bar in both directions:
  display sanitisation (control characters escaped, never raw —
  synthesis requires full escaped paths in Review) *and*
  argv-safe passing to workers/tools (no shell-string building
  anywhere in PH03). Add newline/leading-dash/quote fixtures to
  the PH03 selection tests; this is where script managers die
  and C must be boring.
- **Works at very small sizes, partial redraw — adopt (PH01).**
  Same floor as noice/dfm: a listing that works at 40x24 with
  partial updates is the acceptance test, not an aspiration.
  shfm's “going up directories should center entry” is a small,
  concrete PH02 navigation rule worth adopting verbatim into
  the browser milestone notes.
- **Opener as an external script seam (`SHFM_OPENER`) — adopt
  (PH02/PH06).** One env var naming a script that receives the
  full path, with `$EDITOR`/`vi` fallback, is the minimal form
  of PH02's file-opener rules (0.2.3: MIME/extension dispatch,
  open-with fallback). Tam-file version: INI opener rules first,
  a single user opener command as override; the script receives
  argv, never a shell-evaluated string.
- **Cd-on-exit to stdout, works in `$(...)` — adopt (PH02).**
  `cd "$(shfm)"`, `var=$(shfm)`, `shfm > file` all work because
  stdout is reserved for the path. Tam-file's `--cwd-file`
  (0.2.3) should preserve that discipline: diagnostics to the
  UI/stderr, machine output pure.

## Things to avoid

- **POSIX-shell TUI as an implementation path — reject.**
  Filename quoting, `stty` termios handling and per-keypress shell
  costs are exactly what C17+libtam exists to avoid. shfm's
  value is as a checklist, not a codebase.
- **“Maybe file operations” TODO as a roadmap — reject.** The
  README todo lists file operations as unfinished; tam-file PH03
  is precisely the operation layer (tasks, progress, `tam_fs_tree`
  safety). A browser that cannot operate is a demo, however tiny.
- **Unverified licence for any reuse — reject until read.**
  MIT per metadata only; nothing is copied from shfm regardless.
- **Raw escape sequences bypassing libtam in tam-file — reject.**
  The VT100 floor belongs inside `tam_tty`; tam-file code calls
  libtam, it does not emit escapes ad hoc (PH01 has that layering).

## Where to look

- README (features, keybinds, cd-on-exit, opener, portability notes):
  `raw.githubusercontent.com/dylanaraps/shfm/master/README`
- <https://github.com/dylanaraps/shfm>

## Evidence

- **README-only**, 2026-12-19: README read in full from the repo.
- Gaps: licence file not read, script source not read, no run.
  Dependency and small-size claims are the author's README
  statements; mitre status (0.4.2 packaging) is survey metadata.

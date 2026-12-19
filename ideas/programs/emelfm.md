# Ideas from emelFM / emelFM2

## What it is

GTK orthodox (two/three-pane) graphical file managers for Linux/BSD:
emelFM by Michael Clark (GPL-2.0-or-later) and its successor emelFM2
by tooar (GPL-3.0-or-later), both in C against GTK+2. emelFM2 is a
deliberate compilation of the best features of other managers, with
flexible user-defined file-typing actions, a built-in command line and
output pane. emelFM2 0.9.1 (2014) is no longer maintained.

- Era: GTK+2 desktop era; emelFM2 last release 0.9.1 in 2014.
- Maintainer/vendor: Michael Clark (emelFM); tooar (emelFM2).
- Language/platform: C; Linux/BSD Unix-like, X11/GTK+2.
- Licence: GPL-3.0-or-later (emelFM2); GPL-2.0-or-later (emelFM).
- Status: dead, no longer maintained.
- Repository: `https://github.com/tom2tom/emelfm2` (mirror/fork).

## Ideas worth taking

- **File-typing rule system — adopt.** emelFM's flexible user-defined
  actions by file type are the direct ancestor of a tam-file opener
  table: pattern, then action, editable in INI. On `TERM=linux` this
  stays honest because the action is a real command shown before it
  runs, and the shared keymap can name the same verbs.
- **Output pane under the panes — consider.** A combined command line
  and output area lets the manager run a tool and show its results
  without leaving the screen. In a 24-row terminal this must be a
  temporary overlay that gives its rows back, never a permanent panel
  that shrinks every listing; and long output must be non-blocking
  with cancel.
- **Three-pane layout — consider.** A third pane for preview or
  destination is worth one experiment, but at 24 rows it costs listing
  height. Prefer making the second pane earn its place (below) over
  fixing three panes in the layout.

## Things to avoid

- **GTK dependency as a lifespan — reject.** emelFM2 died with GTK+2.
  A file manager chained to a desktop toolkit dies when the toolkit
  does. tam-file's pure C17+libtam core is the counter-lesson: depend
  on the terminal and the filesystem, nothing heavier.
- **GUI boundary features — reject.** Drag-and-drop, window nesting
  and X11 assumptions do not transfer to a kernel VT. Take the typing
  rules and the output idea; leave the toolkit.

## Where to look

- Man page credits (primary-ish, per CSV) and LinuxLinks for language
  and maintenance status.
- `https://github.com/tom2tom/emelfm2` — mirror/fork, not original
  upstream; flagged as such in the CSV.

## Evidence

Mostly secondary with primary-ish fragments, dated 2026-12-19. Source:
historical row of `ideas/linux-file-managers-2026-12-19.csv`. Gaps: no
source tree was read for this report; licence variants are as recorded
in the CSV (emelFM2 GPL-3.0-or-later, emelFM GPL-2.0-or-later).

# Ideas from Disk Order

## What it is

A macOS dual-pane graphical file manager by the LikeMac Group, included
in the survey only as a seed check: it is not a Linux or terminal
program. Per comparison tables it reached v3.0 in 2008 (secondary).

- Era: 2000s Macintosh GUI era; v3.0 in 2008 per comparison tables.
- Maintainer/vendor: LikeMac Group.
- Language/platform: not verified; macOS.
- Licence: proprietary (per CSV; no primary source found).
- Status: historical/dead.
- Repository: none found.

## Ideas worth taking

- **Point either pane at a remote place — consider.** Disk Order's
  built-in FTP client could be opened in either pane, so "local here,
  remote there" is a pane choice, not a separate transfer tool. For
  tam-file the transferable form is narrower: a pane whose backend is
  an archive or a mounted remote directory, with the same verbs as a
  local pane, and unsafe operations refused rather than reinterpreted.
  Pure C17+libtam can hold that seam; a proprietary macOS FTP stack
  cannot be reused and is not needed.
- **Archives as folders — consider.** Browsing TAR/GZ/BZ2/ZIP contents
  in place is now table stakes and fits a read-only first step through
  `tam_fs_tree` guards. Extraction to a real directory stays an
  explicit, confirmed operation.
- **Keyboard-only operation with custom shortcuts — consider.** A GUI
  program that can be driven entirely from the keyboard, with shortcuts
  the user can rebind, is the GUI ancestor of tam-file's shared keymap
  loaded from INI. The transferable part is the rebindable map, not
  the window system.

## Things to avoid

- **macOS GUI runtime — reject.** Cocoa, Finder integration and
  drag-and-drop assumptions have no place in a `TERM=linux` 24-row
  terminal program. Nothing here justifies a GUI dependency.
- **Silent protocol blending — reject.** Treating FTP exactly like a
  local directory hides latency, partial failures and permission
  differences. Any remote pane must label its backend in its header
  and fail visibly, never present a guessed listing as real.

## Where to look

- No primary source found (CSV). The survey row itself, in
  `ideas/linux-file-managers-2026-12-19.csv`, is the record; its
  feature list comes from comparison tables.

## Evidence

Secondary and thin, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv` and the research notes.
Gaps: language not verified; licence recorded as proprietary from the
CSV without a primary source; the v3.0/2008 date is from comparison
tables, not the vendor. This program was included to close a seed
check, not as a design source.

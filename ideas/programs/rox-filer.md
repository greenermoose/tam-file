# Ideas from ROX-Filer

## What it is

Thomas Leonard's spatial graphical filer for Linux/Unix (X11), built
on RISC OS ideas: application directories (installing a program means
copying a directory), drag-and-drop file exchange between small
programs (XDS, the X Device Sharing protocol), and a pinboard/panels
desktop. Discontinued at 2.11 in 2011. It is a flagged GUI/spatial
boundary case in the survey — influential, not a terminal program.

- Era: RISC OS lineage carried to X11 Unix; discontinued 2.11 (2011).
- Maintainer/vendor: Thomas Leonard.
- Language/platform: not verified in sources read (GTK+ per CSV);
  Linux/Unix, X11.
- Licence: GPL-2.0-or-later.
- Status: discontinued.
- Repository: `https://github.com/rox-desktop/rox-filer`.

## Ideas worth taking

- **Application as a directory — consider.** ROX's claim that an
  application is a directory you copy inverts the installer model.
  In terminal terms the transferable form is modest: a directory of
  launchers/openers the user can inspect, copy and edit as plain text,
  rather than settings buried in a binary store. It fits tam-file's
  INI opener table and the Lua user-command seam.
- **Destination-first save — consider.** ROX's load/save-by-dragging
  puts the destination in charge: you drag the file to where it should
  go. The keyboard equivalent is exactly the orthodox grammar — source
  panel, destination panel, copy named before it runs. Worth naming
  explicitly in tam-file's paste flow: show the destination folder in
  every confirm, never just the file count.
- **Small programs exchanging files — consider.** ROX's philosophy of
  tiny tools passing files by drag-and-drop maps to tam-file staying a
  browser-plus-operations core that hands off to `$EDITOR`, pagers and
  user commands by path, instead of absorbing every job.

## Things to avoid

- **Spatial GUI model — reject.** Pinboards, icons-as-places and
  window memory cost screen space a 24-row VT does not have, and assume
  a pointing device and X11. tam-file's list-plus-panels model is the
  deliberate opposite.
- **XDS/drag-and-drop protocols — reject.** X11-only interchange has no
  `TERM=linux` equivalent worth building. Paths and the marked set are
  the interchange format.

## Where to look

- Wikipedia and the ROX manual (secondary, per CSV); the repository at
  `https://github.com/rox-desktop/rox-filer` was not read for this report.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: programming language
not verified in the sources read (CSV records GTK+); no source tree was
read; discontinuation rests on the CSV's 2.11/2011 record.

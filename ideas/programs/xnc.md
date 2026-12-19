# Ideas from X Northern Captain (xnc)

## What it is

Leo Khramov's X11 graphical two-panel file manager in C++ for Linux
and the BSDs (also Solaris): a virtual filesystem spanning
TAR/ZIP/GZIP/BZIP2/RAR/RPM/DEB/LHA and FTP presented as if a normal
filesystem, the multi-window IVES viewer/editor (ASCII/hex/images), a
built-in xterminal, a user menu, drag-and-drop and an `xncsetup`
configurator. Dead since 5.0.4 in 2004; upstream disappeared (per CSV).

- Era: 1990s–2004, X11 desktop era.
- Maintainer/vendor: Leo Khramov (Khramov Leonid).
- Language/platform: C++; X11 Linux, FreeBSD, OpenBSD, NetBSD, Solaris.
- Licence: GPL (GPLv2 per FreshPorts, per CSV).
- Status: dead (5.0.4, 2004).
- Repository: `https://github.com/NorthernCaptain/xnc` — GitHub mirror,
  may not be upstream (flagged in CSV as partial).

## Ideas worth taking

- **Archive-as-filesystem uniformity — consider.** xnc treated every
  archive format and FTP as just another directory in either pane.
  tam-file's disciplined version: read/browse archives as listings
  through `tam_fs_tree` safety checks, label the backend in the pane
  header, and keep extraction/writes as explicit confirmed operations.
  Uniform verbs, honest backends.
- **Viewer/editor integration — consider.** IVES put ASCII, hex and
  image viewing plus editing one keystroke away. The terminal version
  is a built-in read-only viewer (text/hex) and an `$EDITOR` handoff
  for writes, both non-blocking to leave. Images do not belong in a
  24-row `TERM=linux` core path.
- **User menu — consider.** A user-editable menu of commands (xnc's
  user menu) is the ancestor of tam-file's INI/Lua user commands:
  plain text the user owns, bound through the shared keymap.

## Things to avoid

- **X11 GUI runtime — reject.** Windows, drag-and-drop and X11 clients
  are outside a kernel-VT terminal program by definition. xnc is a
  flagged GUI boundary case; take the VFS seam, not the toolkit.
- **Dead-upstream mirror as a base — reject.** The GitHub mirror may
  not be upstream and the project died in 2004. Historical reference
  only; nothing to build on.

## Where to look

- `https://github.com/NorthernCaptain/xnc` (mirror, flagged partial in
  the CSV); FreshPorts for the GPLv2 record.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: the repository may
not be upstream; GPL stated as GPLv2 per FreshPorts, not verified
against a licence file read for this report; no source was read.

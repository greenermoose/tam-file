# Ideas from far2l

## What it is

- **Maintainer:** elfmz (handle; full name not in sources checked).
- **Language/runtime:** C++/C; TTY plus wxWidgets/SDL GUI backends.
- **Licence:** GNU GPLv2 (README inspected this run).
- **Status/version:** beta ("Use at your own risk"); CSV reports 2.9.1
  Oct 2026 from packaging sources — release date not verified here.
- **Repo:** https://github.com/elfmz/far2l
- **Layout:** FAR Manager v2 dual panels, built-in editor/terminal,
  macros, large plugin set (NetRocks: SFTP/SCP/FTP/SMB/NFS/WebDAV/S3).
- **Size/startup:** not project-reported in sources inspected.

## Ideas worth taking

- **Plugin taxonomy by capability — consider (PH04/PH06).** far2l's
  plugins split cleanly by job (NetRocks transport, colorer editor,
  tmppanel temporary panel, Transformer command transforms). tam-file
  has no plugin loader (INI + `tam_exec` hooks instead), but the
  taxonomy is a good checklist for which seams deserve hooks: opener,
  previewer, transformer, remote backend.
- **TTY-to-GUI backend ladder with graceful downgrade — consider
  (PH06).** One core, TTY first, GUI when available. That mirrors
  tam-pane/tam-last sharing state: build the VT/`TERM=linux` path
  first-class, treat richer frontends as optional skins.
- **Temporary panel — consider (PH04).** tmppanel (a panel holding a
  saved snapshot listing) is mc's Panelize by another name; converging
  evidence from two orthodox managers strengthens that idea for
  tam-file's search results (see mc report).
- **Pre-operation conflict listing — adopt (PH03, 0.3.2).** FAR-family
  managers enumerate conflicts before copying; tam-file's planned
  no-overwrite handling should likewise list, then apply.

## Things to avoid

- **C++/wxWidgets/SDL stack and plugin ABI — reject.** Zero-external-
  deps C17 is a stated tam-file decision; far2l is consulted, not linked.
- **X11/desktop-shortcut key assumptions — reject.** README itself
  warns Alt+F1/F2/F7 collide with GNOME/KDE globals. tam-file must
  work bare on a VT and inside tam-pane; keys come from tam-idol.
- **Breadth-by-default (every protocol built in) — reject.** NetRocks'
  protocol list is rclone/sshfs territory for PH06, not day-one scope.

## Where to look

- README (raw): https://raw.githubusercontent.com/elfmz/far2l/master/README.md
  — plugin list, licence, keyboard-shortcut warning, build notes.
- `HACKING.md`, `plugins/python/...` readme (named in README).

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch. No source read, no run test.
- Unverified: exact latest release/date, maintainer full name,
  plugin-by-plugin quality.

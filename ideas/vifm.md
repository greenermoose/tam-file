# Ideas from Vifm

## What it is

- **Maintainer:** Ken Steen (original, 2001–2011); xaizek (maintainer
  since 2011), per CSV. Full name not in primary sources checked.
- **Language/runtime:** C with ncurses; Lua plugin API (CSV/manual).
- **Licence:** GPL-2.0-or-later (CSV; upstream repo
  https://github.com/vifm/vifm lists GPL-2.0).
- **Status/version:** active. README fetched this run is headed
  "Version 0.15. This file last updated on 17 June 2026"; Debian
  unstable manual this run is 0.14.5-1; CSV records v0.14.5 (Oct 2026).
  Version labelling differs between README and packaged manual —
  flagged in Evidence, not resolved here.
- **Repo:** https://github.com/vifm/vifm ; manual via Debian manpages.
- **Layout:** one or two panes plus column/grid/tree/Miller/compare
  views over one selection model; Vim modes/registers/commands,
  options, trash, undo/redo, background operations.
- **Size/startup:** not project-reported in sources inspected; none
  claimed here.

Prior manual notes (2026-12-16) preserved below; expanded 2026-12-19
from the upstream README and the Debian-hosted vifm(1) manual.

## Ideas worth taking

- **Give each view its own filter — consider.** Vifm searches within
  the filtered list. Retain tam-file's separate Find and Filter prompts.
  If Find fails under a filter, say “No match in 8 visible entries”
  and offer Clear filter. A false impression that a file disappeared
  is particularly costly when returning to a saved folder view.
- **Return to earlier lists — consider.** Vifm recalls recent menus.
  Try recalling just the last recursive result list. This supports
  repeated inspection with bounded memory and no disk history.
  (Manual this run: "Menus history" section exists in vifm(1).)
- **Many views, one selection model — consider (PH05).** Manual this
  run lists column view, custom/compare views, tree keys alongside
  the two-pane default. The transferable design is layout-independent
  selection/operations (PH05 tabs; PH04 preview), so a second view is
  a view, not a fork. tam-file's default stays Miller columns (PH01).
- **Undo/redo of file operations + trash — adopt the principle
  (PH03/PH05).** vifm pairs background operations with undo and a
  trash directory (manual: "Trash directory", "Cancellation",
  command backgrounding). tam-file's forms: PH03 worker ops logged
  with undo where safe, PH05 FreeDesktop Trash as the delete default.
  Overwrite-paste stays non-undoable and must say so.
- **Background operations with cancellation — adopt (PH03, 0.3.1).**
  Already the planned worker/task-overlay design; vifm is a second
  orthodox-era precedent that long ops must not freeze navigation.

## Things to avoid

- **Stacking several kinds of filters — reject.** A narrow status row
  cannot explain several independent reasons for a missing file. Keep
  one visible expression and restore its previous value on cancel.
- **Vim modal/chord system as the default — reject.** Modes, counts,
  registers and `:` commands are powerful for Vim users, but tam-file's
  default is the shared tam-idol keymap (no vim-chord default mode);
  vim chords only via user `keymap.ini` (PH05, 0.5.3).
- **Lua plugin runtime inside tam-file — reject as mechanism.**
  Study vifm's plugin surface for seam design (PH06), but tam-file's
  decided seam is INI + `tam_exec` hooks; no embedded scripting
  runtime in the C17 zero-deps build.
- **Client-server/multi-instance coupling — reject.** Manual's
  client-server section is more architecture than a single-instance
  VT manager needs (PH06 divergence is libtam-native, not RPC).

## Where to look

[Vifm manual](https://manpages.debian.org/unstable/vifm/vifm.1.en.html)
under filters, local filter and menu history. Check the
[release notes](https://github.com/vifm/vifm/releases) for version differences.
This run also: upstream README (raw master, "Version 0.15" header,
resources/install sections) —
https://raw.githubusercontent.com/vifm/vifm/master/README.md

## Evidence

- Grade: **docs-read**. Checked 2026-12-19: upstream README via
  web_fetch and vifm(1) via manpages.debian.org (unstable, 0.14.5-1;
  table of contents + description/sections fetched, full 350 KB page
  not read end-to-end). No source read, no run test. Prior notes
  2026-12-16 covered the 0.14 family.
- Unverified: reconciling "0.15" README vs 0.14.5 packaged manual;
  maintainer full name; Lua plugin API surface in detail.

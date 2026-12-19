# Ideas from nnn

## What it is

- **Maintainer:** Arun Prakash Jana (`jarun`). **Language:** C
  (ncursesw, optional libreadline). **Licence:** BSD-2-Clause.
  **Status:** active; 5.3 current line (survey date 2026-08-15,
  corroborated by wiki “from version 5.3” previewer notes).
- **Repo:** <https://github.com/jarun/nnn>; wiki
  <https://github.com/jarun/nnn/wiki> (Concepts, Usage,
  Performance, Live-previews read 2026-12-19).
- **Layout:** single pane, “unorthodox”: locations as up to 8
  *contexts* (tabs/workspaces), Tab/Shift+Tab cycling,
  type-to-nav, search-as-you-type. Dual-pane is rejected in
  favour of contexts (wiki Concepts).
- **Size — project-reported:** README ~150KiB binary, <3.5MB RSS
  “typically”. Wiki Performance corroborates method (pre-filtered
  sort, no filename copying, partial redraw) with Feb 2026
  self-captures (disk-usage 4.153s → 0.748s uncached) — credible
  method, author machine, not independent. PH06 must measure
  tam-file itself; do not quote nnn figures as targets-as-facts.
- **Grade for tam-file: A — frugality/contexts reference for this
  category.** BSD-2 C fits the stack shape.

## Ideas worth taking

- **Collect across folders — consider.** nnn can carry a selection across
  directories and contexts. Let a user add two receipts from Downloads
  and one from Mail, then review all three grouped by parent before
  copying. Distinguish an explicit addition from replacing a copy set.
  (PH03 register 0.3.0: freeze accepted set, recheck identity.)
- **Compact location indicators — consider.** nnn identifies the current
  and other active contexts separately. For narrow tabs show the current
  folder and a position such as [2/3]. Keep the other names in a switcher.
  (Wiki: current reverse-video, others underlined, per-context
  colours `NNN_COLORS`. PH05 glyphs first, colour second — VT-safe.)
- **New context copies previous state — consider (PH05).**
  Wiki Concepts states this outright. Inheriting cwd/sort/filter
  on tab creation prevents wrong-folder pastes; fits PH05 per-tab
  state (0.5.0) and rover's startup-seeding from the other side.
- **Type-to-nav + `/` filter, “Arrows, /, q suffice” — adopt
  (PH02).** Search-as-you-type narrows the visible list without
  touching marks (PH02 find/filter 0.2.1–0.2.2). Proof a minimal
  gesture set carries daily use at 24 rows; bindings stay
  `tam-idol`, not nnn defaults.
- **FIFO live previews — consider contract (PH04).** Hovered path
  to `NNN_FIFO`, external previewer renders; since 5.3 also two
  built-in text previewers, one plugin-overridable. Adopt the
  contract via `tam_exec` workers (path in, preview out,
  superseded jobs discarded, built-in text fallback), not a
  literal FIFO file.
- **Almost no config needed — consider discipline (PH01).**
  Works fully unconfigured; knobs are env vars/flags. Transfer
  the discipline (sane defaults, no config required), not the
  mechanism: tam-file config is INI via `tam_ini` (PH01), at
  most a few `TAMFILE_*` one-run overrides.
- **Batch rename, picker, disk-usage, stdin list — adopt
  (planned).** PH04 editor rename (0.4.3), PH05 `--chooser-file`
  (0.5.2), PH02 `--cwd-file` (0.2.3), PH04 results listing.
  nnn confirms all four seams; none needs its plugin system.

## Things to avoid

- **Automatic selection file — reject.** nnn writes absolute paths to
  .selection. A session-only register avoids leaving private names behind
  or letting a second instance change a pending operation.
- **Env vars as configuration — reject.** Undiscoverable on VT,
  unreviewable in `tam-edit`, leaks to every child. INI (PH01).
- **Plugin hotkeys/repository as extension model — reject.**
  PH06: no plugin ABI/Lua runtime; integrations are external
  commands with contracts. INI-bound user commands only.
- **Default `rm -rf`, trash optional — reject.** Wiki Usage:
  gio/trash-cli optional, default `rm -rf`. Tam-file inverts:
  XDG Trash default (PH05), reviewed permanent delete, all via
  `tam_fs_tree` (PH03).
- **Patch framework per preference — reject.** Behaviour choices
  go in INI/`keymap.ini` (PH05), not source patches Fred must
  reapply.
- **Quoting 150KiB/<3.5MB as established fact — reject.** Cite
  as project claims; PH06 (0.6.2) measures cold-start/RSS here.

## Where to look

[Concepts](https://github.com/jarun/nnn/wiki/concepts), especially Contexts,
Dual pane and Selection. Check src/nnn.c before implementing.

- Wiki read this run: Concepts, Usage (deps/opener), Performance
  (techniques + Feb 2026 timings), Live-previews (FIFO, 5.3).
- README: `raw.githubusercontent.com/jarun/nnn/master/README.md`
- Source check before implementing: `src/nnn.c` in the repo.

## Evidence

- **docs-read**, 2026-12-19: README + Concepts/Usage/Performance/
  Live-previews wiki pages. Deepens the 2026-12-16 note above;
  its two consider/reject ideas are preserved verbatim.
- Gaps: `src/nnn.c` not read, no build/run, no independent
  measurement. 5.3 release date survey-secondary (wiki wording
  corroborates the version line only).

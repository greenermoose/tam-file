# Ideas from Demos Commander (deco)

## What it is

- **Maintainer:** Serge Vakulenko (sergev).
- **Language/runtime:** C, ncurses (CSV; README itself emphasises small footprint indirectly — see Evidence).
- **Licence:** MIT ("Sources are distributed freely under the terms of
  MIT license", README.txt inspected this run).
- **Status/version:** historical; CSV records last release 3.9 in 2001
  and no active development. GitHub API (via curl probe this run) showed
  `pushed_at` 2024-02-14 and licence MIT — a preservation push, not
  evidence of active development. Version not verified in README.
- **Repo:** https://github.com/sergev/deco
- **Layout:** two panels, arrow-key cursor, Insert selects files (not
  directories), function keys operate.
- **Size/startup:** CSV reports "<1 MiB RAM, few hundred KiB" — treat as
  **project/secondary-reported and unbenchmarked here**; the short
  README inspected states no numbers.

## Ideas worth taking

- **Rescue-grade minimalism — consider (PH06).** deco's lesson is a
  budget, not a feature: a two-panel manager that fits rescue disks and
  486-class hardware. For tam-file this becomes the PH06 acceptance
  question — cold-start/RSS budgets and a mode that works when tam-pane
  does not — not a separate program.
- **Visible function-key bar — adopt (PH02/PH05).** The orthodox F-key
  grammar (copy/move/view/edit/delete named in a footer) is the
  discoverability baseline mc also uses. On a 24-row `TERM=linux` VT a
  one-row contextual hint costs little and teaches the keymap.
- **Insert-selects-files-only — consider (PH03, 0.3.0).** Excluding
  directories from the tagged set by default prevents the classic
  accident of recursively copying a marked directory tree. tam-file
  should decide this explicitly in its selection model.

## Things to avoid

- **Reviving or forking a dormant codebase — reject.** 2001-era code
  predates tam_fs_tree safety, UTF-8 handling expectations, and the
  worker model; take the budget lesson only.
- **ncurses assumption — reject as a requirement.** tam-file renders
  through libtam/`tam_tty`; deco is a benchmark for footprint, not a
  toolkit choice.

## Where to look

- README.txt (raw): https://raw.githubusercontent.com/sergev/deco/main/README.txt
- Repo home: https://github.com/sergev/deco (description: "Demos
  Commander, dual-pane orthodox file manager").
- Research rows: CSV (deco); research .md orthodox table.

## Evidence

- Grade: **README-only**. Checked 2026-12-19: README.txt (614 bytes,
  fetched in full) and repo/API metadata probed via curl. No source
  read this run; the <1 MiB figure comes from the CSV/research, flagged
  unbenchmarked.
- Unverified: exact latest version, current buildability, footprint.

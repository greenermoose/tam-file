# Ideas from File Commander (VioletGiraffe) / fcterm

## What it is

- **Maintainer:** Violet Giraffe (VioletGiraffe).
- **Language/runtime:** C++23; Qt 6.8+ GUI, ncursesw terminal UI
  (`fcterm`) over the same core (README inspected this run).
- **Licence:** CSV records Apache-2.0; not stated in the README
  inspected this run — unverified here.
- **Status/version:** active; CSV reports 2.0.0 on 2026-12-04 from
  releases — date not verified here. Windows primary, macOS/Linux
  supported, FreeBSD best-effort.
- **Repo:** https://github.com/VioletGiraffe/file-commander
- **Layout:** dual panels with tabs (per-tab sorting/columns/name
  filter), favorites (Ctrl+D), F3 viewer / Ctrl+Shift+Q quick view in
  the other panel, F4 editor, F5/F6/F8 operations.
- **Size/startup:** not project-reported in sources inspected.

## Ideas worth taking

- **Same core/settings/tabs in GUI and TUI — adopt as direction
  (PH06).** `fcterm` is the same manager in a terminal, auto-selected
  with no display (Linux) or over SSH (macOS). For Tamlinux this is
  the tam-pane/tam-last split: one state model, VT path first-class,
  richer frontend optional. Shared settings must not drag Qt in.
- **Conflicts listed before the operation starts — adopt (PH03,
  0.3.2).** README states this explicitly, with pause/cancel during
  the run and links copied as links. All three map onto tam-file's
  worker + `tam_fs_tree` no-follow/no-overwrite design.
- **Per-tab sort/columns/filter — adopt (PH05).** Each tab keeps its
  own view state; tam-file's multi-tab workspace (PH05) and per-folder
  persistence (PH02) should carry filter/sort per tab, visibly.
- **Search results sent to a panel — consider (PH04).** Content+name
  search (regex, excluded folders) whose results behave like one
  folder's files converges with mc Panelize; one operable result list
  is the settled pattern.
- **Batch rename with live preview and undo — adopt (PH04, 0.4.3).**
  Live preview before apply is the safety core; tam-file adds editor-
  based rename with collision/cycle validation.

## Things to avoid

- **Qt6/C++23 weight — reject for tam-file.** Right for its GUI
  audience; incompatible with pure-C17, zero-deps, old-hardware goals.
- **Themes that change more than colours — reject (PH05 boundary).**
  README celebrates themes altering behaviour/layout. tam-file's
  `theme.ini` changes colours; layout surprises break muscle memory.
- **F8 split (trash vs permanent) without undo emphasis — caution.**
  tam-file defaults to FreeDesktop Trash (PH05); permanent delete
  stays a separate, louder decision.

## Where to look

- README (raw): https://raw.githubusercontent.com/VioletGiraffe/file-commander/master/README.md
  — features, Terminal UI section, build requirements (Qt 6.8+).
- `FEATURES.md`, `doc/plugins.md` (named in README; not opened).

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch. No source read, no run test.
- Unverified: licence, release date/version, plugin interface quality.

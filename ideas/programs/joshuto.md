# Ideas from joshuto

## What it is

- **Maintainer:** Jiayi Zhao (`kamiyaa`).  - **Language:** Rust (README
requires cargo/rustc ≥ 1.90).  - **Licence:** LGPL-3.0 (LICENSE file
is LGPL v3 text; “-only vs -or-later” varies among packagers,
per CSV).  - **Status/version:** Active/maintenance. Latest release
`v0.9.9` (2025-05-20 per CSV; releases API confirms `v0.9.9` latest
seen 2026-12-19).  - **Repo:** <https://github.com/kamiyaa/joshuto> -
**Layout:** Ranger-like Miller columns (parent/current/preview), tabs,
devicons, file + image previews.  - **Claimed size/perf:** No quantified
size/RSS/startup claims in README read. Async cut/copy/paste is listed
as a feature (CSV/research) — project-reported, unbenchmarked.

## Ideas worth taking

- **Async cut/copy/paste with a visible task view — adopt pattern
(PH03).** `w` shows tasks; file ops run in background. Reinforces
tam-file’s PH03 worker queue + task overlay (0.3.1) with
progress/cancellation; `p o` (paste-with-overwrite) is a useful
explicit-overwrite chord to consider in `keymap.ini`, never a
silent default.  - **Bulk rename — adopt (PH04).** Listed feature;
tam-file’s plan (open selection in `$EDITOR`/`tam-edit`, validate
collisions/cycles, apply atomically, PH04 0.4.3) is the safer form
of the same idea — validate the whole set before touching disk.
- **fzf + zoxide integration with fallbacks — adopt (PH04).**
Optional `fzf` fuzzy search and `zoxide` jumps, like tam-file’s
planned delegation (0.4.2). The pattern matters more than the tools:
external finder/jumper if present, built-in incremental find if absent.
- **File-chooser mode — adopt (PH05).** Joshuto ships a chooser mode;
tam-file plans `--chooser-file` with a stable output contract (PH05,
0.5.2). Study its CLI contract shape when defining ours.  - **Trash —
adopt (PH05).** Trash support aligns with FreeDesktop Trash in PH05
(restore metadata, cross-filesystem moves, permanent delete behind
confirmation).  - **Split TOML configs as a checklist — consider.**
`joshuto.toml` / `keymap.toml` / `mimetype.toml` / `theme.toml` /
`bookmarks.toml` is a clean enumeration of what tam-file’s INI files
must cover: general, keymap, MIME/openers, theme, bookmarks (PH01/PH05).

## Things to avoid

- **Rust runtime + devicons/Nerd Fonts — reject.** Pure C17+libtam
only; icons must fall back to text on `TERM=linux`. Clipboard via
`xsel`/`xclip`/`wl-clipboard` (README deps) is fine as external tools,
not a runtime.  - **TOML keymap/mimetype/theme — reject.** INI via
`tam_ini` is the Tamlinux house style (P01).  - **Vim-style doubled
chords as defaults (`dd` delete/cut, `yy`, `pp`, `gg`) — reject as
built-in defaults.** Shared tam-idol keymap owns defaults; doubled
chords may be supplied by a user `keymap.ini` (PH05), not shipped
as a mode. Note the README’s own `dd` ambiguity (delete *and*
cut listed) — a cautionary example.  - **Cursor keys `Ctrl+U/D`
page bindings colliding with shell norms — consider only in user
keymap.** tam-idol decides.

## Where to look

- README:
<https://raw.githubusercontent.com/kamiyaa/joshuto/main/README.md>
(Dependencies, Navigation/Tab/File Operations tables, Configuration
file list, Features).  - `config/` examples linked from README:
`joshuto.toml`, `keymap.toml`, `mimetype.toml`, `theme.toml`,
`bookmarks.toml`.  - LICENSE (main): LGPL-3.0 text.

## Evidence

- **Grade: README-only** (plus releases API). Inspected 2026-12-19: raw
README (main), LICENSE, releases API (`v0.9.9` latest). No source read,
nothing run.  - **Gaps:** async implementation, image-preview protocol
handling, chooser contract details, licence “only vs or-later”
header in source files, later-commit cadence.  - Perf claims: none
quantified in sources read; async-ops claim is project-reported.

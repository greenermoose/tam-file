# Ideas from Fyzenor

## What it is

- **Maintainer:** Bimbok (GitHub handle; LICENSE “Copyright (c)
2026 Bimbok and contributors”).  - **Language:** C++17; embedded
Lua 5.4+/5.5 plugins; Neovim plugin in Lua.  - **Licence:** MIT.
- **Status/version:** Active, very new. Created 2025-11-23 per
CSV; README badge/current release `v4.6.0` seen 2026-12-19. Small
community.  - **Repo:** <https://github.com/Bimbok/fyzenor> — docs
<https://fyzenor.vercel.app/> - **Layout:** Three-pane Miller columns,
optional dual-pane (`F2`/`Tab`), 2D media grid (`V`), full-screen
preview (`F`/`F7`), disk-usage view (`U`), trash manager (`T`),
task queue (`w`).  - **Claimed size/perf:** “Fast, modular”,
“zero-flicker” / DEC 2026 synchronized previews (README). No
binary/RSS numbers — project-reported, unbenchmarked.

## Ideas worth taking

- **Undo/redo semantics — adopt (PH03).** Undo/redo of rename,
bulk rename, move, paste (`u`/`R`); copy-undo trashes the duplicate,
overwrite-paste is never undoable. This is the sharpest safety rule in
the category: adapt it over `tam_fs_tree` primitives with an operation
log, never following symlinks on undo.  - **XDG Open-With chooser that
saves the default — adopt (PH02).** `O` opens with a chosen app
once, `d` saves default + opens, reading desktop entries/MIME. Maps
directly onto tam-file’s planned opener rules via `tam_exec`
(PH02, 0.2.3) — with INI storage for the saved default, not
desktop-entry rewriting.  - **Archive-as-directory with zip-slip
protection — adopt (PH04).** Enter archive with `l`, leave with
`h`, extract member/selection/all (`e`/`E`). Zip-slip refusal is
a correctness requirement for tam-file’s archive preview/extract
pipeline.  - **Background tasks with pause/resume — adopt (PH03).**
Copy/move/delete/zip/extract/directory-sizing run in background with
a task overlay (`w`); aligns with non-blocking workers + cancellation
in PH03 (0.3.1). Pause/resume is a small step once progress is chunked.
- **Frecency jump sharing the zoxide DB — consider (PH04).** `Z` ranks
directories, sharing zoxide’s database or falling back to a built-in
frecency store. tam-file plan already delegates to `zoxide` with text
fallback (PH04, 0.4.2); sharing the DB avoids a second history file.
- **Lua version claim — consider as seam evidence only.** README
claims Lua 5.4+/5.5 scripts in `~/.config/fyzenor/plugins/`. That
matches Fred’s “5.5 written 5.4-compatible” rule on paper,
but tam-file’s Lua is an external 5.5-written-5.4-compatible seam,
not an embedded plugin runtime (see avoid). Useful as a prior-art
pointer for API shape, not to embed.

## Things to avoid

- **Embedded Lua plugin engine in the core — reject for tam-file.**
Conflicts with pure C17+libtam-only; a bad plugin must not eat the
manager. If Lua ships, it is an out-of-process/external seam (PH06
discussion), justified separately.  - **C++17 core, TOML config
(`config.toml`/`theme.toml`/`keys.toml`) — reject.** tam-file is
C17 with INI config via `tam_ini`; borrow schemas as checklists only.
- **Kitty Graphics + 2D media grid as default — reject as default,
consider later (PH04/PH06).** Synchronized Kitty previews and a media
inspector footer are heavy at 24 rows and useless on `TERM=linux`
without a fallback; text/metadata preview stays primary.  - **Neovim
floating picker / netrw hijack — reject.** tam-file’s editor seam
is `tam-edit`/`tam-view` handoff (PH06), not a Neovim API dependency.
- **Vim-ish defaults everywhere (`jj` style chords, `yy`/`dd`-style
ops in table) — reject as defaults.** Built-in bindings follow the
shared tam-idol keymap; user `keymap.ini` may add chords (PH05).

## Where to look

- README:
<https://raw.githubusercontent.com/Bimbok/fyzenor/main/README.md>
(Highlights, Essential Controls table, Configuration & Plugins,
Neovim Integration).  - Docs hub: <https://fyzenor.vercel.app/> (TOML
schemas, Lua API spec — linked from README, not deep-read this run).
- LICENSE (main): MIT, Copyright Bimbok.

## Evidence

- **Grade: README-only.** Inspected 2026-12-19: raw README
(main, incl. controls/config sections), LICENSE, releases API
(`v4.6.0`). No source read, nothing run.  - **Gaps:** Lua API surface,
undo implementation, zip-slip tests, task pause/resume mechanics,
all perf claims. Feature list is unusually broad for the project’s
age/size — treat every bullet as unverified; possible AI-assisted
development not disclosed in README read.  - Size/perf claims
(“fast”, “zero-flicker”) are project-reported and unbenchmarked.

# Ideas from elio

## What it is

- **Maintainer:** `elio-fm` organisation handle only; no personal name
in README/Cargo.toml.  - **Language:** Rust (edition 2024, `rust-version
= "1.99"` in `Cargo.toml`).  - **Licence:** MIT (GitHub API
`license.spdx_id = MIT`; `Cargo.toml` `license = "MIT"`; no top-level
LICENSE file fetched).  - **Status/version:** Active, very new. Repo
created 2026-03-09, pushed 2026-12-19; latest release `v1.16.0`
seen 2026-12-19.  - **Repo:** <https://github.com/elio-fm/elio>
— docs <https://elio-fm.github.io/docs/> - **Layout:** Three
panes — Places (pinned folders + auto-detected drives/mounts),
Files, Preview. Grid/list views (`v`, `Ctrl++`/`Ctrl+-` zoom),
tabs (`Ctrl+T/W`, 1–9/0).  - **Claimed size/perf:** “Snappy,
batteries-included” (README tagline). No binary/RSS/startup numbers
in README — treat as project-reported only, unbenchmarked here.

## Ideas worth taking

- **Optional-tool preview tiers — consider.** Text/code/data/SQLite,
documents, archives, torrents, ISO, fonts preview out of
the box; richer PDF/media/SVG/archive previews unlock only
if `poppler`/`ffmpeg`/`resvg`/7-Zip present. Fits tam-file’s
`tam_exec` fallback discipline (PH04): core stays pure C17+libtam,
optional externals degrade to a metadata/text preview on
`TERM=linux`.  - **XDG file-chooser portal mode — consider
(PH05).** `elio portal enable/disable/status` registers elio as the
Linux/FreeBSD chooser. tam-file already plans `--chooser-file` +
`tam_portal` (PH05, 0.5.2); elio’s enable/status/disable trio is
a concrete UX shape to mirror, not code to copy (Rust/crossterm).
- **Places sidebar with mounts — adopt as design (PH01/PH05).**
Pinned folders plus auto-detected drives/mounts in a narrow first
column is exactly the left pane the Miller compositor needs; on a
24-row VT it collapses to icons/labels rather than disappearing.  -
**Trash restore + duplicate finder — consider (PH05/PH06).** Built-in
trash/restore/permanent-delete aligns with the planned FreeDesktop Trash
(PH05). Content-hash duplicate finding is useful for refurb cleanup but
must be plan-then-confirm and off the UI thread (non-blocking worker),
never auto-delete.  - **cd-on-exit for many shells — adopt pattern
(PH02).** `elio shell install` for bash/zsh/fish/Nushell/PowerShell,
`q` changes directory, `Q` does not. tam-file’s `--cwd-file` (PH02,
0.2.3) should keep the same `q`/`Q` contract so muscle memory transfers.
- **Grid zoom — consider, low priority.** Grid/list toggle is cheap
in a compositor, but at 24 rows a grid trades rows for columns fast;
ship list-first, grid only if Fred asks.

## Things to avoid

- **Rust runtime, crossterm, Nerd Font requirement — reject.**
tam-file is pure C17+libtam only; “recommended: use a Nerd
Font” (README) breaks the kernel-VT fallback. Icons must
degrade to text.  - **Kitty drag-and-drop in/out (Kitty 0.47+)
— reject for now.** tam-last/tam-pane graphics support decides
image/drag protocols first (PH04/PH06); do not hard-wire Kitty.  -
**TOML config/theme — reject.** tam-file uses INI via `tam_ini`
(`config.toml`/`theme.toml` here become `tam-file.ini`/`theme.ini`
shapes only).  - **Batteries-included breadth as a day-one goal —
reject.** Archive creation, bookmarks, duplicate finder and portal
all at once is why a 2026-03 project already claims 21+ releases;
tam-file earns features per PH phase.

## Where to look

- README:
<https://raw.githubusercontent.com/elio-fm/elio/main/README.md>
(Features, Preview Coverage, Optional Preview Tools, Shell Integration,
File Chooser, Configuration).  - `Cargo.toml` (main): edition,
rust-version, licence, dependency list (`crossterm`, `image`, `notify`,
`lofty`…).  - Docs: <https://elio-fm.github.io/docs/previews/>
, <https://elio-fm.github.io/docs/optional-tools/> ,
<https://elio-fm.github.io/docs/file-chooser/>

## Evidence

- **Grade: README-only** (plus Cargo.toml/API metadata). Inspected
2026-12-19: raw README (main), `Cargo.toml`, GitHub repo API for
licence/dates, releases API for `v1.16.0`. No source files read, nothing
run.  - **Gaps:** maintainer identity, preview implementation, portal
registration details, any size/perf numbers, test coverage. Feature
breadth for a 9-month-old project is unusually large — flag as
unverified breadth, possible AI-assisted development not disclosed
in README read.  - Size/perf claims: none quantified in sources read;
“snappy” is marketing, unbenchmarked.

# Ideas from superfile (spf)

## What it is

- **Maintainer:** `yorukot` (original author/maintainer;
LICENSE “Copyright (c) 2024 - Yorukot”); `lazysegtree` core
maintainer (README Thanks/Core maintainer). Full names not public
in sources checked.  - **Language:** Go (Bubble Tea TUI stack per
research; build requires Go per README).  - **Licence:** MIT.  -
**Status/version:** Active. Latest release `v1.6.1` (2026-11-20
per CSV; releases API confirms `v1.6.1` latest seen 2026-12-19).
- **Repo:** <https://github.com/yorukot/superfile> — site/docs
<https://superfile.dev/> - **Layout:** Modern multi-panel TUI: sidebar
(pinned folders/disks) + up to multiple independent file panels; footer
panels for preview/metadata/processes/clipboard (CSV/research). Binary
name `spf`.  - **Claimed size/perf:** No quantified size/startup
numbers in README read. Polish is the claim (“pretty modern”,
demo GIFs); any speed implication is project-reported, unbenchmarked.

## Ideas worth taking

- **Sidebar with pinned folders/disks — adopt as design (PH01/PH05).**
Same lesson as elio’s Places column: a persistent narrow first
column for pinned places and mounted disks suits Fred’s window sets
and a 24-row tiling manager. tam-file expresses it in the existing
Miller compositor, not as a superfile-style extra panel.  - **Footer
metadata/process/clipboard panels — consider (PH03/PH04).** Splitting
preview (right), metadata, running processes, and clipboard/yank
register into *switchable* footer/overlay views maps cleanly onto
tam-file’s task overlay (`w`) and preview pane. One visible panel
at a time beats four cramped ones at 24 rows.  - **cd-on-quit +
chooser-file — adopt (PH02/PH05).** `spf` ships cd-on-quit and a
chooser-file output. Same contracts tam-file plans: `--cwd-file` (PH02)
and `--chooser-file` (PH05, 0.5.2). Multiple independent implementations
agreeing on the contract strengthens it.  - **Fuzzy in-folder search +
zoxide jump — adopt (PH04).** Delegating find/jump to `fzf`/`zoxide`
with built-in fallbacks is already PH04 (0.4.2); superfile is further
evidence this is the expected baseline, not a stretch feature.
- **Themes/hotkeys/plugins as separate lists — consider as
checklist.** superfile.dev splits custom-theme, custom-hotkeys,
and plugin-list into distinct docs (README links). tam-file’s
`theme.ini`/`keymap.ini`/external-command seam should cover the same
three surfaces, in INI.

## Things to avoid

- **Go/Bubble Tea runtime, Nerd Font/image-preview weight — reject
as defaults.** Untested on old hardware per research; tam-file is pure
C17+libtam with text fallbacks. If a preview needs a font/protocol
tam-last lacks, it degrades — it does not darken the screen.  -
**Auto-update check on startup — reject.** README Notes: fetches
latest GitHub release ≤24h-gated and prompts. tam-file never phones
home; updates are Fred’s explicit stage moves (Test/Run/Release
words).  - **Vim hotkey config as a wink (“if you are vim/nvim user
please change…”) — reject as defaults.** One shared tam-idol
keymap; variations live in user `keymap.ini` (PH05).  - **TOML/JSON
config sprawl and plugin wiki ecosystem — reject.** INI only. Plugins,
if ever, are external scripts/commands (PH06), not a Go plugin ABI.
- **Multiple independent file panels by default — consider only.**
At 24 rows, panel proliferation starves the preview; tam-file’s
Miller ratios + tabs (PH05) are the deliberate answer.

## Where to look

- README:
<https://raw.githubusercontent.com/yorukot/superfile/main/README.md>
(Supported Systems, Tutorial/Plugins/Themes/Hotkeys
links, Notes on auto-update, Core maintainer).  -
Docs: <https://superfile.dev/getting-started/tutorial/>
, <https://superfile.dev/configure/custom-hotkeys/> ,
<https://superfile.dev/list/plugin-list/> (linked, not deep-read
this run).  - LICENSE (main): MIT, © 2024 Yorukot.

## Evidence

- **Grade: README-only** (plus releases API). Inspected 2026-12-19:
raw README (main), LICENSE, releases API (`v1.6.1`). No Go source read,
nothing run.  - **Gaps:** panel/preview/clipboard implementation,
plugin ABI, theme/hotkey schemas, image-preview protocol handling,
maintainer full names.  - Perf/size: no numbers in sources read;
“modern/pretty” positioning is unbenchmarked here.

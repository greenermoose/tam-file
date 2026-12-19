# Ideas from telescope-file-browser.nvim

## What it is

- **Maintainer / host:** The `nvim-telescope` organisation (no
  single principal developer verified in the README read this
  run); a Telescope.nvim extension inside Neovim. Requires
  Neovim ≥ 0.9, Telescope, and plenary; `fd` and `git` optional
  (fd for faster browsing and gitignore honouring, git for status
  display).
- **Language:** Lua.
- **Licence:** MIT per CSV row (README read this run; `LICENSE`
  not opened — verify before reuse).
- **Status:** Quiet but alive (CSV row: updated 2025-08-05 seen);
  README is thorough and current in form (full options dump,
  workflow, multi-selection and operations sections).
- **Repo / source:**
  <https://github.com/nvim-telescope/telescope-file-browser.nvim>
- **Integration model:** Fuzzy-finder-first browsing. One Telescope
  finder unifies the file browser and folder browser, toggled
  between modes (`browse_files` / `browse_folders` finder
  functions), with depth/auto-depth, hidden and gitignore options,
  symlink following off by default, grouped/collapsed dirs, and a
  prompt path. Operations (create, delete, rename, move) act on
  the multi-selection and are *synchronized* — with LSP
  integration on Neovim 0.10+ so open buffers follow renames.
  It can hijack netrw (`hijack_netrw`) to become the directory
  handler.

## Ideas worth taking

- **One prompt, two modes: files vs folders — adopt (PH02/PH04).**
  Unifying "pick a file" and "pick a folder" behind one toggle is
  exactly tam-file's chooser contract (PH05 `--chooser-file`):
  the same listing, harvested by extension/type mode or directory
  mode, one output path on acceptance. The toggle must be visible
  in the prompt/status (mode errors are the classic picker bug),
  and `TERM=linux` 24-row prompts stay one line.
- **Multi-selection as the operation operand — adopt (PH03).**
  Telescope's multi-select → operate is the picker form of
  Dired's marks. Tam-file PH03 adopts the same operand for every
  verb (copy, trash, rename-in-`$EDITOR`), with select-all/invert
  and mark-by-pattern (emacs-dired.md) as the selection builders.
- **Depth control for browsing — consider (PH04).** `depth` /
  `auto_depth` (how far the finder descends) maps to tam-file's
  search/snapshot depth when `fd` results are materialised: a
  stated, capped recursion with entry counts in the confirm
  screen (tam_fs_tree policy), not Telescope's silent streaming.
- **Synchronized operations — reject mechanism, keep contract —
  consider (PH06).** "Create/delete/rename/move stay in sync
  (with LSP)" inside Neovim means buffers follow the filesystem.
  Tam-file's only synchronisation duty is outward: exact
  `--cwd-file` / `--chooser-file` output and refresh-after-edit
  so the returned-to shell/editor sees truth (PH02/PH03/PH05).
  No LSP client in a C17 TUI.
- **Git-status display in the picker — consider (PH06).** Optional
  `git_status` decoration is the lightweight form already planned
  for PH06 (status glyphs, no porcelain). Display only; the
  rename/apply set never depends on git state.

## Things to avoid

- **Telescope/plenary stack — reject.** Tam-file is pure C17 +
  libtam; there is no fuzzy-finder framework to extend, and P04
  delegates raw searching to `fzf`/`fd`/`rg` via `tam_exec` with
  text fallbacks. Vendoring a finder engine inverts that.
- **Hijacking the host's directory handler by default — reject.**
  `hijack_netrw = true` makes the plugin the editor's explorer.
  Tam-file is invoked explicitly; shell/editor integration stays
  opt-in (`--cwd-file`, chooser mode) per PH02/PH05.
- **LSP-integrated rename as a requirement — reject.** As with
  mini.files/oil: no editor session exists to keep in sync.
  Attempting it would import protocol state into a file manager
  for zero PH02–PH06 payoff.
- **Option sprawl (60+ picker options) — reject as a model.**
  The README's defaults dump is honest documentation of a real
  cost: every option is a state combination to test on a VT.
  Tam-file keeps INI config small (P01) and defaults legible at
  24 rows; new options must earn PH05 scrutiny.

## Where to look (inspected)

- Repository README (raw, master branch): requirements (Neovim
  0.9+, optional fd/git), synchronized operations with LSP on
  0.10+, unified file/folder browser, full defaults (depth,
  hidden, respect_gitignore-via-fd, follow_symlinks=false,
  hijack_netrw opt-in, display_stat), table of contents pointing
  at workflow/multi-selection/operations sections.
  <https://github.com/nvim-telescope/telescope-file-browser.nvim>
- `doc/telescope-file-browser.txt` (`:h ...picker`) in the same
  repo before citing picker options in PH05 work.

## Evidence

- **README-only**, inspected 2026-12-19 via raw README; MIT from
  the CSV row, licence file not opened this run.
- Gaps: source not read; principal developer unverified; the
  synchronized/LSP mechanics and mode-toggle keys rest on README
  statements. Grades are at idea/contract level accordingly.
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; transferable items are the unified file/folder chooser
  toggle and multi-select operand (PH03/PH05), with search
  delegated to external tools (PH04).

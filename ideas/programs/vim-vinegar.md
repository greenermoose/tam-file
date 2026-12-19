# Ideas from vim-vinegar

## What it is

- **Maintainer / host:** Tim Pope; a small Vimscript plugin that
  enhances Vim's built-in netrw browser. Host editor: Vim/Neovim.
- **Language:** Vimscript (tiny; essentially mappings plus netrw
  option settings).
- **Licence:** Vim License (same terms as Vim itself) — README
  states it verbatim.
- **Status:** Stable/minimal, effectively finished (1.0-era, 2018
  per CSV row); fetched README 2026-12-19 matches that posture —
  short, complete, no roadmap.
- **Repo / source:** <https://github.com/tpope/vim-vinegar>
- **Integration model:** Anti-project-drawer. Press `-` in any
  buffer to hop up to that file's directory listing with the
  cursor *seeked to the file you came from*; repeat `-` to climb.
  The netrw banner is stripped to a bare file list, the odd
  C-biased default sort is replaced with a sensible `'suffixes'`
  ordering, `wildignore` patterns hide files, `gh` toggles dotfile
  hiding, `.` pre-populates the `:` command line with the entry's
  path, `y.` yanks the absolute path, `~` goes home, and
  Ctrl-^ returns to the previous buffer. The file manager is
  *transient full-window state you enter and exit in place*, not
  a persistent sidebar.

## Ideas worth taking

- **Transient, full-window browsing — adopt (PH02, posture).** The
  single best lesson in this category for tam-file: do not imitate
  a project drawer. Tam-file is already a full-screen TUI; the
  vinegar corollary is about modal honesty — browsing occupies
  the whole screen, entering/leaving is instant and reversible,
  and returning lands you where you were. Keep `--cwd-file`
  exit discipline (PH02) in this spirit.
- **Seek-to-origin on the way up — adopt (PH02).** Pressing `-`
  (tam-file: parent navigation, already in P02) should land the
  cursor on the entry you just came from, every time, including
  after refresh. Vinegar proves this one detail changes how a
  browser *feels* more than any feature list. Test it: climb
  five levels, land correctly at each.
- **Bare listing, banner off — adopt (PH01/PH02).** "Nothing but a
  list of files" at 24 rows is correct economics: chrome is paid
  for in entries. Tam-file's three-pane layout already spends
  rows on a status line; keep headers to one line and make extra
  detail (permissions, sizes) opt-in columns, PH04-style, never
  a multi-line banner.
- **Suffix-aware ordering over default sort — consider (PH02).**
  Vinegar replaces netrw's C-biased order with `'suffixes'`
  (uninteresting files last). Tam-file's PH02 sorting (natural,
  size, mtime, extension, dirs-first) should likewise let
  per-folder sort/filter persistence include a "deprioritised
  suffixes" notion rather than trusting one global order.
- **`.`: hand the path to the next command — adopt (PH02/PH04).**
  Pre-populating a command line (or yanking the absolute path,
  `y.`) is the editor-plugin form of tam-file's chooser contract:
  `--chooser-file` output and copy-path must be exact, scriptable,
  and quiet. Path-as-data, ready for the shell, is the transfer.
- **Respect the user's ignore list — adopt (PH02).** Hiding by
  `wildignore` (and toggling with `gh`) maps to tam-file reading
  per-folder filter/ignore settings and honouring a global ignore
  list, with dotfiles a single toggle — never a hidden global
  state. `.gitignore` awareness (see neo-tree, micro) is the
  modern form; keep it an explicit, visible filter.

## Things to avoid

- **Building on netrw options/mappings — reject.** Vinegar's whole
  surface is netrw configuration. Tam-file has no host editor and
  no netrw; only the behaviours above transfer.
- **Vim modal key meanings as defaults — reject.** `-`, `.`, `gh`,
  `y.` are Vim idioms. Tam-file follows the shared `tam-idol`
  keymap; adopt the *behaviours* under tam-file bindings, with
  `which-key` hints (PH05) doing the teaching.
- **Persistent-drawer envy — reject.** Vinegar exists to argue
  against project drawers. Tam-file must not grow a mini sidebar
  mode as a hedge; full-screen transient browsing is the design.

## Where to look (inspected)

- Repository README (raw, master branch, `README.markdown`): the
  `-`/seek behaviour, banner stripping, sort and hiding rules,
  `.` / `y.` / `~` / Ctrl-^ mappings, licence statement.
  <https://github.com/tpope/vim-vinegar>
- The plugin file itself (`plugin/vinegar.vim`) is tiny; read it
  before citing any mapping detail beyond the README.

## Evidence

- **README-only** (README is effectively the whole specification
  for a plugin this small), inspected 2026-12-19 via raw README.
- Gaps: plugin source not opened this run; 1.0/2018 dating is from
  the CSV row. No grade above depends on uninspected internals.
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; adopted ideas are navigation posture (seek-to-origin,
  bare listing, transience) and path hand-off contracts.

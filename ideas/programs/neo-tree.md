# Ideas from neo-tree.nvim

## What it is

- **Maintainer / host:** `nvim-neo-tree` organisation (no single
  principal developer named in the README read this run); Neovim
  plugin, Neovim 0.8+. Depends on `nui.nvim` (UI) and `plenary.nvim`
  (backend utilities) — a three-plugin stack minimum.
- **Language:** Lua.
- **Licence:** MIT.
- **Status:** Active; the README leads with a no-knowing-breaking-
  changes policy and a 3.0 changelog, so the project is maintained
  and compatibility-conscious.
- **Repo / source:** <https://github.com/nvim-neo-tree/neo-tree.nvim>
- **Integration model:** One tree UI fed by interchangeable
  *sources* — filesystem, buffers, git status, document symbols —
  rendered in whichever placement suits the moment: sidebar,
  floating window, or netrw-style current window, all at once if
  wanted. Auto-refresh via libuv watcher; follows the current
  file; never lets other buffers steal its window; per-tab trees
  are independent. Git status source can stage/unstage/commit
  from inside the tree.

## Ideas worth taking

- **One tree model, many sources — consider (PH06).** Filesystem,
  changed-files, and (later) mount views as interchangeable
  listings over one navigation/selection core is the right
  abstraction for tam-file's PH06 (`tam-clif` handoffs, git/mount
  views) — provided each source is a filtered listing of real
  paths, not a new pane type. Keeps the 24-row VT UI to one
  mental model.
- **Git status as an operable directory — consider (PH06, 0.6.1).**
  A listing of changed files that supports the same marks and
  open verbs as a directory (without staging/commit porcelain in
  the tree) fits tam-file's planned lightweight git view and
  Fred's dev workflow. Read-mostly: open, copy path, compare —
  not a git client.
- **Follow-current-file — consider (PH02).** "Reveal the file I am
  editing in the listing" maps to tam-file's chooser/open flows:
  when invoked on a path (or returning to a directory after an
  edit), land the cursor on that entry. Cheap, and PH02's
  `--cwd-file` already needs the same path plumbing.
- **Auto-refresh on external change — adopt (PH03).** Neo-tree's
  watcher-backed refresh (no manual reload key) is the expected
  behaviour; tam-file should watch the listed directory
  (inotify via libtam) and refresh incrementally while preserving
  cursor and marks, so files created by `$EDITOR` bulk rename or
  shell commands appear without a restart.
- **No breaking changes as policy — consider (policy).** The
  README's explicit compatibility promise is a good model for
  tam-file's config/keymap files: additive changes, documented
  deprecations (PH05 keymap loading), never silent breakage.

## Things to avoid

- **The nui/plenary dependency stack — reject.** Tam-file is pure
  C17 + libtam, statically linked, zero external libraries beyond
  POSIX libc (P01/P02 decision). A Lua UI toolkit plus an async
  utility library is the opposite architecture.
- **Sidebar-always-present posture — reject.** Neo-tree's home is a
  persistent sidebar window. Tam-file is a full-screen TUI entered
  and exited in place (the vim-vinegar lesson); it must not spend
  a permanent column on a 24-row VT is wrong in the other
  direction — full-screen is correct for a stand-alone manager,
  but no neo-tree window etiquette ("won't let buffers take over
  its window") transfers.
- **Git porcelain inside the tree (stage/commit) — reject.** Writing
  git state from a file manager multiplies failure modes and
  contradicts PH06's "lightweight built-in git status view; no
  VFS abstraction". Status display and path hand-off only.
- **Multi-source everything up front — reject (timing).** Buffers
  and symbols sources are editor concepts. Tam-file earns sources
  one at a time (filesystem PH02, search results PH04, git-files
  PH06-exit), each as a real-path listing.

## Where to look (inspected)

- Repository README (raw, main branch): breaking-change policy,
  UX list (no window takeover, auto-refresh, follow-current-file,
  global/universal clipboard sync, per-tab independence,
  working `respect_gitignore`), install and `nui.nvim` /
  `plenary.nvim` dependency statements.
  <https://github.com/nvim-neo-tree/neo-tree.nvim>
- Wiki changelog (3.0) in the same project before citing any
  versioned behaviour.

## Evidence

- **README-only**, inspected 2026-12-19 via raw README; MIT per
  repo/CSV row.
- Gaps: Lua source not read; principal maintainer unverified
  (README does not name one); source-abstraction details beyond
  the README's feature list are CSV-row level. Grades above are
  set accordingly (mostly *consider*, PH06-bound).
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; only the source-listing idea and follow/refresh
  behaviours transfer, and only in PH04/PH06 timeframes.

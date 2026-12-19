# Ideas from the micro filemanager plugin

## What it is

- **Maintainer / host:** NicolaiSoeborg (maintaining a fork; the
  original plugin author is not verified in the README read this
  run). Host editor: micro (a nano-like terminal editor);
  installed with micro's `plugin install filemanager`.
- **Language:** Lua (micro plugin API; one main file plus options).
- **Licence:** MIT per the CSV row (repo README read this run;
  `LICENSE` not opened — verify before reuse).
- **Status:** Maintained fork; a plugin-channel staple for micro.
  No release cadence claimed in the README.
- **Repo / source:** <https://github.com/NicolaiSoeborg/filemanager-plugin>
- **Integration model:** A real sidebar tree inside micro: current
  path on the top line, `..` entry to go up, `+`/`-` expansion
  glyphs, directories suffixed `/` and highlighted. Commands
  `rm`, `rename`, `touch`, `mkdir` act at the cursor using micro's
  prompt plumbing; keys reuse micro's own bindings by default.
  Options: show dotfiles, show gitignored files, compress-parent
  on Left, folders-first sorting, open-on-start — all true/false
  with sensible defaults. The README is candid about its limit:
  external changes are invisible until the tree is reopened.

## Ideas worth taking

- **Minimal viable tree in one small program — adopt (evidence,
  PH02).** A complete-enough tree (expand, open, up, rename,
  touch, mkdir, rm) fitting in a single Lua plugin file is strong
  evidence that tam-file's PH02 MVP scope is rightly small:
  browse, sort/filter, navigate, open. If a sidebar plugin inside
  a nano-like editor can be useful at this size, a dedicated C17
  TUI needs no apology for deferring search/previews to PH04.
- **Gitignore-aware hiding, default-on but switchable — adopt
  (PH02).** `filemanager-showignored` (default true = show) with
  dotfiles shown by default too is the right polarity discussion:
  tam-file should *support* `.gitignore`-style filtering per
  folder (PH02 filter persistence) with the filter state visible
  in the status line and one toggle away — never silent hiding
  of files the user then cannot find. See vim-vinegar.md.
- **Compress-parent on Left — consider (PH02).** Collapsing the
  parent when moving left out of a child keeps the tree pitched
  at the working level; tam-file's Miller equivalent is parent
  pane discipline plus seek-to-origin when climbing (adopted in
  vim-vinegar.md). Cheap to honour in navigation tests.
- **Prompt-based rename/touch/mkdir at cursor — consider (PH03).**
  Single-entry create/rename prompts are the PH03 `tam_fs_tree`
  operations' natural UI; the plugin's shape (act on the entry
  under cursor, name asked inline, no mode switch) matches
  tam-file's planned single-file verbs, with bulk rename reserved
  for the `$EDITOR` flow (PH04).
- **Honest limitation note — adopt (docs posture).** "If you change
  files without using the plugin, it can't know" is the kind of
  sentence tam-file's README/docs should imitate for its own
  limits (e.g. preview staleness, external-change refresh timing
  in PH03). Plain limits beat surprises.

## Things to avoid

- **Sidebar tree as the product — reject.** Micro needs a sidebar
  because the editor owns the screen. Tam-file *is* the screen;
  a permanent narrow tree at 24 rows wastes the VT. Miller
  columns (PH01) already give context without a drawer.
- **Reuse-it-as-is Lua — reject.** One Lua file for micro's API
  does not transfer to a pure C17 + libtam binary (and Tamlinux
  script policy is Lua 5.5 for its own tools, not embedded
  runtimes in C programs; see yazi.md). Ideas and defaults only.
- **Staleness as accepted behaviour — reject.** Reopen-to-refresh
  is a plugin limitation, not a design. PH03 auto-refresh on
  external change (adopted from neo-tree.md) is the tam-file
  contract; the micro note is useful only as a cautionary tale.
- **Fork-provenance murk — reject (process).** Maintainer is a
  fork with the original author unverified; fine for ideas,
  unusable as a code source without licence/provenance work.
  Nothing is taken.

## Where to look (inspected)

- Repository README (raw, master branch): tree basics (`..`,
  `+`/`-`, `/` suffixes), the honest staleness note, the five
  options table (dotfiles, ignored, compress-parent,
  folders-first, open-on-start), commands and micro keybindings
  (`tree`, open, expand/collapse, parent/dir jumps, `rm`,
  `rename`, `touch`, `mkdir`).
  <https://github.com/NicolaiSoeborg/filemanager-plugin>
- `filemanager.lua` in the same repo before citing any mechanic
  beyond the README (e.g. how gitignore matching is done).

## Evidence

- **README-only**, inspected 2026-12-19 via raw README; MIT from
  the CSV row, `LICENSE` file not opened this run.
- Gaps: source not read; original author unverified (README does
  not name them); gitignore mechanism undescribed at README level.
  Grades are set at idea/default level accordingly.
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; transferable items are scope evidence, filter defaults,
  and cursor-verb shape for PH02/PH03.

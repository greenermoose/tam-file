# Ideas from mini.files

## What it is

- **Maintainer / host:** Evgeni Chasnovski's mini.nvim project
  (`nvim-mini/mini.files`, now split out from `mini.nvim`); driven
  entirely from the mini.nvim repository. Host editor: Neovim.
- **Language:** Lua.
- **Licence:** MIT.
- **Status:** Active module of mini.nvim; README says written and
  thoroughly tested on Linux, other platforms a goal without
  guarantee.
- **Repo / source:** <https://github.com/nvim-mini/mini.files>
- **Integration model:** Miller columns inside Neovim. Browsing is
  column navigation (`j`/`k`, `l` expand/open, `h` parent); file
  operations are text edits to the column buffers — a new line
  creates, editing a name renames, deleting a line deletes, and a
  path like `dir/file` or `dir/nested/` creates descendants. The
  README stresses scope discipline: quick edits near coding work,
  explicitly not a general system-explorer replacement. Preview
  of the entry under cursor is opt-in; bookmarks (`m<char>`,
  `'<char>`, `''` back) are built in.

## Ideas worth taking

- **Miller columns + edit buffers to manipulate — adopt (PH01/PH04).**
  Mini.files is the closest living proof that tam-file's chosen
  layout (parent / current / preview, PH01 done) and PH04's
  edit-as-text rename belong together: columns for orientation,
  text for bulk change. Tam-file keeps the columns natively and
  realises the editing half through `$EDITOR` (`tam-edit`) rather
  than an editable in-TUI buffer.
- **Create-by-new-line syntax — consider (PH04).** Writing
  `newfile` or `dir/subdir/` as a new line to create it is a
  superbly learnable convention. In tam-file's `$EDITOR` rename
  listing, new lines (relative paths) can mean "create", with the
  diff-confirm screen showing them as creations, never silent
  renames. Needs the Wdired safeguards: reject `..` escapes and
  absolute paths outside the listed root.
- **LSP-aware rename — reject the mechanism, keep the lesson —
  consider (PH06).** Mini.files notifies language servers so open
  buffers follow renames. Tam-file has no editor session to notify;
  the transferable lesson is only "a rename set is a transaction
  other tools may care about" — satisfied by `--cwd-file` /
  chooser-file contracts (PH02/PH05), not an LSP client.
- **Opt-in preview under cursor — adopt (PH04, 0.4.0).** Preview is
  off until asked for, then cancellable and cached. That matches
  P04 exactly and matters on a 24-row `TERM=linux` screen: the
  preview pane must earn its rows. Default narrow/off where the
  terminal is small; text preview always available.
- **Bookmarks with a back-jump (`m<char>`, `'`, `''`) — consider
  (PH02/PH05).** Single-letter directory bookmarks plus an
  explicit "back to where I jumped from" is cheap and VT-friendly.
  Tam-file already plans capped history (PH02); named bookmarks
  fit PH05 customisation without new machinery.
- **Scope discipline: quick edits, not everything — adopt (policy).**
  "Explicitly not a system explorer replacement" is the right
  posture for tam-file too: browsing, selecting, safe operations,
  previews, and hand-off to `$EDITOR`/openers — not archives,
  mounts, git porcelain, or remote protocols (PH06 keeps git/mount
  views deliberately lightweight).

## Things to avoid

- **Neovim buffer editing as the manipulation surface — reject.**
  Editing a live column buffer works because Neovim owns buffers,
  undo, and windows. Tam-file is a stand-alone C17 TUI; an
  editable-buffer clone inside it would duplicate `tam-edit`
  badly. `$EDITOR` hand-off (PH04) is the boundary.
- **Icon dependency for legibility — reject.** Mini.files leans on
  `mini.icons` / devicons for its look. On `TERM=linux`, wide
  glyphs and per-file icon fonts are a liability; names and
  suffixes carry the information.
- **Silent permission swallowing — reject.** The README notes the
  module "silently reacts to not enough permissions". Tam-file
  must do the opposite: every failed operation surfaces in the
  task overlay with the entry and reason (PH03), especially inside
  a rename set where one silent miss corrupts the user's mental
  diff.
- **Editor-window management (focus, most-recent-window rules) —
  reject.** Entirely host-editor concerns with no stand-alone
  analogue.

## Where to look (inspected)

- Repository README (raw): features (Miller columns, opt-in
  preview, edit-to-manipulate, LSP-aware create/delete/rename,
  bookmarks), navigation and manipulation walkthroughs, platform
  note (Linux-tested), permission note.
  <https://github.com/nvim-mini/mini.files>
- `doc/mini-files.txt` (`:h MiniFiles-navigation`,
  `:h MiniFiles-manipulation`) in the same repo before acting on
  manipulation syntax.

## Evidence

- **README-only**, inspected 2026-12-19 via
  raw.githubusercontent.com README; licence MIT per repo/CSV row.
- Gaps: Lua source and vimdoc not read this run; LSP-aware
  behaviour is README-claimed. No claim here depends on source
  details beyond the README's stated model.
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; Miller layout adopted (PH01), edit-as-text via `$EDITOR`
  (PH04), preview opt-in and cancellable (PH04).

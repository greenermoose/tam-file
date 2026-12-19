# Ideas from Vim netrw

## What it is

- **Maintainer / host:** Charles E. Campbell (original author;
  copyright 2017 in the manual header); bundled with Vim (and
  Neovim). Host editor: Vim/Neovim — netrw is a Vimscript runtime
  plugin, not a stand-alone program, and has no public repository
  of its own (it lives in the Vim runtime).
- **Language:** Vimscript (a large single-purpose codebase:
  `netrw.vim` plus syntax and settings files).
- **Licence:** The Vim License (manual: netrw.vim, netrw.txt and
  syntax/netrw.vim are distributed under it, "as is", no warranty).
- **Status:** Bundled and maintained with Vim (CSV row notes Vim
  project maintenance to v9.1-era); the original-maintainer era
  has ended. Effectively the default directory browser millions
  of Vim users configure around.
- **Repo / source:** Vim runtime `runtime/doc/pi_netrw.txt` and
  `runtime/plugin/netrwPlugin.vim` in
  <https://github.com/vim/vim> (no standalone repo verified).
- **Integration model:** Typing `:e <directory>` (or `vim .`) opens
  netrw instead of a file: thin / wide / long / tree listing
  styles switchable by key (`i` cycles), banner toggle (`I`),
  marked-file operations (copy/move/delete via a mark register),
  bookmarks, hide/unhide dotfiles, sort-sequence editing, and
  *URL-addressed remote browsing* — `scp://`, `sftp://`, `ftp://`,
  `http://`, `dav://`, `rsync://` paths open remote directories
  and files as if local, with `.netrc`, user/password handling,
  and external upload/download commands. Exploring by pattern
  (`:Explore */*.txt`) is built in.

## Ideas worth taking

- **URL-addressed paths as a notation — consider (PH06, notation
  only).** `scp://host/path/` is a genuinely good *spelling* for
  "this listing is not local". Tam-file must not implement remote
  transfer (see Things to avoid), but if PH06 ever displays a
  mounted/remote root, borrowing the URL spelling for display and
  for `--chooser-file` output disambiguation costs nothing and
  reads instantly. Notation only, no protocol.
- **Listing styles thin/wide/long/tree — consider (PH02).**
  Netrw's style cycling validates tam-file keeping detail
  columns (name only → +size/date → +mode) as a *view* toggle over
  one entry model, defaulting to the plainest form that fits 24
  rows. Tree style specifically warns what it costs: indentation
  depth eats VT width fast — Miller columns already spend that
  budget better (PH01).
- **Marked-file register across directories — adopt (PH03).**
  Netrw's mark-and-carry (mark in one directory, operate in
  another) is the same operand as Dired marks / Telescope
  multi-select. PH03's cross-directory yank/cut registers should
  keep marks valid across navigation, with stale marks resolved
  at apply time and reported, never silently dropped.
- **Explore by pattern — adopt (PH04).** `:Explore */*.txt` is
  find-by-glob landing *as a listing*. That is PH04's snapshot
  model (dired-plus.md, sunrise-commander.md) in its simplest
  form: pattern → operable listing, marks and verbs intact.
- **Cautionary scale lesson — adopt (policy).** Netrw is the
  category's warning: a bundled browser that grew transfer
  protocols, password handling, bookmarks, sort editors, and
  style engines into one Vimscript monolith that users routinely
  replace (vinegar, oil, neo-tree all exist partly because of
  it). Tam-file's counter-policy: PH02–PH06 scope caps, external
  tools via `tam_exec`, no protocols, no credentials, ever.

## Things to avoid

- **Network file transfer in the browser — reject.** scp/sftp/ftp/
  http/dav/rsync editing, `.netrc` handling, and password prompts
  inside a file manager multiply failure and credential risk and
  break `tam_fs_tree` safety (partial failure mid-set, symlink
  policy over unreadable remotes). Remotes belong to sshfs/FUSE
  at the OS layer; tam-file then sees ordinary local paths.
- **The Vimscript monolith as an implementation model — reject.**
  Thousands of lines of host-editor script, global options, and
  autocmd patching is precisely what a pure C17 + libtam binary
  exists to avoid. Nothing is taken; netrw links would also need
  licence care (Vim License) for any code reuse.
- **Banner-and-chrome listings — reject.** Netrw's default header
  block is the anti-pattern vinegar strips. One-line status,
  bare entries (vim-vinegar.md), detail on demand.
- **Sort-by-keypress-configuration surfaces — reject.** Editing
  the sort sequence from inside the listing (`netrw`'s sort
  editor) is power bought with mode complexity. PH02 sort modes
  are a fixed, documented set with per-folder persistence (P02);
  custom sequences belong in `tam-file.ini` if anywhere (PH05).

## Where to look (inspected)

- Netrw reference manual from the Vim repo (raw
  `runtime/doc/pi_netrw.txt`): copyright/licence block (Campbell,
  Vim License), contents (browsing styles, bookmarks, hide,
  sort editing, marks), external applications and protocols,
  network-oriented transfer chapter, transparent remote editing.
  <https://github.com/vim/vim>
- `runtime/autoload/netrw.vim` in the same repo only to confirm
  scale before citing the monolith claim in a design dispute.

## Evidence

- **docs-read** (primary: the bundled manual in vim.git),
  inspected 2026-12-19 via raw file. Licence and authorship from
  the manual's own copyright block.
- Gaps: `netrw.vim` source not read this run; current-Vim-version
  maintenance claim is CSV-row level. No grade depends on source
  internals — the transferable items are notation, listing styles,
  marks, pattern-explore, and the scale warning.
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; remote transfer is rejected outright, remotes stay at
  the OS layer, and PH04 snapshots cover pattern-explore.

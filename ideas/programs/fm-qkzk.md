# Ideas from fm (qkzk)

## What it is

- **Maintainer:** Quentin Konieczko (`qkzk`). **Language:** Rust.
  **Licence:** custom licence file; GitHub API reports
  `NOASSERTION`, exact terms not read this run. **Status:** active
  in repo terms — pushed 2026-12-16 (GitHub API); crate is
  `fm-tui`, early 0.x (“still in early stages” per README).
- **Repo:** <https://github.com/qkzk/fm>
- **Layout:** dired/ranger-inspired; README help shows display
  settings with two panes / second pane as preview, saved and
  restored across restarts. Vim keys by default.
- **Size:** no size/memory claim found in the README read.
- **Grade for tam-file: D — reject as a model; two small ideas
  (socket picker, saved view state) noted and mostly already
  planned.** Rust `.so` plugins and a custom licence close the
  door for Tamlinux.

## Ideas worth taking

- **Input/output socket picker seam — consider, differently
  (PH05).** fm accepts `--input-socket`/`--output-socket` and a
  Neovim server argument, so an editor already running can drive
  it as a picker. Tam-file should *not* adopt a socket protocol;
  the transferable point is that the chooser contract must be
  usable by a program that is already open (`tam-edit`, editors),
  which PH05's `--chooser-file` plus a documented CLI contract
  covers without a daemon or IPC surface.
- **Persisted display settings — consider (PH02).** fm saves pane
  mode, metadata display and preview use across restarts. Tam-file
  already plans per-folder view/sort persistence (PH02, 0.2.1);
  fm adds *global display* persistence (list vs preview) as a
  separate, small INI choice. Cheap, but only in INI, not in a
  Rust config toolbox.
- **Predefined-root shortcut (Ctrl+g: roots, home, mounts, git
  root, config dir) — consider (PH02).** A single "places" action
  listing fixed roots is a tam-idol-style binding away and helps
  at 24 rows where deep path typing is painful. Git-root entry
  only earns its place in PH06's git view, not PH02.

## Things to avoid

- **Compiled Rust plugin `.so` loading — reject.** `fmconfig
  plugin add <plugin.so>` loads native code from GitHub repos.
  Tam-file has no plugin runtime: pure C17 + libtam, INI config,
  external commands via `tam_exec`. A `.so` plugin ABI is also a
  security and maintenance surface Tamlinux explicitly avoids.
- **Separate `fmconfig` configuration application — reject.**
  Configuring a file manager through another TUI binary violates
  the plain-INI rule (PH01: `tam_ini` files Fred can edit in
  `tam-edit`); the Google Drive cloud config it offers is further
  out of scope (no VFS/cloud backends, PH06 decision).
- **Rust, custom/unverified licence, vim-key defaults — reject**
  for the standing reasons: C17+libtam only, shared `tam-idol`
  keymap with vim chords only as user `keymap.ini` (PH05), and no
  code borrowing until the licence is read and permissive.
- **Neovim-terminal embedding as a requirement — reject.** fm
  expects to run over X11-era assumptions in survey notes; tam-file
  must run on `TERM=linux` VT and in tam-pane alike, with no
  editor attached.

## Where to look

- README (`fm --help`, `fmconfig plugin`, display settings):
  `raw.githubusercontent.com/qkzk/fm/master/readme.md`
- <https://github.com/qkzk/fm>; crate `fm-tui` on crates.io/docs.rs

## Evidence

- **README-only**, 2026-12-19: repo README read (22,797 bytes,
  includes embedded `--help` output); status/licence-class via
  GitHub API (`pushed_at` 2026-12-16, licence `NOASSERTION`).
- Gaps: licence file itself not read, no source read, no build or
  run. Plugin and cloud features are README claims; platform
  support beyond Linux is unverified.

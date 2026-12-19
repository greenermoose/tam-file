# Ideas from Yazi

## What it is

- **Maintainer:** `sxyazi` (handle only in primary README; contributors via GitHub).
- **Language:** Rust (workspace edition 2024, version `26.9.1` in `Cargo.toml`); Lua plugins via `mlua 0.12.2` with **`lua55`** feature (`Cargo.toml` line 65) — source-verified this run, resolving the CSV’s “Lua version not verified”.
- **Licence:** MIT.
- **Status/version:** Active, public beta in heavy development, breaking changes expected (README Project status). Latest release `v26.9.1` (2026-09-01 per CSV); local clone `~/Code/yazi` at `6882e1ac feat: compress files (#4477)`.
- **Repo:** <https://github.com/sxyazi/yazi> — docs <https://yazi-rs.github.io/docs/installation>; local clone in `sources`.
- **Layout:** Three-pane Miller columns (parent/current/preview), multi-tab, cross-directory selection, scrollable preview, task manager (`yazi-fm/src/tasks/`).
- **Claimed size/perf:** “Blazing fast”, “full asynchronous support” (README). **Project-reported, unbenchmarked**; structures below are source-read, speed is not measured.

## Ideas worth taking

- **Three-pane Miller columns** (parent, current, preview) — adopt
  (P01, 0.1.0). The layout works on a 24-row Linux console as well as a
  large graphical terminal; ratio limits are checked in tests.
  Source-read confirmation: `yazi-core/src/tab/tab.rs` holds
  `current` + `parent: Option<Folder>` alongside preview state; the
  compositor ratios are the PH01 lesson, not Rust code to copy.
- **Non-blocking file operations** — adopt (P03, 0.3.0). Directory reads,
  copies and deletes move off the `tam_tty` loop to workers; progress
  stays in a task overlay. `tam_fs_tree` supplies the safe primitives.
  Source-read: `yazi-scheduler/src/scheduler.rs` `Scheduler::serve()`
  wraps `Worker` (`worker.rs`) with per-domain priority queues
  (`LOW`/`NORMAL`/`HIGH` for file/plugin/fetch/preload/size/process/hook),
  `Ongoing` (`ongoing.rs`) indexes jobs by monotonic `Id`, `Task`
  (`task.rs`) carries a hierarchical cancellation `Scope`. tam-file
  adapts this to `poll()` + worker threads/pipes (PH03, 0.3.1) — the
  *shape* (priority domains, id-keyed ongoing map, scoped cancel) is
  the harvest, not Tokio.
- **Cancellable, cached previews** — adopt (P04, 0.4.0). A stale preview
  job is dropped when the cursor moves; text and directories render
  natively, and optional external renderers run through `tam_exec`.
  Source-read: `yazi-core/src/tab/preview.rs` `Preview { lock, skip,
  folder_lock, scope: parent.child() }` — moving the cursor cancels the
  child scope; `preview_lock.rs` caches rendered `data` keyed by a
  signature in `preview_sig.rs` hashing `(file, mime, area)`. tam-file
  PH04 copies exactly this: sig-keyed cache + cancel-on-move + stale
  discard.
- **Bulk rename and shell integration** — adopt (P04-P05, 0.4.0-0.5.0).
  Validate the whole rename set before applying it; `--cwd-file` and
  `--chooser-file` keep the shell and picker workflows simple.
- **Delegation to focused tools** — adopt (P04, 0.4.0). `fd`, `rg`,
  `fzf` and `zoxide` do their own jobs well; tam-file calls them rather
  than rebuilding them, with text fallbacks when they are absent.
- **Plain INI configuration** — adopt (P01, 0.1.0). `tam-file.ini`,
  `keymap.ini` and `theme.ini` via `tam_ini` replace Yazi's TOML files
  and keep one configuration style across Tamlinux.
- **Per-layer keymap sections + which overlay — adopt pattern (PH05).**
  Source-read: `yazi-config/src/keymap/` (chord/chords/section/keymap)
  defines sections (`mgr`, `tasks`, `spot`, `pick`, `input`, `confirm`,
  `help`, `cmp`); `yazi-fm/src/router.rs` `Router::route()` intercepts
  modal layers first, then scans chords — single-key fires now,
  multi-key opens the `which` hint. tam-file PH05 (0.5.3) mirrors this
  as INI sections + `which-key` prefixes (`g`, `c`, `d`, `z`) under the
  shared tam-idol map.
- **Cross-directory selection with parent/child guard — adopt (PH03).**
  Source-read: `yazi-core/src/tab/selected.rs` `Selected` indexes
  selections and *prevents selecting both a parent and its child*
  (`parents` map). tam-file’s selection model (PH03, 0.3.0) needs the
  same invariant or paste/delete will double-act.
- **Incremental entries with ticket/revision — adopt (PH02).**
  Source-read: `yazi-fs/src/entries.rs` `Entries` partitions
  hidden/items, streams updates (`update_full/part/size/rank/fail`)
  under a `ticket: Id` + `revision: u64`, caches sizes/ranks. This is
  the reference shape for tam-file’s incremental scanner (PH02) and
  100k-entry hardening (PH06).

## Things to avoid

- **Embedded Lua plugins and a package manager (`ya`)** — reject. A
  scripting runtime and FFI surface conflict with a small C17 binary;
  Tamlinux integrations get explicit C code or external commands.
  Source-read nuance: yazi now uses `mlua` **`lua55`** (5.5), so the
  Lua *version* matches Fred’s rule — the objection is embedding a
  concurrent UI/functional/previewer plugin runtime (`yazi-plugin/
  src/{ui,pubsub,runtime,tasks,fs}`) and `ya` package manager in a pure
  C17+libtam binary, not the version. tam-file’s Lua, if any, is an
  external 5.5-written-5.4-compatible seam, not an embedded runtime.
- **DDS pub-sub syncing between instances** — reject. A single-instance
  local file manager has no use for it. (`yazi-dds/` is the client-server
  pub-sub layer; Lua pub-sub in `yazi-plugin/src/pubsub/` likewise.)
- **Built-in SFTP and pluggable VFS** — reject. Remote filesystems
  belong at the OS layer (FUSE, sshfs) or in external tools.
  Source-read: `yazi-vfs/src/engine/engines.rs` dispatches
  `Engines::{Local, Lua, Sftp}` — exactly the abstraction tam-file
  refuses; local POSIX + `tam_fs_tree` only.
- **Windows and cross-platform support** — reject. tam-file targets
  Linux and POSIX, including the bare virtual console.
- **Vim chords as the built-in default map** — reject as a built-in mode.
  tam-idol owns one standard key map; user-supplied keymap.ini may add
  Vim chords later (P05), but no default mode switches between maps.
  (README: “Vim-like input/pick/confirm/which/notify component”.)

## Where to look

- `arch/yazi-evaluation.md` records observed structures/algorithms:
  scheduler, entries/folders, preview locks, key routing. `tools/pull-references` updates the clone.
- Local clone `~/Code/yazi`: `yazi-scheduler/src/{scheduler,worker,
  ongoing,task}.rs`, `yazi-core/src/tab/{tab,folder,preview,
  preview_lock,preview_sig,selected,backstack,history}.rs`,
  `yazi-fs/src/{entries,sorter}.rs` + `file/`, `yazi-config/src/keymap/`,
  `yazi-fm/src/router.rs`, `yazi-vfs/src/engine/engines.rs`,
  `yazi-plugin/src/{ui,pubsub,runtime}/`, root `Cargo.toml` (`mlua lua55`).
- README: <https://raw.githubusercontent.com/sxyazi/yazi/main/README.md>

## Evidence

- **Grade: source-read.** Inspected 2026-12-19: local clone `~/Code/yazi`
  (directory listings + `scheduler.rs`/`preview.rs` heads, `Cargo.toml`
  mlua/lua55 + version/licence, `git log` head `6882e1ac`), raw upstream
  README (main), `arch/yazi-evaluation.md` (pre-existing source notes,
  cross-checked against the clone this run). Nothing run/benchmarked.
- **Gaps:** DDS/plugin runtime internals beyond directory shape, image
  protocol negotiation (`yazi-adapter/`), exact release date (secondary),
  maintainer full name (not public in README).
- Perf claims (“blazing fast”, async-everything) are project-reported;
  the *structures* are verified, the *speed* is not.

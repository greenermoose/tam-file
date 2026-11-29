# Ideas from Yazi

## What it is

A terminal file manager built in Rust with an embedded Lua runtime. It is
MIT licensed, maintained by `sxyazi` and contributors, and known for a
non-blocking three-pane Miller-column layout, a task scheduler,
cancellable previews, tabs, and external tool integration. Source:
<https://github.com/sxyazi/yazi>. A local clone is listed in `sources`.

## Ideas worth taking

- **Three-pane Miller columns** (parent, current, preview) — adopt
  (P01, 0.1.0). The layout works on a 24-row Linux console as well as a
  large graphical terminal; ratio limits are checked in tests.
- **Non-blocking file operations** — adopt (P03, 0.3.0). Directory reads,
  copies and deletes move off the `tam_tty` loop to workers; progress
  stays in a task overlay. `tam_fs_tree` supplies the safe primitives.
- **Cancellable, cached previews** — adopt (P04, 0.4.0). A stale preview
  job is dropped when the cursor moves; text and directories render
  natively, and optional external renderers run through `tam_exec`.
- **Bulk rename and shell integration** — adopt (P04-P05, 0.4.0-0.5.0).
  Validate the whole rename set before applying it; `--cwd-file` and
  `--chooser-file` keep the shell and picker workflows simple.
- **Delegation to focused tools** — adopt (P04, 0.4.0). `fd`, `rg`,
  `fzf` and `zoxide` do their own jobs well; tam-file calls them rather
  than rebuilding them, with text fallbacks when they are absent.
- **Plain INI configuration** — adopt (P01, 0.1.0). `tam-file.ini`,
  `keymap.ini` and `theme.ini` via `tam_ini` replace Yazi's TOML files
  and keep one configuration style across Tamlinux.

## Things to avoid

- **Embedded Lua plugins and a package manager (`ya`)** — reject. A
  scripting runtime and FFI surface conflict with a small C17 binary;
  Tamlinux integrations get explicit C code or external commands.
- **DDS pub-sub syncing between instances** — reject. A single-instance
  local file manager has no use for it.
- **Built-in SFTP and pluggable VFS** — reject. Remote filesystems
  belong at the OS layer (FUSE, sshfs) or in external tools.
- **Windows and cross-platform support** — reject. tam-file targets
  Linux and POSIX, including the bare virtual console.
- **Vim chords as the built-in default map** — reject as a built-in mode.
  tam-idol owns one standard key map; user-supplied keymap.ini may add
  Vim chords later (P05), but no default mode switches between maps.

## Where to look

- `arch/yazi-evaluation.md` records the observed structures and
  algorithms: scheduler, entries and folders, preview locks and key
  routing. `tools/pull-references` updates the clone. These are starter
  notes checked against the source before acting on an idea; the review
  is recorded in `work/`.

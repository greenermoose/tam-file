# Ideas from oil.nvim

## What it is

- **Maintainer / host:** Steven Arcangeli (`stevearc`); Neovim plugin,
  not a stand-alone program. Neovim 0.10+ (older branches for older
  Neovim). Terminal or GUI Neovim.
- **Language:** Lua (Neovim API).
- **Licence:** MIT (repository `LICENSE`).
- **Status:** Active; README fetched 2026-12-19, with a Neovim 0.12
  `vim.pack` install note, so development is current. Latest release
  number not verified this run.
- **Repo / source:** <https://github.com/stevearc/oil.nvim>
- **Integration model:** A directory opened with `nvim .` or `:e ui` —
  becomes a normal editable Neovim buffer (`oil://` scheme). You edit
  names as text and `:w` applies create / rename / move / delete.
  Cross-directory edits work across buffers, in the current window
  or a floating window. Optional SSH / S3 adapters, an icon provider,
  and LSP file-operation notifications sit behind the same buffer.

## Ideas worth taking

- **Edit directory as text, `:w` applies — adopt (PH04, 0.4.3).** This
  is the cleanest statement of tam-file's planned bulk rename: open
  the selection (or one directory listing) in `$EDITOR` (`tam-edit`),
  let the user edit names with ordinary text tools (`query-replace`,
  rectangles, macros in the editor), then diff old against new,
  show the proposed operations, and apply only on confirmation.
  Oil proves the interaction needs no in-file-manager text editor;
  tam-file stays a pure C17 + libtam TUI and delegates editing to
  `tam_exec("$EDITOR")`, exactly as P04 already plans.
- **Diff-confirm before applying, with per-operation feedback —
  adopt (PH04).** Oil parses the buffer, computes the operation set,
  and reports failures per entry instead of failing the whole write.
  tam-file should do the same: validate the whole rename set first
  (collisions, cycles, missing parents, line-count changes), show a
  one-screen diff summary, then apply through `tam_fs_tree` one
  operation at a time and report which entries failed and why,
  leaving successes in place. No silent partial apply.
- **Cross-directory edits in one pass — consider (PH04).** Oil lets
  a rename move a file to another directory by editing its path in
  the same buffer. For tam-file this maps to the `$EDITOR` listing
  carrying full paths (or paths relative to a stated root), so one
  editing session can reorganise across directories — but only
  within one filesystem, with the diff-confirm step policing
  escapes (`..`, absolute paths outside the root, symlink parents).
- **Optional simple-edit confirmation skip — consider (PH04).**
  Oil can skip its confirmation popup for simple renames. A tam-file
  equivalent (confirm always by default; a config flag to apply a
  single-line rename straight away) keeps the VT flow fast at 24
  rows without weakening the default safety story.
- **Trash instead of permanent delete, as a buffer option — adopt
  (PH05, 0.5.1).** Oil's `delete_to_trash` option sends deletions to
  the trash by default-off config. Tam-file's PH05 trash plan should
  keep the same shape: delete-to-trash by default, permanent delete
  a distinct, confirmed action.
- **Floating / transient open — consider (PH02).** `--float` shows the
  directory without surrendering the editor layout. The transferable
  part is posture, not windows: tam-file opened from a shell or
  editor should be easy to enter and leave, restoring the previous
  directory on exit (`--cwd-file`, already PH02).

## Things to avoid

- **Neovim buffer machinery as the model — reject.** Oil's power
  comes from living inside Neovim: buffers, `:w`, autocmds, LSP
  notifications, floating windows. Tam-file is a stand-alone TUI in
  C17; it must not grow an editor-buffer clone, a Lua runtime, or
  an LSP client. The `$EDITOR` hand-off gets the editing payoff
  without the host.
- **SSH / S3 adapters — reject.** Remote browsing belongs to
  sshfs/FUSE or external tools (see vim-netrw.md). A VFS adapter
  layer multiplies `tam_fs_tree` safety questions (cross-filesystem
  deletes, symlink following) for no PH02–PH06 requirement.
- **Icon-provider dependency — reject.** Oil needs an external icon
  plugin for its nicest display. On `TERM=linux` at 24 rows, icons
  are width and font risk with no navigational payoff; plain names
  plus type suffixes (`/`, `@`) are the safe baseline.
- **Hijacking the default directory handler — reject as a default.**
  Oil takes over `nvim .` by default. Tam-file invoked explicitly
  is fine; silently replacing `ls`/`cd` workflow is not a tam-file
  concern, and tam-pane / shell integration stays opt-in.

## Where to look (inspected)

- Repository README (raw, master branch): requirements, quick start
  (`nvim .`, `:w` to apply, `-` to go up, `:Oil --float`), options
  (`default_file_explorer`, `delete_to_trash`, skip-confirm for
  simple edits), adapters and API sections.
  <https://github.com/stevearc/oil.nvim>
- `doc/oil.txt` in the same repo for `:help oil-columns`,
  `:help oil-trash` before acting on column or trash details.

## Evidence

- **README-only** (plus licence file presence in repo listing),
  inspected 2026-12-19 via raw.githubusercontent.com README.
- Gaps: no source files read this run; latest release number and
  the LSP-notification details rest on the README and the CSV row,
  not on code. Behaviour claims above are the README's own.
- tam-file lens applied throughout: pure C17 + libtam stand-alone
  TUI, not an editor plugin; `$EDITOR` bulk rename is PH04 (0.4.3).

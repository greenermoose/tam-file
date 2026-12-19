# Ideas from fm (zulfikawr)

## What it is

- **Maintainer:** handle `zulfikawr`; real name not verified this
  run. **Language:** Go. **Licence:** MIT (README badge and
  License section; GitHub API `spdx_id: MIT`). **Status:** v1.0.1
  per project site; pushed 2026-10-30 (GitHub API). Very small
  project (3 stars at check).
- **Repo:** <https://github.com/zulfikawr/fm>; site
  <https://fm.zulfikar.site/> (linked from README).
- **Layout:** tabbed TUI (up to 9 tabs, 1–9 switch), mouse support,
  Nerd Font icons, built-in trash and SSH/SFTP remote access per
  README/docs index.
- **Size:** "single static binary" is the framing; no byte/RAM
  figure in the README read. Go runtime size unmeasured here.
- **Grade for tam-file: D — reject; useful mainly as a name-
  collision warning and a list of features tam-file has decided
  against.** Go, remote backends and auto-cleaning trash conflict
  with decided PH03–PH06 directions.

## Ideas worth taking

- **Disambiguation discipline — adopt (docs only).** This desk now
  has at least three unrelated programs called `fm` (qkzk, zulfikawr,
  plus others in the survey). Tam-file docs and `tam` corpus entries
  must always qualify the codename (fm-qkzk, fm-zulfikawr) —
  adopt that habit in `UPSTREAM.md`/corpus notes so future agents
  do not merge two projects' claims into one report.
- **Trash with conflict handling — consider the negative space
  (PH05).** fm advertises a built-in trash; tam-file plans XDG
  Trash with restore metadata (PH05, 0.5.1). The only transferable
  bit is naming conflict-on-restore as a first-class case in the
  PH05 plan: restoring onto an existing path must stop and ask,
  resolved through `tam_fs_tree` no-overwrite rules, never
  silently overwrite.
- **CLI subcommands beside the TUI (`-s` search, `-i` info, `-a`
  analyze) — consider, lightly (PH04).** One binary that is also a
  scriptable search/info tool is the shell-composition seam in
  miniature. Tam-file's seam is `--cwd-file`/`--chooser-file` and
  `tam_exec` delegation (PH04 `fd`/`rg`); a future `tam-file
  --search` that prints paths could serve `tam-clam` pipelines —
  but only if it reuses the same non-blocking scanner, not a
  second engine.

## Things to avoid

- **Built-in SFTP/remote panes — reject.** PH06 explicitly
  excludes a VFS abstraction; remotes belong to sshfs/FUSE or
  external tools. A Go SFTP client inside the manager also breaks
  the pure-C17+libtam rule.
- **Trash auto-cleanup — reject.** Automatic expiry of trashed
  files destroys the audit trail Tamlinux wants (what was removed,
  where, when, how to undo). Trash emptying is a deliberate,
  reviewed action; see synthesis delete-safety layers.
- **Go implementation and static-binary argument — reject.**
  “Single static binary” does not offset a non-C17 stack, Go
  runtime weight on old hardware, or README-only feature claims
  for a 3-star project.
- **Nerd Font icon dependence — reject.** Icons that need a patched
  font fail on `TERM=linux` VT and plain tam-last alike; tam-file
  identity comes from text glyphs (`> [ ]`/`[x]`) that survive
  VT102-class terminals.

## Where to look

- README (features, tabs, CLI flags, licence):
  `raw.githubusercontent.com/zulfikawr/fm/master/README.md`
- Docs index linked from README (`docs/features.md`,
  `docs/remote-access.md`, `docs/trash.md`): not opened this run.
- <https://github.com/zulfikawr/fm>, <https://fm.zulfikar.site/>

## Evidence

- **README-only**, 2026-12-19: repo README read; licence and push
  date via GitHub API. This upgrades the survey's “site only,
  repo not opened” to a primary README read, but nothing deeper.
- Gaps: `docs/` pages not read, no source read, no build/run.
  Remote/trash/tab claims are README assertions from a very small
  project; developer identity unverified.

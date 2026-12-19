# Ideas from sff

## What it is

- **Maintainer:** Shi Yanling (`sylphenix`). **Language:** C core
  plus a POSIX-shell extension script. **Licence:** BSD-2-Clause
  (`LICENSE` read this run: copyright 2024–2026 Shi Yanling).
  **Status:** active; Codeberg `main` tip 2026-12-18 (API), 1.3
  packaged 2026 per survey. Codeberg is canonical (repo API;
  GitHub mirror exists per survey but Codeberg carries the
  history and releases).
- **Repo:** <https://codeberg.org/sylphenix/sff>
- **Layout:** single pane, type-to-navigate, multi-tab,
  cross-directory selection, customisable detail columns.
- **Size:** “fast startup and low memory footprint” claimed, no
  figure in the README read. Repo size 653 (Codeberg API) is a
  repository measure, not a binary size — do not conflate them.
- **Grade for tam-file: A− — the C-core/shell-ops split is the
  most Tamlinux-shaped architecture in this category.** BSD-2 C;
  the split ports to C17+libtam with the shell side replaced by
  `tam_fs_tree` primitives and INI-configured commands.

## Ideas worth taking

- **Core browses/selects, extensions operate — adopt the split,
  not the shell (PH03/PH04).** sff's suckless-guided design keeps
  the C program to browsing and selection while a POSIX shell
  extension does copy/move/delete, search (`find`/`fzf`) and
  archive work. Tam-file's version: the C17 core owns listing,
  selection and review; mutations go through `tam_fs_tree`
  (PH03, never follow symlinks/cross filesystems, atomic);
  search/preview/archive delegate to external tools via
  `tam_exec` with fallbacks (PH04). Auditable seam, small core —
  the same conclusion dfm reached from the other direction.
- **Undo/redo of the last operation — consider (PH03).** sff
  offers undo/redo for the *last* file operation only. That
  bounded scope is exactly right for tam-file: one-step undo
  (restore from trash / remove the copy just made, never undo an
  overwrite) beside PH03 rollback-on-partial-failure, instead of
  a general history system. State the bound in the UI (“Undo
  copy of 3 files”) so it cannot be mistaken for time travel.
- **Temporary sudo mode — consider, heavily gated (PH03).**
  sff's built-in sudo mode handles operations on root-owned
  trees. Tam-file analogue: an explicit, visually distinct
  elevation toggle for a single operation, confirmed per batch,
  never a persistent root shell inside the manager; on VT it
  must say so in the status row. Fred approves privileged steps
  individually — the mode must not smuggle standing privilege.
- **Type-to-navigate plus two search tiers — adopt (PH02/PH04).**
  First-letter/incremental narrowing in the listing (PH02 find,
  0.2.2) and delegated deep search (`find` advanced, `fzf` fast,
  PH04 0.4.2) as separate verbs with separate scopes. Tam-file
  must label which tier a result came from; conflating them
  breaks the “what will Copy take?” question.
- **Cross-directory selection + multi-tab — consider (PH03/PH05).**
  Same conclusion as nnn/rover/felix from a fourth direction:
  selection survives navigation, tabs carry per-tab cwd. The
  convergence across independent minimal managers is itself
  evidence for PH03/PH05 priorities.
- **Batch create/rename — adopt (already planned).** Batch
  creation and rename-last-selected match PH03 mkdir (0.3.3)
  and PH04 editor bulk-rename with collision validation (0.4.3).

## Things to avoid

- **Shell scripts performing mutations — reject as stated.**
  sff's extension doing `cp`/`mv`/`rm` inherits dfm's TOCTOU
  objection. Shell is for *user commands* (PH06 hooks); built-in
  ops use `tam_fs_tree` so reflink, no-follow and rollback rules
  are enforceable in one place.
- **Config-by-shell-script — reject.** Tam-file config is INI via
  `tam_ini` (`tam-file.ini`, `keymap.ini`, `theme.ini`, PH01);
  extension *actions* may be external commands named in INI.
- **Unbounded feature list as scope — reject.** Detail columns,
  archive creation, plugins and sudo mode all at once is how a
  “simple” finder stops being simple; tam-file phases these
  (PH03 ops, PH04 preview/search, PH05 tabs/trash, PH06 git/mount)
  and cuts each phase's list at review.
- **Vim-adjacent defaults — reject.** Key help (`?`/`F1`) is
  welcome (PH05 `which-key` overlay), bindings follow `tam-idol`.

## Where to look

- README (features, split, dependencies, install):
  `raw.githubusercontent.com/sylphenix/sff/raw/branch/main/README.md`
  (served from `codeberg.org/sylphenix/sff/raw/branch/main/README.md`)
- Repo/API (canonical host, branch tip, licence):
  <https://codeberg.org/sylphenix/sff>, `api/v1/repos/sylphenix/sff`
- Man page `sff(1)` referenced by README; not read this run.

## Evidence

- **README-only**, 2026-12-19: README and `LICENSE` read from
  Codeberg; status/host via the Codeberg API. Upgraded from the
  survey's “README via search; canonical host unconfirmed” —
  Codeberg main tip 2026-12-18 confirms it.
- Gaps: no C or shell-extension source read, man page not read,
  no build/run. Feature claims (undo, sudo mode, cross-dir
  selection) are documented behaviour, not observed.

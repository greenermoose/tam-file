# Ideas from Emacs Dired (including Wdired)

## What it is

- **Maintainer / host:** GNU Emacs project; core Dired rewritten by
  Sebastian Kremer (1990/91, finished by Richard Stallman 1992).
  Host editor is Emacs (terminal or GUI); Dired is bundled, not a
  separate download.
- **Language:** Emacs Lisp (`dired.el`, `dired-aux.el`, `wdired.el`).
- **Licence:** GPL-3.0-or-later.
- **Status:** Active, shipped with every GNU Emacs release.
- **Repo / source:** <https://git.savannah.gnu.org/git/emacs.git>
  (manual chapter `doc/emacs/dired.texi`).
- **Integration model:** A directory is an Emacs buffer holding an
  `ls`-like listing — normally read-only. Files are *marked*
  (space) or *flagged* (delete) and one command then acts on the
  marked set (copy, rename, delete, shell command, compress).
  Subdirectories can be inserted into the same buffer. **Wdired**
  makes the buffer writable: editing a file name is a rename,
  deleting a line is a delete, and finishing Wdired (`C-c C-c`)
  shows the changes and applies them. Remote directories arrive
  via Tramp under the same commands.

## Ideas worth taking

- **Directory as editable text, applied on finish — adopt (PH04,
  0.4.3).** Wdired is the ancestor of oil.nvim and mini.files, and
  still the clearest specification: edit names as text (with
  query-replace, keyboard macros, rectangles), then finish and
  review a diff before anything touches the filesystem. Tam-file
  realises this by opening the selection in `$EDITOR` (`tam-edit`)
  per P04 — the editor supplies the text machinery, tam-file
  supplies validation, diff-confirm, and `tam_fs_tree` apply. No
  Emacs, no embedded editor.
- **Marks as the primary selection model, distinct from flags —
  adopt (PH03, 0.3.0).** Dired's cleanest idea: *mark* means "act
  on these next" (copy, rename, shell), *flag* means "delete
  these" — two different intents, never confused. Tam-file's
  PH03 selection model should keep that separation: marks/ranges
  for operations, trash/delete as a separately confirmed verb,
  never a mark that silently becomes a deletion.
- **Mark by pattern — adopt (PH03).** Dired marks files matching a
  regular expression (`%m`, `%d` for directories) in one step.
  Tam-file should offer mark-by-extension / mark-by-regex over the
  current listing, cursor-safe on empty results (PH02 filtering
  contract), as the fast path to bulk rename and bulk delete.
- **Act-on-all-files prefix and shell-on-marked-set — consider
  (PH04).** Dired runs a shell command with the marked files
  substituted. Tam-file's transferable form is narrower: a fixed
  set of safe verbs (copy, move, trash, compress, open) applied to
  the marked set, plus `$EDITOR` for rename. Arbitrary shell
  interpolation is a footgun on a VT; if offered at all it belongs
  behind PH06 divergence discussion, not PH03.
- **Inserted subdirectories in one listing — consider (PH06).**
  Dired can insert subdirectories into the same buffer and operate
  across them. Miller columns already give tam-file the parent /
  preview context; a flat multi-directory listing is a possible
  PH06 view for cross-directory rename sets, not a PH02 feature.
- **Preview before acting (image-dired, diff) — consider (PH04).**
  Dired's thumbnails and `diff` on marked pairs map to tam-file's
  PH04 preview pane and a compare verb; keep previews cancellable
  and text-first on `TERM=linux`.

## Things to avoid

- **Requiring Emacs (or any host editor) — reject.** Dired's model
  is inseparable from Emacs buffers, Tramp, and Elisp. Tam-file
  must remain a stand-alone C17 + libtam binary; steal the
  interaction (edit-as-text, marks), not the platform.
- **Tramp-style remote-as-local paths — reject.** Transparent
  remote directories multiply safety cases (credentials, partial
  failure mid-rename-set, symlink policy over the wire). Remotes
  stay at the OS layer (sshfs) or in external tools.
- **Letter-soup keybindings as the interface — reject as defaults.**
  Dired's single-letter commands are dense and Emacs-shaped.
  Tam-file follows the shared `tam-idol` keymap (see P01); any
  Dired-like verb must arrive under tam-file's own bindings and
  `which-key` hints (PH05), legible at 24 rows.
- **Writable buffer with no diff step — reject.** Plain Wdired
  applies on finish with a summary but no per-line review screen
  in older forms; tam-file's `$EDITOR` flow must always show the
  old→new diff and reject ambiguous edits (changed line count,
  duplicate targets) before applying. See oil-nvim.md.

## Where to look (inspected)

- Emacs manual, Dired chapter, from the Savannah git repo:
  `doc/emacs/dired.texi` — marks vs flags, mark-by-regex, shell
  commands on marked files, inserted subdirectories, the Wdired
  section, image-dired. Fetched 2026-12-19.
  <https://git.savannah.gnu.org/git/emacs.git>
- In the same repo: `lisp/dired.el` header (Kremer rewrite note),
  `lisp/wdired.el` for the apply-on-finish mechanics, before
  acting on any detail beyond the manual.

## Evidence

- **docs-read** (primary: the Emacs manual in emacs.git), inspected
  2026-12-19. Licence and authorship from the manual/file headers
  via the CSV row and manual front matter.
- Gaps: `dired.el` / `wdired.el` source not read this run; Wdired
  confirmation-screen details are from the manual, not code.
- tam-file lens: pure C17 + libtam stand-alone TUI; transferable
  ideas are edit-as-text with diff-confirm, marks, mark-by-pattern,
  and preview — realised through `$EDITOR` (PH04), not an editor
  plugin.

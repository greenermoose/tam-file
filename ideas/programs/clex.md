# Ideas from CLEX

## What it is

- **Maintainer:** Vlado Potisk (Slovakia). **Language:** C with
  ncurses. **Licence:** GPL-2.0-or-later (`COPYING` in repo; project
  page states version 2 or later). **Status:** bug-fix only; last
  major release 2011, v4.7 uploaded to GitHub in 2022. The project
  page says so itself.
- **Repo:** <https://github.com/xitop/clex>; project page
  <https://xitop.github.io/clex/>
- **Layout:** single panel, full-screen, with a command line at the
  bottom. No panes competing for 24 rows.
- **Size:** no size or memory claim found in the README or project
  page; do not infer one from "lightweight" wording.
- **Grade for tam-file: B — the shell-composition idea is the
  harvest; the no-commands stance is a caution.** Pure C/curses
  fits the stack; GPL-2.0-or-later means ideas, not code copying.

## Ideas worth taking

- **Manager as command composer — consider (PH02/PH06 seam).**
  CLEX has *no built-in commands*: it inserts filenames (with
  automatic quoting of special characters), offers completion,
  history and templates so the user builds a shell command, sees
  it, edits it, then runs it. For tam-file this is the cleanest
  statement of the shell-composition seam with `tam-clam`: a
  "compose" action that fills a visible command line with the
  reviewed, quoted selection instead of executing immediately.
  Quoting visible before execution is a safety feature on a VT
  where a copy-paste error is expensive to undo.
- **Built-in `cd` and `rm` warning inside the composer —
  consider (PH02).** CLEX processes `cd` internally and warns on
  `rm`. Tam-file analogue: the composer recognises navigation and
  destructive verbs and routes them through `tam_fs_tree` checks
  (never follow symlinks, never cross filesystems on delete)
  rather than treating every line as opaque shell text.
- **Context-sensitive help and command undo/redo of the *line* —
  consider (PH05).** Editing mistakes in a composed command are
  cheap to make at 80 columns; line-level undo is a small,
  contained feature that does not need editor machinery.
- **Few-mistakes argument for one panel — consider.** The project
  claims a unique one-panel interface "lessens the probability of
  mistake". Translated: one visible listing plus one visible
  pending-command line makes the target of an operation harder to
  misread than a split view at narrow widths.

## Things to avoid

- **No built-in file operations — reject as tam-file's model.**
  tam-file's PH03 is built on `tam_fs_tree` copy/move/delete with
  progress, cancellation and no-overwrite handling. CLEX's refusal
  is coherent for a shell add-on, but tam-file is the manager, so
  composition should be an *additional* seam beside direct
  operations with review, not a replacement for them.
- **GPL code reuse — reject.** GPL-2.0-or-later code copied into a
  BSD/MIT-style Tamlinux tree would poison the licence; take the
  design, write fresh C17.
- **Feature freeze as a maintenance model — reject.** Bug-fix-only
  since 2011 is honest but is not a dependency tam-file can ride.

## Where to look

- Repo README and `COPYING`: `raw.githubusercontent.com/xitop/clex/main/README.md`
- Project page (features, licence, status): <https://xitop.github.io/clex/>
- Repo tree (`src/`, `docs/`) via GitHub API `repos/xitop/clex/contents`

## Evidence

- **docs-read**, 2026-12-19: project page (full feature list and
  status statement) and repo README/`COPYING` header. No source
  files read this run.
- Gaps: no man page read, no build/run; automatic-quoting and
  completion behaviour are project-page claims, not observed.

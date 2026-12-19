# Ideas from Sunrise Commander

## What it is

- **Maintainer / host:** José Alfredo Romero Latouche (author);
  maintenance by volunteers since. Host editor: GNU Emacs — Sunrise
  is a derived Dired major mode confined to its pane buffers, so
  Dired and Sunrise buffers coexist without keybinding collisions.
- **Language:** Emacs Lisp (built on Dired).
- **Licence:** GPL-3.0-or-later (per CSV row / Gentoo package
  metadata; no licence file read this run).
- **Status:** Volunteer-maintained and slow (Gentoo package
  `6_p20210927` cited in the CSV row); the GitHub README is a
  complete terse user's guide, so the feature surface below is
  documented even if development is quiet.
- **Repo / source:** <https://github.com/sunrise-commander/sunrise-commander>
- **Integration model:** Orthodox twin panes on Dired. Each pane
  has its own history stack (`M-y`/`M-u`), panes transpose with
  `M-t`, layout switches horizontal/vertical/top, and panes can
  be put in Editable Dired mode (`C-x C-q`, commit `C-c C-c`,
  abort `C-c C-k`). VIRTUAL mode turns grep/find/locate/recent
  output into an operable pane. Extras: smart file/directory
  comparison (first marked pair, or same-named file across
  panes), fuzzy pane refinement with revert, sticky search across
  directories, recursive size of the marked set, and AVFS archive
  navigation.

## Ideas worth taking

- **Proof that twin-pane + edit-as-text + virtual dirs compose —
  adopt (PH04/PH05, architecture evidence).** Sunrise is the
  existence proof for tam-file's road-map shape: orthodox panes
  (PH02/PH05 tabs), editable listing for bulk change (PH04
  `$EDITOR` rename), and search results as an operable pane
  (PH04 snapshot, see dired-plus.md) are one coherent program,
  not three features. Cite it when PH04 scope is questioned.
- **Per-pane history stacks — adopt (PH02/PH05).** Independent
  back/forward per pane (or per tab) over a *capped* history is
  already PH02's plan ("capped directory history"); Sunrise's
  per-pane stacks confirm the granularity: history belongs to
  the view, not the program. Seek-to-origin applies within each
  stack (vim-vinegar.md).
- **Synchronized navigation as a toggle — consider (PH05).**
  Locking the two panes to the same directory is occasionally
  exactly right (comparing, copying across versions). As an
  explicit PH05 tab/workspace option it costs little; as a
  default it would fight Miller parent/preview semantics.
- **VIRTUAL mode from tools — adopt (PH04, 0.4.2).** `find-name`,
  `find`, `grep`, `locate`, recent-files, and history-ring all
  land as operable panes. Tam-file's PH04 form: `fd`/`rg` results
  and zoxide jumps become snapshot listings (dired-plus.md) with
  full mark/open/rename verbs and stale-entry marking. Sunrise
  validates the *set* of sources; tam-file picks `fd`/`rg` (P04).
- **Smart compare of marked pairs — consider (PH04/PH06).** `=`
  (diff) and `C-=` (ediff) on the first marked pair, falling back
  to the same-named file in the other pane, plus directory
  comparison by date/size/contents: a PH06-grade verb. Tam-file
  version: compare verb on marks → `diff` via `tam_exec`, result
  as a snapshot listing. No ediff clone.
- **Recursive size of marked set (`y`) — adopt (PH03).** One key
  answering "how big is what I marked?" with the `tam_fs_tree`
  recursion policy (symlink/cross-device stops) stated in the
  answer. Cheap, constantly useful before copy/trash confirms.

## Things to avoid

- **Emacs/Dired substrate — reject.** Sunrise inherits Dired's
  buffer model, keybinding peace-treaties, and Emacs-only reach.
  Tam-file is a stand-alone C17 TUI; it takes the composed
  feature *shape*, none of the machinery.
- **AVFS archive-as-directory — reject.** Transparent archive
  browsing needs a FUSE/VFS layer tam-file explicitly avoids
  (PH06: no VFS abstraction). Archives open via external tools
  or the opener rules (PH02/PH04 previews), not as panes.
- **Fuzzy pane refinement with revert dance — reject as designed.**
  Sunrise's refine (`C-c /`, Delete reverts, Return accepts, Esc
  aborts, `g` restores) is clever but is a second filtering
  system beside PH02's incremental filter. One filter model,
  cursor-safe on empty (P02), is enough; at 24 rows two models
  confuse.
- **Sticky search across directories — reject (PH02–PH04).**
  Search that silently persists directory-to-directory until a
  file is hit trades away the visible-state rule. PH04 search
  results are explicit snapshots; no ambient search mode.
- **Buffer-count etiquette — reject.** "Automatically closes
  unused buffers, never more than one or two open" is Emacs
  resource management with no stand-alone analogue.

## Where to look (inspected)

- Repository README (raw, master branch): author/volunteer
  maintenance note, pane histories, transpose, smart compare,
  layout switching, fuzzy refinement, sticky search, Editable
  Dired commit/abort keys, marked-set size, VIRTUAL mode sources
  (find-name/find/grep/locate/recent/history), AVFS note.
  <https://github.com/sunrise-commander/sunrise-commander>
- The EmacsWiki Sunrise page (linked from the README) for the
  fuller tour before acting on any PH05/PH06 item.

## Evidence

- **README-only**, inspected 2026-12-19 via raw README; GPL-3.0
  and slow-release dating from the CSV row/Gentoo metadata, not
  a licence file read this run.
- Gaps: source not read; VIRTUAL internals not inspected; sync-nav
  is CSV-row level. PH02/PH03 items are firm, PH05/PH06 *consider*.
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; per-pane history, virtual panes, marked-set size, and
  compare — realised natively or via `tam_exec`, never via Emacs.

# Ideas from kaktree

## What it is

- **Maintainer / host:** Andrey Listopadov (`andreyorst`); a plugin
  for the Kakoune editor, displayed in a tmux split. Host editor:
  Kakoune (needs a recent master build).
- **Language:** KakouneScript (`kaktree.kak`) with a Perl helper
  driving `ls` (`-1 -F -b -L -A` at minimum). "Works best with
  Tmux".
- **Licence:** MIT per the CSV row (secondary listing); the
  `LICENSE` file was not read this run — verify before any reuse.
  README-only evidence below.
- **Status:** Not actively maintained — the README opens with the
  author stopping Kakoune use, issues closed, pull requests
  welcomed. Effectively frozen.
- **Repo / source:** <https://github.com/andreyorst/kaktree>
- **Integration model:** An interactive, folding file-tree side
  panel in its own Kakoune client/buffer, normally in a tmux
  split on a chosen side with a chosen size. Indentation encodes
  the tree; directory/file icons are configurable (the suggested
  config needs a font with wide Unicode and uses invisible
  characters for alignment because the tree is parsed by
  indentation). Options cover hidden files, sorting, current-line
  highlighting, double-click timing, and Tab-to-open.

## Ideas worth taking

- **Remembered fold/expansion state across refresh — adopt (PH02).**
  Kaktree's small, durable idea: expanding/collapsing survives a
  refresh, so the tree never resets under the user mid-task.
  Tam-file's analogue is per-folder view persistence (sort,
  filter, scroll, cursor — PH02 0.2.1/0.2.2) plus marks surviving
  a directory refresh (PH03). State keyed by stable entry identity
  (P02), not by row number, so a changed directory still lands
  sensibly.
- **Changeable working root — consider (PH02).** A tree bound to
  "where I am now" (root follows the current/open file) is the
  foldable-tree form of tam-file's parent/current Miller panes.
  The transferable bit is cheap root-switching (`-` to parent,
  jump-to-home `~`, both already PH02 navigation), not a second
  tree widget.
- **Minimal plumbing: `ls` + a script — consider (evidence only).**
  Kaktree proves a usable tree can sit on `ls -1FbLA` output and
  one Perl helper. For tam-file this is a floor, not a design:
  PH02's incremental `stat`/`lstat` scanner with stable identity
  is strictly better and already planned; cite kaktree only as
  evidence that the *interaction size* (one panel, fold, open)
  is small enough for a 24-row VT.
- **Hidden-file visibility as an explicit option — adopt (PH02).**
  `kaktree_show_hidden` mirrors every browser's dotfile toggle;
  tam-file keeps it a visible per-view setting (see
  vim-vinegar.md), never an ambient default.

## Things to avoid

- **Indentation-parsed tree with invisible-Unicode alignment —
  reject.** Parsing structure back out of rendered indentation
  (and padding icons with non-space invisibles so `\s` regexps
  still work) is a host-editor workaround. Tam-file holds real
  entry objects; rendering never feeds back into logic.
- **Perl + external `ls` scraping — reject.** Tam-file is pure
  C17 + libtam over POSIX libc; directory reads are incremental
  `readdir`/`stat` work on the worker pool (PH02/PH03), not a
  subprocess whose output format is the API.
- **tmux-split window management — reject.** Kaktree's UX *is*
  tmux splits and a second Kakoune client. Tam-file is itself the
  full-screen program; split management belongs to tam-pane.
- **Wide-Unicode icon sets as the default look — reject.** The
  README's own example warns it needs the right font. On
  `TERM=linux` such glyphs are width risk with no payoff.
- **Adopting a frozen project as a reference implementation —
  reject (process).** Not maintained, issues closed: read the
  README for the two ideas above, then stop. No source debt.

## Where to look (inspected)

- Repository README (raw, master branch): project-status notice
  (unmaintained), Perl/`ls` requirements, tmux guidance,
  configuration options (root/client, split side/size, icons,
  hidden files, sorting, double-click, Tab-to-open), and the
  invisible-character alignment caveat.
  <https://github.com/andreyorst/kaktree>
- `kaktree.kak` in the same repo only if the fold-state or
  root-changing mechanics need detail before PH02 work.

## Evidence

- **README-only**, inspected 2026-12-19 via raw README.
- Gaps: MIT licence from the CSV row/secondary listing, `LICENSE`
  file not read this run; no source read; fold-state persistence
  mechanics are README/CSV-level. The two adopted ideas
  (state persistence, explicit hidden toggle) need no deeper
  evidence, but re-check the licence before quoting anything.
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; nothing Kakoune/tmux/Perl transfers — only view-state
  persistence and root-switching posture.

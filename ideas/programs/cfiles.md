# Ideas from cfiles

## What it is

- **Maintainer:** Manan Singh (`mananapr`). **Language:** C with
  ncursesw. **Licence:** MIT. **Status:** v1.8; last push 2021-08-28
  (GitHub API, checked 2026-12-19), so dormant in practice.
- **Repo:** <https://github.com/mananapr/cfiles>
- **Layout:** single-pane listing with an optional preview pane,
  ranger-like; also a split view. Vim-like keys.
- **Size:** no byte claim in the README; "lightweight, fast and
  minimal" is a project claim, unbenchmarked. Its real weight is the
  dependency list below, which contradicts the minimalism framing.
- **Grade for tam-file: C — consider the preview seam, reject the
  dependency sprawl.** C/ncurses fits, almost nothing else does.

## Ideas worth taking

- **External-tool preview pipeline — consider (PH04).** Image preview
  via w3mimgdisplay/ueberzug, PDF via `pdftoppm`, archives via
  `atool`, media metadata via `mediainfo`: tam-file already plans
  preview through `tam_exec` with cancellation and a text fallback
  (PH04, 0.4.0–0.4.1), so cfiles confirms the seam rather than adding
  one. Adopt the rule "no preview tool, no preview pane, listing
  unaffected", which matters at 24 rows where a dead preview eats
  the file list.
- **Preview as a toggle, not a third column — consider (PH01).**
  tam-file's Miller columns always show parent/preview; cfiles'
  optional pane suggests a cheap narrow-terminal mode: on
  `TERM=linux` at 80x24 a toggleable preview that yields the whole
  width to the listing when off. Layout-independent selection core
  makes this a view choice, not a fork.
- **Bookmarks and fzf search as delegation — consider (PH04).**
  tam-file plans `fzf`/`zoxide` delegation with clean fallbacks
  (0.4.2); cfiles is an early example of the same pattern. Nothing
  to copy beyond confirming the plan.
- **Scripts/user commands — consider (PH05/PH06).** A named user
  command that receives the selection parallels the INI-configured
  external commands tam-file may add; it must receive the frozen,
  reviewed selection, never live cursor state.

## Things to avoid

- **Preview dependency sprawl — reject.** Six optional external
  tools (w3mimgdisplay, ueberzug, pdftoppm, atool, mediainfo, fzf)
  plus `cp`/`mv` for core operations is the opposite of the
  pure-C17-plus-libtam rule. Mutations belong in `tam_fs_tree`
  (PH03), not in shelling out to `cp`/`mv` with their TOCTOU and
  error-reporting problems.
- **X11-era image overlays — reject.** ueberzug/w3mimgdisplay assume
  X11/terminal graphics tam-last may not speak. Image preview, if
  any, goes through whatever tam-last supports with a chafa-style
  character fallback that works on a kernel VT.
- **Vim-like keys as the built-in map — reject.** tam-file defaults
  follow the shared `tam-idol` keymap; vim chords may exist only as
  a user `keymap.ini` (PH05, 0.5.3).
- **Dormant single-maintainer code as a base — reject.** No commits
  since 2021; borrow ideas, not code.

## Where to look

- README (dependencies, build): `raw.githubusercontent.com/mananapr/cfiles/master/README.md`
- Licence badge and AUR link point to `LICENSE` in the same repo.
- <https://github.com/mananapr/cfiles>

## Evidence

- **README-only**, inspected 2026-12-19: README.md from the GitHub
  repo, plus GitHub API repo metadata (pushed_at 2021-08-28, MIT).
- Gaps: no source read, no man page read, no build or run. Preview
  behaviour and key list are README claims, not observed.

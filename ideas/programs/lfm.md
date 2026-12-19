# Ideas from lfm (Last File Manager)

## What it is

A Python/curses Midnight Commander clone by Iñigo Serna, long-lived
since 2001 with a Python 3 rewrite (lfm 3.x; 3.1 per the 2017 man
page), now dormant. Its signature addition is PowerCLI: a real command
interface inside the manager with completion, variable substitution
and persistent history, alongside 1-or-2 panes and tabs.

- Era: 2001–2017 (Python 3 rewrite in the 3.x line).
- Maintainer/vendor: Iñigo Serna.
- Language/platform: Python (curses); Unix console (Linux/BSD).
- Licence: GPL-3.0-or-later (per CSV, from man page/author sources).
- Status: dormant.
- Repository: none found; homepage only, no repo (per CSV).

## Ideas worth taking

- **PowerCLI: a command language inside the manager — consider.**
  lfm's lasting idea is that hotkeys are not enough: a command line
  with completion, variable substitution and persistent history lets
  the user compose operations (rename these, run that on the marked
  set) that no fixed key can express. For tam-file the seam is Lua 5.5
  user commands plus a command prompt in the shared keymap — on a
  24-row screen the prompt is temporary and returns its row. This is
  the strongest argument in this category for treating the command
  line as a first-class surface, not a run-one-shell-command afterthought.
- **One-or-two pane flexibility — consider.** Letting the same program
  run single-pane (more listing height) or two-pane (source/destination
  visible) suits both rescue-console and everyday use. The layout
  switch must be a key in the shared keymap, visible in the status row,
  not a restart-time flag.
- **Persistent history — consider.** Command history that survives a
  restart is cheap and valuable on old hardware, provided it lives in
  a plain INI/state file the user can inspect and clear.

## Things to avoid

- **Python startup cost on old hardware — reject.** lfm proves the UX
  idea, but a Python/curses runtime is the wrong weight for Tamlinux's
  old machines and the wrong language for a pure C17+libtam program.
  Take PowerCLI's interface design; reimplement the seam in Lua.
- **Cloning MC's surface wholesale — reject.** lfm grew as an MC clone;
  inheriting another manager's keymap wholesale produces exactly the
  learnability debt tam-file's own shared keymap is meant to avoid.

## Where to look

- Debian man page (lfm 3.1, 2017) and author announcements — the
  primary-ish sources named in the CSV. No repository was found.

## Evidence

Docs-read (man page level), dated 2026-12-19. Source: historical row
of `ideas/linux-file-managers-2026-12-19.csv`. Gaps: no source tree was
read; current status beyond "dormant" is not verified; homepage-only
distribution means API details rest on the man page.

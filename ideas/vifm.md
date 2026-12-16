# Ideas from Vifm

## What it is

A C and curses file manager with two views and a full Vim-like command
environment. [Upstream](https://github.com/vifm/vifm) lists GPL-2.0.
Manual notes, 2026-12-16, covering the 0.14 family.

## Ideas worth taking

- **Give each view its own filter — consider.** Vifm searches within
  the filtered list. Retain tam-file's separate Find and Filter prompts.
  If Find fails under a filter, say “No match in 8 visible entries”
  and offer Clear filter. A false impression that a file disappeared
  is particularly costly when returning to a saved folder view.
- **Return to earlier lists — consider.** Vifm recalls recent menus.
  Try recalling just the last recursive result list. This supports
  repeated inspection with bounded memory and no disk history.

## Things to avoid

- **Stacking several kinds of filters — reject.** A narrow status row
  cannot explain several independent reasons for a missing file. Keep
  one visible expression and restore its previous value on cancel.

## Where to look

[Vifm manual](https://manpages.debian.org/unstable/vifm/vifm.1.en.html)
under filters, local filter and menu history. Check the
[release notes](https://github.com/vifm/vifm/releases) for version differences.

# Ideas from Necromancer's DOS Navigator (NDN)

## What it is

A long-lived descendant of DOS Navigator — a maximalist orthodox file
manager written in Object Pascal (Delphi) by "Necromancer" (principal
name not verified), ported across DOS, Windows and Linux including
64-bit. It is kept alive as freeware, not open source, and recent
activity is not verified in the CSV.

- Era: DOS Navigator lineage, 1990s–2000s; ports since.
- Maintainer/vendor: Necromancer (name not verified).
- Language/platform: Object Pascal (Delphi); DOS, Windows, Linux.
- Licence: freeware (not open source).
- Status: long-lived freeware; recent activity not verified.
- Repository: none found.

## Ideas worth taking

- **One manager everywhere — consider.** NDN's portability across
  DOS/Windows/Linux, including a 64-bit port, shows the durable demand
  that users carry one mental model across machines. For tam-file the
  transferable form is narrower and stricter: one C17+libtam program
  that behaves identically on a kernel VT and in a terminal, with the
  shared keymap and INI config moving unchanged. Portability of habit,
  not of binary, is the point.
- **Maximalist tool depth as a warning and a menu — consider.** NDN
  piled built-in tools onto the DN base. The lesson to take is a
  curated short list (viewer, editor handoff, archive browse, rename)
  where each tool is non-blocking and cancellable; the lesson to refuse
  is depth for its own sake at 24 rows.

## Things to avoid

- **Freeware without source — reject as a base.** Closed source limits
  reuse to ideas only (CSV). Nothing can be audited, patched or ported;
  tam-file takes the portability instinct, never the code.
- **Delphi/Pascal runtime — reject.** An Object Pascal/Delphi codebase
  cannot and should not enter a pure C17+libtam program, and its
  Windows/DOS assumptions are outside `TERM=linux` entirely.

## Where to look

- Wikipedia legacy lists and community notes (secondary, per CSV).
- The DOS Navigator row in the survey for the shared DN lineage.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: principal developer's
real name, exact language/toolchain details and current activity are
not verified; no primary source was read and no repository exists.

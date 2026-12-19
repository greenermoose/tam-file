# Ideas from Volkov Commander

## What it is

Vsevolod V. Volkov's MS-DOS orthodox file manager: the whole program
in under 100 KB of pure x86 assembly (size claim project-reported,
unbenchmarked here). Signature touches: Ctrl-[ and Ctrl-] path
insertion, a quick tree panel, nested user menus, and archive-as-
directory in 4.99. Volkov Commander 4.05 (stable, 2000) is the last
stable line per the CSV; the source was reportedly released under
BSD-2-Clause in 2026.

- Era: DOS era; 4.05 stable in 2000, 4.99.08 alpha last (per CSV).
- Maintainer/vendor: Vsevolod V. Volkov.
- Language/platform: x86 assembly; MS-DOS.
- Licence: shareware originally; BSD-2-Clause source release reported
  2026 (per CSV, reports only).
- Status: dead/hold.
- Repository: `https://github.com/ddanila/vc` — preservation work by
  Danila Sukharev, not original upstream (flagged in CSV).

## Ideas worth taking

- **Size as a feature — adopt as discipline.** A complete orthodox
  manager under 100 KB is the extreme proof of the frugality pole
  the research notes name for old hardware. tam-file should state a
  size/RSS/startup budget up front and keep a rescue-grade mode that
  works on a kernel VT with no mouse. Pure C17+libtam, no framework,
  is how that budget is met; assembly is not required to learn it.
- **Nested user menus — consider.** Volkov's user menus (plain files
  the user edits to add nested commands) are extensibility without a
  plugin ABI. tam-file's equivalent is INI-defined user commands and
  Lua functions, visible in the shared keymap. Menus-as-files beat
  menus-as-code for auditability on a borrowed laptop.
- **Path insertion keys — consider.** Ctrl-[ / Ctrl-] inserting the
  other panel's path into the command line is a tiny, high-value
  orthodox trick: copy-destination-by-keystroke instead of retyping.
  It costs one keymap entry and removes a whole class of paste errors.

## Things to avoid

- **Assembly codebase — reject.** Nothing in a pure-assembly DOS
  program can enter a pure C17+libtam program. The reported 2026
  BSD-2 release is unverified reports (CSV), and the GitHub repo is a
  preservation fork in any case.
- **DOS-only assumptions — reject.** Memory-model tricks and DOS
  interrupts have no `TERM=linux` meaning. Take the size discipline
  and the small interactions; leave the platform.

## Where to look

- Wikipedia and Softpanorama (secondary, flagged in the CSV).
- `https://github.com/ddanila/vc` — preservation repository, not
  original upstream; read only with that flag in mind.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: the <100 KB size is
project-reported and unbenchmarked; the 2026 BSD-2 source release is
reported, not verified; no source tree was read for this report.

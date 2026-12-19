# Ideas from nffm

## What it is

"Not/Nothing Fancy File Manager" by Mario St-Gelais: a small C,
mouseless ncurses manager for Linux using hjkl + Tab navigation, with
keys configured by editing `config.h` and recompiling, and its own
`extension.conf` for file-type associations. Old/dormant; the AUR
package was last updated in 2022 (per CSV).

- Era: 2010s ncurses era; AUR last updated 2022.
- Maintainer/vendor: Mario St-Gelais.
- Language/platform: C; Linux terminal.
- Licence: GPL-3.0-or-later (per CSV, from secondary/package sources).
- Status: old/dormant.
- Repository: `https://github.com/mariostg/nffm`.

## Ideas worth taking

- **Mouseless, hjkl + Tab — consider.** Optional mouse support with a
  complete keyboard path is the right default for a kernel VT, where
  the mouse may not exist. For tam-file: every action reachable from
  the shared keymap, mouse strictly an accelerator. Tab to move focus,
  as in every orthodox manager since Norton, keeps the mental model.
- **Extension associations in a plain file — adopt.** `extension.conf`
  is the suckless ancestor of an INI opener table. tam-file should keep
  exactly that shape — a text file the user edits with any editor,
  patterns mapped to commands shown before they run.
- **Small C core, no framework — adopt.** nffm's size discipline is the
  tam-file discipline: pure C17+libtam, one 24-row screen, operations
  non-blocking with progress. The C/ncurses fit is proven by this
  program's whole existence.

## Things to avoid

- **config.h recompilation for keys — reject.** Editing a header and
  rebuilding to change a binding is hostile to testers, to users on
  old hardware who cannot afford rebuild cycles, and to consistency
  with other Tamlinux tools. The Lua/INI equivalent — keys in a
  config file read at startup — gives the same personalisation
  without a compiler in the loop. This is the suckless lesson inverted.
- **Dormant single-maintainer surface — reject as a base.** Useful as
  a design reference; a dormant codebase with a GPL licence recorded
  only via package sources is not something to build on.

## Where to look

- `https://github.com/mariostg/nffm` (repository listed in the CSV;
  not read for this report).
- AUR package metadata for the 2022 last-updated date.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: licence and developer
details are from secondary/package sources (CSV-flagged partial); no
source tree was read; exact release history not verified.

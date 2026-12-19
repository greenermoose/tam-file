# Ideas from PathMinder

## What it is

A 1984 DOS shell by Albert Nurick and Brittain Fraley (Westlake Data
Corporation) that predates both Norton Commander and XTree: a combined
file, directory and application manager with an integrated text editor
and activity logging — all claimed firsts in the sources. A CP/M
version followed. Westlake Data operated 1984–1996 (per CSV).

- Era: 1984, DOS (CP/M version followed).
- Maintainer/vendor: Albert Nurick and Brittain Fraley, Westlake Data.
- Language/platform: not verified; DOS, CP/M.
- Licence: proprietary.
- Status: dead.
- Repository: none found.

## Ideas worth taking

- **Application launching inside the manager — consider.** PathMinder
  treated launching applications as a file-manager job from the start:
  the directory listing is also the program menu. For tam-file this is
  the opener table plus "run here" in the current directory — cheap,
  and it matches how a session home base actually gets used. The
  command must be shown and run non-blocking where it produces output.
- **Activity logging — consider.** An audit trail of what the manager
  did (copied, moved, deleted, launched) is an old idea with modern
  value, especially for destructive operations on refurbished machines
  handed to a new user. tam-file's version should be a plain text log
  in a user-visible place — or the on-screen operation history — not a
  hidden database. A log that the user cannot read is not a safety feature.
- **Shell as home base — consider.** The 1984 framing of the file
  manager as the place you live, launching everything else, maps to
  tam-file as session sets: favourite folders, recent places and the
  opener table, all in INI, all in the shared keymap. One screen,
  24 rows, everything reachable.

## Things to avoid

- **"First" claims as evidence — reject.** The claimed firsts rest on
  secondary sources and a designer's own site. Treat PathMinder as an
  idea source, not a verified priority record.
- **DOS/CP/M runtime — reject.** Proprietary, dead platforms, language
  not verified. Nothing to reuse but the framing above.

## Where to look

- Wikipedia and the designer site nurick.com (secondary, per CSV).

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: programming language
not verified; licence recorded as proprietary from the CSV; no primary
manual was read and no repository exists.

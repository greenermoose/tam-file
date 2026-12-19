# Ideas from UnixTree

## What it is

Rob Juergens' C rebirth of XTree for Unix: an official XTree-for-Unix
lineage continued as a GPL clone presenting the XTreeGold interface on
Linux (also macOS/Windows), with single-key equivalents for tar, find
and grep, archive handling and FTP logging, and its own ecurses layer
because detecting Alt-key combinations needed custom terminal code.
Mostly dormant; fork packages at 3.0.x (per CSV).

- Era: 1990s XTree lineage on Unix; 3.0.x forks since.
- Maintainer/vendor: Rob Juergens.
- Language/platform: C; Unix/Linux, macOS, Windows.
- Licence: GPL (version not verified, per CSV).
- Status: mostly dormant.
- Repository: `https://github.com/dokakod/unixtree` — a fork preserving
  the original; the CSV flags it as not the original upstream.

## Ideas worth taking

- **Single-key Unix-command equivalents — consider.** Mapping tar,
  find and grep to single keys inside a tree browser hides the shell
  behind the visual model. tam-file's honest version: those verbs are
  Lua user commands and named operations in the shared keymap, shown
  in the status row before they run, non-blocking with cancel — never
  a silent shell escape.
- **Tree-first view on Linux — consider.** UnixTree proves the XTree
  tree-plus-files layout works in a terminal: tree above, files below,
  statistics beside. At 24 rows that layout must choose (tree or
  listing gets the rows), which is exactly the experiment worth
  running against the two-pane default.
- **Modifier-key detection is a real cost — adopt as a budget item.**
  ecurses exists because Alt combinations are unreliable across
  terminals. tam-file must budget for this: letter-key equivalents for
  every Alt verb, tested on a plain VT, with the shared keymap as the
  single source of truth.

## Things to avoid

- **Fork-as-upstream confusion — reject.** The dokakod repository is a
  preservation fork. Building on it without checking provenance repeats
  DOS Navigator's murky-licence lesson; the GPL version itself is not
  verified in the CSV.
- **XTreeGold keystroke surface wholesale — reject.** Importing a dead
  DOS program's full key map fights tam-file's own shared keymap.
  Take the tree idea and the verb mapping; design the keys fresh.

## Where to look

- unixtree.org (primary, per CSV) for the project record.
- `https://github.com/dokakod/unixtree` — preservation fork, flagged.

## Evidence

Docs-read at site level plus secondary, dated 2026-12-19. Source:
historical row of `ideas/linux-file-managers-2026-12-19.csv`. Gaps:
GPL version not verified; no source tree was read for this report;
dormancy rests on the CSV's fork-package record.

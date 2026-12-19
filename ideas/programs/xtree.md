# Ideas from XTree / XTreeGold

## What it is

Jeffery C. Johnson's DOS file manager (Executive Systems Inc.) that
made the visual directory tree the primary view: tree above, files
below, statistics beside. Its signature move was logging the whole
disk into memory, then acting across directories; viewers, ZIP
handling and undelete filled it out. XTreeGold added pull-down menus
and a split pane. Production halted in 1995 after the Symantec
acquisition.

- Era: DOS era to 1995 (later Windows/Mac/Unix versions existed).
- Maintainer/vendor: Jeffery C. Johnson, Executive Systems Inc.
- Language/platform: not verified; DOS primarily.
- Licence: proprietary.
- Status: dead (production halted 1995).
- Repository: none found.

## Ideas worth taking

- **Log the whole disk, then act across it — adopt.** XTree's lasting
  idea is the logged volume: scan once, then filter, tag and operate
  across thousands of directories regardless of location, with a flat
  branch view of the tagged set. For tam-file this is the cleanup
  workflow refurbished laptops actually need: one scan (non-blocking,
  cancellable), one flat filtered view sorted by size, bulk operations
  through `tam_fs_tree` revalidation. It is also the disk-usage
  browser folded into the manager instead of a separate tool.
- **Tree as primary view — consider.** Tree-above/files-below is the
  standing alternative to two panes, and UnixTree (see its report)
  proves it in a terminal. At 24 rows tam-file must alternate rather
  than stack: tree view or listing view full-screen, switched by one
  shared-keymap key, never both squeezed.
- **Statistics beside the listing — consider.** Disk free/used and
  selection sizes in the status area answer "can I copy this?" before
  the user asks. tam-file already spends its status row on counts;
  adding bytes for the marked set is the same row, better used.

## Things to avoid

- **DOS proprietary runtime — reject.** Language not verified, no
  source, no DOS. The logged-disk model transfers; nothing else does.
- **Undelete as a manager feature — reject.** Recovery belongs to the
  filesystem layer. tam-file's safety story is confirmation, logging
  and revalidation, not resurrecting deleted entries.

## Where to look

- Wikipedia and Johnson's history reprint (secondary, flagged in the
  CSV; language unverified).
- YtreeNova in the research notes for the living Linux heir of the
  logger model.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: programming language
not verified; no primary manual was read; no repository exists.

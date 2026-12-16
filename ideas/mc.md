# Ideas from GNU Midnight Commander

## What it is

A two-panel terminal file manager in C with a viewer, editor and virtual
filesystems. The full tree at [1cc1022](https://github.com/MidnightCommander/mc/tree/1cc1022e8687bffd1caf1b6477129b7639944a3f)
has 254 tracked C files including tests. The file manager code examined
is GPL-3.0-or-later. Source and manual read in ~/Code/mc on 2026-12-16.

## Ideas worth taking

- **Show available actions where the eye already rests — consider.**
  MC labels function keys by context. Its tree offers Rescan and Forget
  where the file listing offers file actions. In tam-file, change the
  existing status row when marks appear. Show the affected count first,
  then the actual bindings for review and copy. Keep the full help one
  action away. This also works when a terminal intercepts function keys.
- **Turn Find File hits into a working list — consider.** MC calls this
  Panelize. It lets the user leave a result list and return to it. For
  tam-file, keep one session-local result list with a root, query and
  relative paths. Let a user inspect a hit in its folder and return to
  the same hit without repeating the search. Start read-only so that
  two hits called README cannot silently collide on paste.
- **Give the second location a job — consider.** MC can show a listing
  or Quick View opposite the active panel. Try an explicit destination
  header during paste. Let the user inspect the source again without
  changing that destination. This tests the value of two locations on
  a VT before budgeting screen space for two independent listings.
- **Compare before copying — consider later.** MC offers quick, size
  only and thorough comparisons. Its command runs in both directions
  and skips directories. A useful first question is narrower. Which
  names are missing from the destination? Show unreadable entries as
  unknown and require a separate decision to copy. Equal size and time
  cannot establish equal contents.

## Things to avoid

- **Replacing marks during comparison — reject.** MC clears previous
  marks and searches the opposite list by name for each file. A user
  could lose a hand-picked set. Keep differences separate, match sorted
  names in one pass, and restrict comparison to two real folders.
- **Arbitrary shell output as a file list — reject.** MC also supports
  External panelize. A fixed search provider with NUL-delimited paths
  handles embedded newlines without a shell command language.
- **Permanent command line and ten-button strip — reject.** Two rows
  cost two visible entries on a 24-row console. Use a temporary prompt.

## Where to look

Under src/filemanager/ read filemanager.c and tree.c for button labels,
find.c and panel.c for panel_panelize_save and reload_panelized, and
cmd.c for quick_view_cmd, compare_dirs_cmd and compare_dir. Read
doc/man/mc.1.in under Find File, External panelize and Compare directories.

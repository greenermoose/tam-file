# Ideas from GNU Midnight Commander

## What it is

- **Maintainer:** Miguel de Icaza (original); Andrew Borodin and Yury
  V. Zaytsev (current, per CSV/project site).
- **Language/runtime:** C (254 tracked C files incl. tests at the tree
  below).
- **Licence:** GPL-3.0-or-later (`README` in ~/Code/mc).
- **Status/version:** active; CSV records 4.8.33 (2025-01-23). Local
  clone head this run: 1cc1022e8687bffd1caf1b6477129b7639944a3f
  (2026-12-08 merge) — source-read below refers to that tree.
- **Repo:** https://github.com/MidnightCommander/mc ; local ~/Code/mc
- **Layout:** orthodox dual panels, viewer/editor/diff, subshell,
  VFS (FTP/SFTP/archives), hotlist, mouse, Learn Keys.
- **Size/startup:** not project-reported in sources inspected; none
  claimed here.

Source and manual read in ~/Code/mc on 2026-12-16 (prior notes) and
again 2026-12-19 (this expansion). Prior verdicts below are preserved.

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
- **Learn Keys — consider (PH05, 0.5.3).** Source-read this run:
  `CK_LearnKeys` in `src/filemanager/filemanager.c` ("Learn &keys...").
  Runtime key learning answers the VT problem (terminals that swallow
  function keys) better than a fixed table. tam-file form: the
  which-key overlay (PH05) plus `keymap.ini` learning, default still
  the shared tam-idol map.
- **Hotlist — consider (PH05).** `src/filemanager/hotlist.c` (seen in
  tree listing this run). Named jump-to places are the PH05
  bookmarks/tabs companion; INI-backed, one key away.
- **Panelize machinery, precisely — adopt the shape (PH04).**
  Source-read: `panel_panelize_save`/`reload_panelized`/
  `panel_panelize_restore` in `panel.c`, `panelize.c` (external),
  `find.c` setting `is_panelized`. The save/restore/reload
  discipline (root + relative list, reloadable) is the model for
  tam-file's read-only result list above; absolute-path collisions
  remain the reason to start read-only.
- **VFS breadth as a PH06 checklist only — consider (PH06).** `README`
  lists FTP/SFTP/archives browsed as local files. tam-file reaches
  the same places via mounts and `tam_exec` (PH06 excludes a VFS
  abstraction); mc is the feature checklist, not the mechanism.

## Things to avoid

- **Replacing marks during comparison — reject.** MC clears previous
  marks and searches the opposite list by name for each file. A user
  could lose a hand-picked set. Keep differences separate, match sorted
  names in one pass, and restrict comparison to two real folders.
  (Source-read: `compare_dir`/`compare_dirs_cmd` in
  `src/filemanager/cmd.c`, both directions, panelized panels skipped.)
- **Arbitrary shell output as a file list — reject.** MC also supports
  External panelize. A fixed search provider with NUL-delimited paths
  handles embedded newlines without a shell command language.
  (Source: `src/filemanager/panelize.c`, "External panelize".)
- **Permanent command line and ten-button strip — reject.** Two rows
  cost two visible entries on a 24-row console. Use a temporary prompt.
- **In-process VFS and subshell as tam-file mechanisms — reject.**
  PH06: no VFS abstraction; the shell seam is tam-clam/`tam_exec`,
  and a permanent subshell row repeats the two-row cost above.

## Where to look

Under src/filemanager/ read filemanager.c and tree.c for button labels,
find.c and panel.c for panel_panelize_save and reload_panelized, and
cmd.c for quick_view_cmd, compare_dirs_cmd and compare_dir. Read
doc/man/mc.1.in under Find File, External panelize and Compare directories.
Also this run: `README` (licence/features), `panelize.c`, `layout.c`
(panelized swap), `hotlist.c` (tree listing), `git log -1` (1cc1022).

## Evidence

- Grade: **source-read**. Checked 2026-12-19 in ~/Code/mc at
  1cc1022e8687bffd1caf1b6477129b7639944a3f: `README`,
  `src/filemanager/{cmd,panel,panelize,find,filemanager,layout}.c`
  (symbol-level grep + targeted reads), `doc/man/mc.1.in` (filter
  section). Prior source/manual pass 2026-12-16 preserved above.
- Unverified: exact release version at head (CSV's 4.8.33 is from the
  research pass), performance/size, current-maintainer details beyond
  CSV/project site.

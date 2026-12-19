# Ideas from VFU

## What it is

- **Maintainer:** Vladi Belperchinov-Shabanski (“Cade”).
  **Language:** C++ (with C; Perl in build per survey). **Licence:**
  GPL-2.0 (`COPYING` in repo is the GPLv2 text, read this run;
  source header: “Copyright (c) 1996–2026 … Cade”). **Status:**
  long-maintained; 5.09 in 2023 per survey, copyright line runs
  to 2026 — slow but alive.
- **Repo:** <https://github.com/cade-vs/vfu>; project page
  <https://cade.noxrun.com/projects/vfu> (named in source header)
- **Layout:** console manager, categorised single-pane in the
  survey with layout explicitly *not* confirmed orthodox — the
  repo has no README/man page at the paths tried this run, so
  panel shape here is unverified. Do not assert two-pane claims.
- **Size:** no byte/RAM claim found in sources read. Source files
  are substantial (`vfu.cpp`, `see.cpp` ~49KiB alone per API), so
  “console manager” does not imply tiny.
- **Grade for tam-file: C — external panelization and cached tree
  sizes are the harvest; C++, binary config and FTP are rejects.**
  GPL-2.0: ideas only, no code copying.

## Ideas worth taking

- **External panelization — consider (PH04).** VFU has an
  `external_panelizer`/`list_panelizer` (source globals read this
  run): arbitrary command output becomes a file listing. This is
  Midnight Commander's panelize idea in a single-pane tool, and it
  fits PH04's planned results view: run `fd`/`rg`/a user command,
  turn its path output into a read-only, operable listing with
  the producing command and root shown. The listing must carry
  provenance (“from: rg … in ~/x”) or the user cannot tell what
  Copy will take.
- **Directory tree with cached sizes — consider (PH04/PH06).**
  VFU caches directory sizes in its tree view. Tam-file analogue:
  a disk-usage view (PH06 hardening adjacent) with sizes computed
  once by an off-loop worker (PH03 scheduler), cached with a
  visible “as of” state, and invalidated on mutation. Never a
  synchronous recursive walk on the UI thread — that is the
  100k-entry failure mode PH06 exists to prevent.
- **Multiple file masks + regex selection — consider (PH02/PH03).**
  VFU supports several masks and regex select/search. Tam-file's
  filtering (PH02 sorting/filtering, 0.2.1) and selection
  (PH03, 0.3.0) should support *composing* predicates (mask +
  regex + hidden filter) with the active predicate always shown
  in the status row; select-all/invert scope to visible matches
  only, per synthesis rules.
- **One-key commands over modes — consider (PH05).** VFU's pitch
  is fast one-key operation without mode switching. That aligns
  with the shared `tam-idol` single-map decision (PH05 0.5.3,
  `which-key` hints): speed comes from a shallow, documented
  map, not from modal chords. VFU is evidence the demand is
  real even in a 1996-era tool.
- **Internal text/hex viewer — reject the internal part, keep
  the need (PH04).** Users will hexdump a suspect file from the
  manager. Tam-file's answer stays PH04 native text preview +
  external tools via `tam_exec`; a hex view is a small PH04
  previewer plugin-shaped command, not a built-in editor.

## Things to avoid

- **Split text+binary configuration — reject.** VFU keeps
  `vfu.conf` text plus a binary options file (survey; binary
  options mechanism visible in `vfuopt.cpp` naming). Tam-file
  config is INI only via `tam_ini` (PH01): text Fred can read,
  diff and hand-edit in `tam-edit`; binary state is how config
  becomes undebuggable.
- **C++ implementation — reject.** Pure C17 + libtam (PH01).
  VFU's three decades of C++ cannot be adopted incrementally.
- **FTP/archive-as-filesystem built in — reject.** Archives are
  PH04 preview/listings via external tools; FTP-class backends
  are the rejected VFS direction (PH06). Archive *write*
  operations through `tam_fs_tree` are out of scope entirely.
- **GPL-2.0 code reuse — reject.** Fresh C17 for any adopted idea.
- **Asserting VFU's layout from the survey category — reject.**
  This report flags layout as unverified; future readers should
  check `vfumenu.cpp`/`vfuview.cpp` before citing VFU as
  single- or two-pane evidence.

## Where to look

- Source headers and globals (`vfu.cpp`): “panelizer”, masks,
  archive context, copyright/project URL.
  `raw.githubusercontent.com/cade-vs/vfu/master/vfu.cpp`
- `COPYING` (GPLv2), `AUTHORS` (Cade, 1995–2025):
  `raw.githubusercontent.com/cade-vs/vfu/master/`
- Repo tree (no README at master/main paths tried):
  <https://github.com/cade-vs/vfu>

## Evidence

- **source-read (headers/globals only)**, 2026-12-19: `vfu.cpp`
  copyright header and global declarations read; `COPYING` head
  and `AUTHORS` read; repo contents listed via GitHub API.
- Gaps: no README or man page found at tried paths, so feature
  detail (masks, FTP, viewer, config split) rests on survey
  secondary sources plus symbol names. No build/run. Layout
  unconfirmed — the weakest evidence base in this batch.

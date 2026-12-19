# Ideas from pfm

## What it is

- **Maintainer:** `ruittenb` (GitHub handle; real name not verified
  this run), based on PFM.COM by Paul Culley and Henk de Heer.
  **Language:** Perl with curses (`Term::Screen`, ReadLine).
  **Licence:** GPL-2.0 (GitHub API `spdx_id`, checked 2026-12-19).
  **Status:** 2.12.3 packaged in BSD/Gentoo per survey; last push
  2025-03-31 (GitHub API), page moved to GitHub — slow, not dead.
- **Repo:** <https://github.com/ruittenb/p-f-m>; homepage
  <https://ruittenb.github.io/p-f-m>
- **Layout:** single pane, colourised filenames by type, single-
  and multiple-file modes, ReadLine command editing.
- **Size:** no size/RAM claim in the README read; a Perl program's
  footprint is interpreter-plus-modules by construction.
- **Grade for tam-file: C — two-key user commands and VCS-in-listing
  are the harvest (both late-phase); Perl implementation rejected.**
  GPL-2.0: ideas only.

## Ideas worth taking

- **User-defined commands in one or two keystrokes — consider
  (PH05/PH06).** pfm lets users bind arbitrary shell commands with
  wildcards for the selected file(s) to very short chords. This
  is the INI-configured external-command seam (PH05 keymap work,
  PH06 `tam-clif` hooks) at its most direct: the binding table
  lives in config, the command receives the frozen selection as
  quoted argv, and the manager shows the command before running
  it. Wildcard expansion must be visible, never silent.
- **Colour by file type as a listing aid — consider (PH02/PH05).**
  pfm colourises filenames by type. Tam-file's `theme.ini` (PH01)
  can carry a small type-colour table with a hard VT fallback:
  no colour, no loss — meaning must never be colour-only, since
  `TERM=linux` at 8 colours and monochrome printing both occur.
  Executable/dir/other distinctions can also ride on the marker
  glyphs instead of colour.
- **VCS awareness in the listing — consider (PH06).** pfm
  integrates SVN/CVS/Bazaar/Mercurial/Git status into the file
  view. Tam-file PH06 plans a lightweight built-in git status
  view (0.6.1, no Lua runtime/DDS/VFS); pfm is evidence users
  expect status *in* the listing, and a warning that per-entry
  `git status` calls must be batched/cached or the 100k-entry
  hardening (0.6.2) goal dies.
- **ReadLine-style command editing — consider (PH02).** History,
  line edit and completion in the command/search prompt are
  table stakes for a typed interface on a VT; tam-file's prompts
  (incremental find, type-ahead path, 0.2.2) should reuse
  libtam's line editor with history rather than inventing one.

## Things to avoid

- **Perl implementation and CPAN dependency tail — reject.** The
  README lists a dozen modules (`Term::ReadLine::Gnu`,
  `HTML::Parser`, `LWP`, …). Pure C17 + libtam only (PH01);
  Tamlinux scripts are Lua 5.5 and none belong inside tam-file.
- **GPL-2.0 code reuse — reject.** Reimplement the two-key idea
  fresh if PH05/PH06 adopt it.
- **Two-key destructive defaults — reject.** A one/two-key
  *user* command is fine; one/two-key permanent delete is not.
  Built-in mutations keep PH03 review + PH05 trash semantics.
- **Vim-era key habits as defaults — reject.** Bindings follow
  `tam-idol`; pfm's dispatch table is data for a user
  `keymap.ini` at most.

## Where to look

- README (dependencies, install, one/two-key claim):
  `raw.githubusercontent.com/ruittenb/p-f-m/master/README.md`
- <https://github.com/ruittenb/p-f-m>, <https://ruittenb.github.io/p-f-m>

## Evidence

- **README-only**, 2026-12-19: README read from the repo (short;
  mostly the dependency table); licence/push date via GitHub API.
- Gaps: homepage feature pages not opened, no Perl source read,
  no run. The one/two-key, bookmark and VCS claims are README/
  survey statements, not observed behaviour.

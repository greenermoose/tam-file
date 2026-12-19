# Ideas from ranger

## What it is

- **Maintainer:** Roman Zimbelmann (original author); later developers
include Toon Nolten and Wojciech Siewierski (secondary sources; README
defers to `AUTHORS` file).  - **Language:** Python (curses). “An
easily maintainable file manager in a high level language” (README
Design Goals).  - **Licence:** GPL-3.0 (LICENSE file v3 text;
README “License: GNU General Public License Version 3”).  -
**Status/version:** Maintenance/slow-active. README header “Ranger
1.9.4”; `1.9.4 (2024-11-04)` per CSV/secondary.  - **Repo:**
<https://github.com/ranger/ranger> (default branch `master`) — site
<https://ranger.fm/> - **Layout:** Original Miller-column archetype:
parent / current / preview, multi-column display, plus multi-pane
viewmodes for `mc` users (README screenshots). Tabs, bookmarks,
mouse.  - **Claimed size/perf:** No quantified numbers in README
read. Python/curses startup + subprocess previews are the known cost
(research §Old hardware) — qualitatively heavy for old hardware
vs a C binary.

## Ideas worth taking

- **Miller columns with parent context — adopt (PH01, done).**
Ranger is the archetype tam-file’s three-pane compositor already
follows (P01, 0.1.0): parent column shows where you came from, preview
shows where you’re going. At 24 rows the ratio limits matter more
than the layout itself.  - **rifle: opener auto-selection by file
type — adopt pattern (PH02).** “A file launcher that is good at
automatically finding out which program to use for what file type”
(README). tam-file’s opener rules via `tam_exec` + MIME/extension
dispatch (PH02, 0.2.3) are rifle re-expressed in C + INI; fyzenor’s
save-the-default addition (see fyzenor.md) completes it.  - **scope.sh:
external-program previews — adopt (PH04).** Preview via an external
script per file type (images/PDF/archives/media) is the ancestor
of both lf’s previewer protocol and tam-file’s PH04 pipeline:
native text/dir previews, external renderers through `tam_exec`, text
fallback on `TERM=linux`. Ranger proved users will write previewers
if the contract is “file in, lines/image out”.  - **Bulk rename
— adopt (PH04).** “Renaming multiple files at once” (README
Features). tam-file form: open selection in `$EDITOR`, validate whole
set, apply atomically (0.4.3).  - **cd-on-exit shell integration —
adopt (PH02).** “Change the directory of your shell after exiting
ranger” (README). Same contract as elio/lf/superfile; tam-file’s
`--cwd-file` (0.2.3) keeps it.  - **Python plugins/`examples/` scripts
as a catalogue — consider.** `examples/` ships extension scripts
demonstrating composition with other programs (README). tam-file’s
equivalent is external commands + (later) external-script hooks; mine
ranger’s examples for previewer/opener recipes worth translating to
`tam_exec` calls.

## Things to avoid

- **Python runtime — reject.** No Python in Tamlinux repositories
(Plan 68); startup/memory on old hardware is the wrong trade for
a rescue-grade tool. Learn the *contracts* (rifle, scope.sh),
not the implementation.  - **VI key bindings / VIM-like console
as defaults — reject as defaults.** Shared tam-idol keymap owns
defaults (ROADMAP Decided, 2026-11-28); vim chords only via user
`keymap.ini` (PH05).  - **GPL-3.0 code-copying — reject.** tam-file
is MIT-style house practice; ranger is a UX/behaviour reference,
not a code donor. (Ideas/contracts are fine; do not lift Python.)
- **Preview subprocess sprawl without timeouts/cache — reject.**
Ranger-era scope.sh chains (w3m/ueberzeug/X11 assumptions in the
wider ecosystem) must become tam-file’s bounded, cached, cancellable
PH04 jobs with a text fallback.  - **Mouse-everything assumption —
consider only.** Mouse support is welcome where tam-last reports it,
but the kernel VT has none; keyboard-first always.

## Where to look

- README:
<https://raw.githubusercontent.com/ranger/ranger/master/README.md>
(Design Goals, Features list, rifle description, `ranger/config/`,
`examples/`).  - Man page (`man ranger` per README) and `HACKING.md`
— not deep-read this run.  - LICENSE (master): GPL-3.0 text. Site:
<https://ranger.fm/>

## Evidence

- **Grade: README-only.** Inspected 2026-12-19: raw README (master),
LICENSE. No Python source read this run, nothing run.  - **Gaps:**
current maintainer roster (secondary), exact 1.9.4 release date
(secondary), rifle/scope.sh contracts in code, plugin API surface.  -
Perf/size: no numbers in sources read; “Python startup is heavy” is
an inference from the stack + research synthesis, not a measurement. Any
ranger speed claim elsewhere is project-reported.

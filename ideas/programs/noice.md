# Ideas from noice

## What it is

- **Maintainers:** Lazaros Koromilas (`lostd`) and Dimitris
  Papastamos (`sin`), 2f30. **Language:** C (curses). **Licence:**
  BSD-2-Clause (LICENSE file read this run: copyright 2014–2019
  Koromilas and Papastamos). **Status:** 0.8-era; gitweb log ends
  2019-08-28. Effectively dormant; kept alive as nnn's ancestor.
- **Repo:** <https://git.2f30.org/noice> (`git://git.2f30.org/noice`)
- **Layout:** single list, one entry per line, selected item marked
  ` > ` by default; originally driven by a TV remote for a media
  centre. No panes, no preview.
- **Size:** no byte/RAM claim in README or LICENSE read this run.
  “Small” is the project's word (gitweb title: “small file
  browser”); do not convert it into a KiB figure.
- **Grade for tam-file: B− — the minimal-browser proof and the
  remote/appliance lesson transfer; compile-time config does
  not.** BSD-2-Clause C is the right stack shape, a decade old.

## Ideas worth taking

- **One entry per line, marker column, nothing else — adopt as
  the floor (PH01/PH02).** noice's whole UI is a list with a
  ` > ` selection marker. That is the correct mental model for
  tam-file's narrowest mode: at 40 columns on `TERM=linux`, the
  listing with a clear cursor glyph (synthesis proposes
  `> [ ]` / `[x]`) must work before any column, colour or preview
  earns its place. Test the 24-row/40-column floor explicitly;
  drop hints before dropping the hidden-mark count.
- **Remote-control-first navigation — consider (PH05).** A UI
  designed for a TV remote (few keys, big target, no typing) is a
  useful stress test for tam-file's keymap: core navigation and
  operations should be reachable in few chords, with typing
  reserved for search/rename. It also previews an appliance mode
  (`tam-pane` on a wall display) at zero extra cost if the
  keymap stays small. Bindings still come from `tam-idol`.
- **Portability by avoiding platform APIs — consider (PH01).**
  noice builds on OpenBSD through IRIX/Haiku/Solaris with only
  curses required (README build notes). Tam-file targets Linux
  only, but the discipline — POSIX/libc + libtam, no exotic calls
  without fallback — is the same, and it is what makes VT support
  credible.
- **Filter prompt renamed to `/` (2019 log) — consider (PH02).**
  The last commits rework the filter prompt and CWD formatting:
  naming the incremental filter `/` matches the search-as-you-type
  convention users bring from shells/editors. Tam-file's
  incremental find (PH02, 0.2.2) should use the same word in its
  prompt so help text, prompts and muscle memory agree.

## Things to avoid

- **`config.h` compile-time configuration — reject.** noice (like
  dfm/rover/sff's suckless side) reconfigures by editing a header
  and rebuilding. Tam-file config is INI via `tam_ini` (PH01);
  Fred edits files, he does not rebuild his file manager to move
  a key.
- **Browser-only scope as tam-file's scope — reject.** noice
  deliberately does little; tam-file PH03–PH06 add operations,
  previews, tabs and trash. noice is the floor plan, not the
  house. nnn (its descendant) shows which additions survived.
- **Dormant upstream (2019) as a dependency — reject.** BSD-2
  would permit borrowing small, attributed pieces, but a frozen
  2019 curses browser gains tam-file nothing its own code lacks.
- **Default vim-style assumptions — reject.** noice's keys are
  its own; tam-file defaults follow `tam-idol`, vim chords only
  via user `keymap.ini` (PH05).

## Where to look

- README (what it is, remote origin, build notes):
  <https://git.2f30.org/noice/file/README.html>
- LICENSE (BSD-2-Clause): <https://git.2f30.org/noice/file/LICENSE.html>
- Log (last commits 2019-08): <https://git.2f30.org/noice/>

## Evidence

- **docs-read**, 2026-12-19: README and LICENSE read via the
  project's gitweb; log head read for status dates. The plain
  `git.2f30.org/noice/plain/...` URLs failed (HTTP 000) during
  this run; gitweb file pages are the same primary source.
- Gaps: no source read, no man page read (`noice.1` referenced by
  README but not opened), no build/run. Key bindings beyond the
  ` > ` marker are therefore unverified here.

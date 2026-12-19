# Ideas from clifm

## What it is

- **Maintainer:** Leo Abramovich. **Language:** C. **Licence:**
  GPL-2.0-or-later (README "License" section and `LICENSE`).
  **Status:** active; v1.29 reported 2026-09-18 in the survey CSV,
  README badges point at latest releases.
- **Repo:** <https://github.com/leo-arch/clifm>; docs wiki linked
  from the README.
- **Layout:** no TUI at all — a shell-like command line with a
  numbered entry list. This is the anti-layout: it spends zero
  rows on chrome, which is precisely why it interests tam-file.
- **Size:** README claims it runs on VT102-only terminals, 8-colour
  and no-Unicode terminals, even a DEC VT100 (project-reported,
  wiki-linked, unbenchmarked). No binary-size figure claimed.
- **Grade for tam-file: A− — best VT/old-hardware reference in this
  category; its CLI grammar informs, its shape does not replace
  tam-file.** GPL-2.0-or-later: ideas only, no code copying.

## Ideas worth taking

- **VT102-class frugality as a tested target — adopt (PH01/PH06
  hardening).** clifm's claim to run on a VT100-class terminal is
  the extreme form of tam-file's `TERM=linux` requirement. The
  transferable discipline: no Unicode assumption, no 256-colour
  assumption, no alternate-screen assumption without fallback, and
  a layout that still works at 24 rows. Put a VT100-emulation
  smoke check in the PH06 100k-entry/cold-start hardening (0.6.2)
  rather than treating VT support as a README sentence.
- **Entry List Numbers (ELNs) — consider (PH02).** Numbering every
  visible entry so an operation can name entries by index ("copy
  3 7 12") costs no mode switching and gives the status row a
  precise referent — exactly the "can I tell what Copy will take?"
  question. ELNs also survive filtering better than relative
  cursor positions. Pairs with tam-file's planned hidden-mark
  count in `draw_status`.
- **Command-line expansions — consider (PH03/PH05).** Expansions
  for bookmarks, selected files, tags and MIME types in a typed
  command are the clifm form of the shell-composition seam: the
  selection becomes words the user can see and edit before
  execution. Tam-file equivalent: expansions inside a compose
  line, resolved against the frozen selection, quoted visibly.
- **Tags and filters beside bookmarks — consider (PH05).** A tag
  is a named, cross-directory set that is not a directory; this
  complements the planned cross-directory registers (PH03) and
  gives "collect receipts from Downloads and Mail" a name the
  user can say later, without nnn's `.selection` file.
- **Frecency directory jumper — consider (PH04).** Delegating the
  jump to zoxide is already planned (0.4.2); clifm's built-in
  kangaroo jumper shows the fallback shape when zoxide is absent:
  a small internal frecency list, not a new subsystem.
- **Workspaces (up to eight) — consider (PH05).** The same
  lesson as nnn contexts/rover tabs: named places, cheap to cycle,
  shown compactly. Tam-file's PH05 tabs (1–9) cover this; clifm
  adds that a workspace need not be a tab — it can be a name in
  the config.

## Things to avoid

- **Replacing the TUI with a CLI — reject.** tam-file is a
  three-pane Miller-column manager (PH01, done); clifm's insight
  is about frugality and naming entries, imported into that shape,
  not a reason to drop panes.
- **Autosuggestion/syntax-highlighting machinery — reject for
  now.** At 24 rows and VT102 colour depth, suggestion UI is
  chrome clifm can afford because it has no panes; tam-file
  cannot, until PH05 keymap work is settled.
- **Plugin system and autocommands as a runtime — reject.**
  Tamlinux rules keep tam-file pure C17 + libtam with INI config;
  user actions are external commands, not loaded plugins.
- **GPL code reuse — reject.** Fresh implementation of the ideas.

## Where to look

- README (features, VT100 claim, ELNs, licence):
  `raw.githubusercontent.com/leo-arch/clifm/master/README.md`
- Wiki pages linked from README (Specifics/workspaces/jumper,
  Common-Operations/ELNs and tags): <https://github.com/leo-arch/clifm/wiki>
- <https://github.com/leo-arch/clifm>

## Evidence

- **README-only**, 2026-12-19: full README read from the repo,
  including its licence statement and feature/warning lists.
  Wiki pages were *linked* from the README but not opened this
  run, so ELN/jumper/workspace detail beyond README sentences is
  unverified.
- Gaps: no source read, no build/run, no VT100 test. All
  performance and compatibility claims are project-reported.

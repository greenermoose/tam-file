# Ideas from File Commander (Brian Havard)

## What it is

- **Maintainer:** Brian Havard (surname Havard, not Harvard, per CSV).
- **Language/runtime:** not verified from a primary source this run.
- **Licence:** shareware/proprietary (CSV; no primary licence inspected).
- **Status/version:** classic text-mode orthodox manager; OS/2 origin
  1993, Windows 1997, Linux 2011; CSV records stable 2.40/2.41 (2011)
  and reported 2.50 beta snapshots. No public repo found.
- **Repo:** none found — see Evidence.
- **Layout:** two panels, built-in editor with undo/redo, syntax-
  highlight viewer, user menu and command line with macro symbols.
- **Size/startup:** not reported in sources available here.

## Ideas worth taking

- **Regex file selection — consider (PH03, 0.3.0/PH04).** Selecting by
  pattern (not only by hand) is an orthodox power feature tam-file's
  selection model should evaluate beside glob marking: it serves
  cleanup jobs across a directory without a shell round-trip.
- **Macro symbols in user menus/commands — consider (PH05).** Symbols
  expanding to selected files / panel folders in user-defined commands
  are goful's `%f/%m/%d2` idea in older dress. For tam-file the safe
  form is a visible, quoted command preview before execution (PH03),
  never silent expansion into a shell.
- **Shift-Enter: run in a separate session — consider (PH03).** A
  one-key "run this detached, keep managing" gesture fits the worker
  model: the manager stays responsive while the job runs.
- **Editor with undo/redo beside the panels — consider (PH06).** The
  built-in editor is a `tam-edit` handoff question (PH06 handoff
  contracts), not a reason to embed an editor in tam-file.

## Things to avoid

- **Proprietary/no-source dependence — reject.** With no public source
  to inspect, nothing can be reused or audited; ideas only, and every
  claim here stays graded secondary.
- **Own console layer needing VC/X11, not SSH — reject.** CSV (via
  Softpanorama) notes its Linux console layer needs a virtual console
  or X11 and fails over SSH. tam-file must run over any `TERM=linux`
  VT and in tam-last; key handling goes through libtam.
- **Shareware-era feature accretion without a safety model — reject.**
  Regex select + macros are powerful exactly where no-overwrite and
  trash-by-default (PH03/PH05) must bound them.

## Where to look

- No upstream repo located this run. Secondary pointers in the CSV
  row for "File Commander (Brian Havard)" (Softpanorama notes).
- Compare goful (`programs/goful.md`) for the same macro idea from a
  primary README.

## Evidence

- Grade: **secondary**. Checked 2026-12-19: CSV row and research .md
  orthodox table (which rest on secondary sources); a web search for a
  primary Havard source this run returned no usable primary page.
- Unverified: language, licence text, current status/version, and
  every feature claim above. Treat as starter notes, not verified.

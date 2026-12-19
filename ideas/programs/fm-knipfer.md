# Ideas from fm (Tyler Knipfer)

## What it is

- **Maintainer:** Tyler Knipfer (mistakenelf). Distinct from other
  same-named `fm` projects (see CSV note).
- **Language/runtime:** Go with Bubble Tea/Bubbles/Lip Gloss, Glamour
  (Markdown), Chroma (syntax), Cobra (CLI) — README "Built With".
- **Licence:** CSV records MIT; not stated in the README inspected
  this run — unverified here.
- **Status/version:** not verified this run (README shows release/AUR
  badges but no version number in the text fetched).
- **Repo:** https://github.com/mistakenelf/fm
- **Layout:** CSV describes a dual-pane manager emphasising rich file
  previews. The README fetched this run lists preview features but
  does not itself describe the pane layout — flagged unverified below.
- **Size/startup:** not project-reported in sources inspected.

Disambiguation: not mreyoud/fm (C99 ncurses) and not the Rust/Go
same-named projects in other CSV categories.

## Ideas worth taking

- **Preview breadth as the headline — consider (PH04, 0.4.0/0.4.1).**
  Syntax-highlighted source (Chroma themes), rendered Markdown,
  images as strings, PDF reading. tam-file's preview pipeline (PH04)
  should rank text/Markdown/archive previews first; image rendering
  stays delegated to whatever tam-last supports, with text fallback.
- **Theme flags that adapt to light/dark background — consider
  (PH05).** README warns syntax colours need the right theme flag on
  light vs dark terminals. `theme.ini` should carry that distinction
  explicitly rather than assuming a dark VT.
- **Selection-path exit contract — adopt (PH05, 0.5.2).** `--selection-path`
  writes selected paths and exits on `E` — the same seam as tam-file's
  planned `--chooser-file`. A stable, documented output contract
  matters more than the key.
- **Resize-aware layout — adopt (PH02).** Layout adjusts to terminal
  resize; on tam-pane tiles and 24-row VTs, redraw-on-resize is basic
  correctness, already implied by libtam rendering.

## Things to avoid

- **Nerd Font icons as a requirement — reject.** README: file icons
  "requires nerd font". tam-file must degrade to plain text on
  `TERM=linux` with no icon font and no mouse.
- **Go/Bubble Tea/Chroma/Glamour stack — reject.** Ideas transfer;
  the runtime does not enter a C17 zero-deps build.
- **Self-update command (`fm update`) — reject.** Tamlinux installs
  recorded deliveries; a manager must not phone home to replace itself.

## Where to look

- README (raw): https://raw.githubusercontent.com/mistakenelf/fm/master/README.md
  — Built With, Features, Usage flags incl. `--selection-path`.
- CSV row (fm, Tyler Knipfer) for the dual-pane claim's provenance.

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch. No source read, no run test.
- Unverified: dual-pane layout (CSV/LinuxLinks claim, not in fetched
  README text), licence, version/activity, platform list.

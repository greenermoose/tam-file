# Ideas from rovr

## What it is

- **Maintainer:** NSPC911 (handle; LICENSE “Copyright (c) 2025
NSPC911”). Name deliberately stylised lowercase “rovr” (README
FAQ).  - **Language:** Python ≥3.13 on Textual (`uv`/`pipx`/`pip
install rovr`).  - **Licence:** MIT.  - **Status/version:**
Public beta, `0.x` with breaking minor versions (README Project
Status). Created 2025-05-21 per CSV; latest release `v0.10.3` /
PyPI `0.10.3` seen 2026-12-19 (55 releases per CSV).  - **Repo:**
<https://github.com/NSPC911/rovr> (default branch `master`) -
**Layout:** Miller-column/preview-first TUI, mouse-first by design:
“born out of frustration that TUI apps don’t support the mouse
properly” (README).  - **Claimed size/perf:** No quantified
size/startup claims in README read. “Batteries included” =
built-in preview/archive handling without external tools (README).

## Ideas worth taking

- **Mouse done properly — adopt expectation, implement in
tam-last terms (PH06).** Full mouse navigation/selection/actions
is rovr’s founding grievance and its best lesson: GUI refugees
(Fred’s tester ladder) expect click-to-select, right-click
actions, drag where the terminal supports it. tam-file implements
mouse through `tam_tty` capabilities with keyboard parity — never
mouse-only, never assuming a mouse on `TERM=linux`.  - **Everything
hideable — consider (PH01/PH05).** Textual CSS lets users hide
borders/icons/panels (“disable them… make it look however you
want”, README FAQ). tam-file equivalent: INI theme/layout toggles
(borders, icons, preview pane) that collapse gracefully at 24 rows
and on narrow tiles. The *toggleability* transfers; CSS does not.
- **Built-in preview/archive without external tools — consider
the fallback half (PH04).** rovr handles preview/archives internally
with integrations for popular tools. tam-file inverts the emphasis
(native text/dir/archive-listing in C, externals via `tam_exec`
for the rest) but the lesson stands: the common cases must work with
nothing installed.  - **Config for nearly everything — consider as
checklist.** “Configs for nearly everything” (README) is a useful
enumeration prompt for `tam-file.ini`/`theme.ini` coverage — and
a warning: every knob is a test and a support burden (see avoid).

## Things to avoid

- **Python/Textual runtime — reject.** No Python in Tamlinux repos;
Textual’s weight/startup is wrong for old hardware and the bare
VT. This is the category’s clearest polish-vs-frugality trade.
- **Breaking minor versions as a policy — reject.** tam-file’s
PH01–PH06 semver already promises phase stability; `0.x` churn
(README: “a lot of breaking changes” per minor) is a beta smell,
not a model.  - **CSS theming — reject.** INI via `tam_ini` is
the house style; a CSS engine in a C file manager is scope creep.
- **Mouse-first defaults that strand keyboard users — reject.**
Keyboard-first with full mouse support (research proposal) is the
tam-file order; rovr's inversion is understandable for its author and
wrong for a rescue-grade tool.  - **Unverified breadth — flag.**
README FAQ discloses AI used in parts (especially `functions/cli.py`)
and “to ensure I don’t make mistakes”; treat feature claims as
README-only until run-tested (see Evidence).

## Where to look

- README:
<https://raw.githubusercontent.com/NSPC911/rovr/master/README.md>
(Features, Project Status, FAQ incl. name/mouse/CSS/AI
disclosure, License).  - LICENSE (master): MIT, © 2025
NSPC911. PyPI: <https://pypi.org/project/rovr> (`0.10.3`).  -
`src/rovr/functions/cli.py` linked from README for the AI-use
disclosure scope.

## Evidence

- **Grade: README-only** (plus PyPI/releases API). Inspected 2026-12-19:
raw README (master), LICENSE, PyPI JSON (`version 0.10.3`), releases API
(`v0.10.3`). No source deep-read, nothing run.  - **Gaps:** actual
mouse handling, preview/archive internals, config surface, test
suite, size/perf. README itself flags AI-assisted parts — claims
accordingly downgraded.  - Perf claims: none quantified in sources read.

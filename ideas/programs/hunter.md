# Ideas from hunter

## What it is

- **Maintainer:** `rabite0` (handle only; full name not verified
in sources read).  - **Language:** Rust — README requires a
*nightly* Rust compiler.  - **Licence:** WTFPL v2 (LICENSE on
master: “DO WHAT THE FUCK YOU WANT TO PUBLIC LICENSE, Version
2”).  - **Status/version:** **Dead/inactive.** Latest release
reported `1.3.5` (2020); repo last updated 2022 per CSV/secondary
sources. README still says “NEW: FASTER” from that era.  -
**Repo:** <https://github.com/rabite0/hunter> (default branch `master`)
- **Layout:** Ranger-like Miller columns (preview/backview + main
view), tabs, bookmarks (ranger-import), minibuffer with completion and
filename/selection/tab/directory substitution.  - **Claimed size/perf:**
“Fastest file manager in the galaxy”, “heavily asynchronous
and multi-threaded… all disk IO off the main thread… responsive
even on a slow spinning rust disk” (README). **Project-reported,
unbenchmarked, and stale** — nightly-Rust requirement alone dates it.

## Ideas worth taking

- **All IO off the main thread — adopt principle (PH03).** Hunter’s
central claim (directory/metadata/preview loading async, listings
visibly updating while browsing) is the same non-blocking worker rule
tam-file already adopts for PH03. Its value here is as an early, vocal
statement of the principle for slow disks — tam-file implements it
with `tam_tty poll()` + worker pipes, not Tokio-style tasks.  - **No
built-in file primitives; delegate to CLI tools — consider.** Hunter
“is not a file manager itself”: no built-in delete/rename/move;
it integrates with standard CLI tools via substitution patterns
(`$f`-style) and an auto-completing executable prompt. tam-file should
*not* copy the abdication (PH03 needs safe `tam_fs_tree` mutations with
undo), but the substitution/minibuffer idea — compose `cp`/`mv`/`rm`
visibly before running — is worth considering for the command seam.
- **MIME-type Quick Actions as executables — consider (PH04).**
Customizable actions keyed by MIME type, optionally prompting first
(input passed via environment). Maps to tam-file’s opener/MIME
dispatch (PH02) plus user commands in INI; executables-as-actions
keeps the core small.  - **Subprocess viewer — adopt pattern (PH03
overlay).** Shows output, PIDs and exit codes of started subprocesses,
notifies on new output/completion. tam-file’s task overlay (`w`,
PH03 0.3.1) should show the same trio for background copies and
external previewers, via `tam_exec`.  - **Lazy preview metadata —
adopt (PH02/PH04).** Preview/backview metadata loaded only for visible
files; main view loads fully. Directly relevant to 100k-entry hardening
(PH06) and the incremental scanner (PH02).

## Things to avoid

- **Nightly Rust, GStreamer/libsixel media stack — reject.** tam-file
is pure C17+libtam; video/audio preview via GStreamer is the opposite
of the old-hardware budget.  - **Animation (“slide-up” previews,
built “as a joke”) — reject.** Motion costs rows/CPU on a 24-row
VT and helps no rescue-console use.  - **Emacs-flavoured minibuffer
as the primary model — reject as default.** Shared tam-idol keymap
is the default; a minibuffer may exist (PH05 which-key), but not Emacs
chords by default.  - **Reviving/forking a dead project — reject.**
No commits since ~2022; learn the two async/delegation lessons and
move on. WTFPL also gives no copyleft protection worth having.

## Where to look

- README:
<https://raw.githubusercontent.com/rabite0/hunter/master/README.md>
(intro, subprocess viewer, QuickActions, prerequisites
“Rust-nightly”, configuration `key=value` snippet).  -
LICENSE (master): WTFPL v2 text.  - CSV row `hunter` in
`linux-file-managers-2026-12-19.csv` for release/status secondary notes.

## Evidence

- **Grade: README-only (stale).** Inspected 2026-12-19: raw README
(master), LICENSE. No source read, nothing run.  - **Gaps:** current
activity (none found), release dates from primary source, any benchmark
behind “much faster”. All perf claims are project-reported
c.2020 and unbenchmarked.  - Concise by design: dead project, two
transferable principles.

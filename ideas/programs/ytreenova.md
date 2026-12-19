# Ideas from YtreeNova

## What it is

- **Maintainer:** robkam (Rob Kam per profile/search snippets —
  secondary; the README names only the handle/lineage).
- **Language:** C99 (ncurses). Depends on `libarchive` for archive work.
- **Licence:** GPL-3.0 per CSV and GitHub-side detection seen via search
  this run; a `LICENSE` file at the guessed repo path 404'd, so the
  licence file itself was **not** opened — treat GPL-3.0 as
  secondary-corroborated, unverified at source.
- **Status/version:** Pre-release `1.0.0-beta` (README banner, read
  this run); repo created 2025-10-31, from Werner Bregulla's Ytree
  v2.10 lineage. Self-described AI-assisted systems-engineering
  experiment (human design ownership, AI implementation, repo gates
  in `AUDIT.md`/`TRUST.md`/`PR_GATE.md`) — quality claims are the
  project's own gates, not independently verified.
- **Repo:** https://github.com/robkam/ytreenova
- **Model:** The XTree logger revived: scan/log whole volumes (and
  archives) into memory, then navigate tree+file-list, Showall/Global
  flat views, filter/tag and bulk-operate across thousands of
  directories regardless of location. Multi-volume logging, F8 split
  screen, in-archive copy/move/rename/delete/mkdir where supported,
  inotify auto-refresh, Kitty keyboard protocol to distinguish
  Ctrl-m from Enter with legacy fallback.
- **Size:** No size claim; “feature completeness for power users” is
  the stated goal — the opposite pole from ytree's 125 kB.

## Ideas worth taking

- **Filesystem-as-tagged-set / Showall flat view — consider (PH04).**
  The enduring XTree idea, also in ytree's tagged-only view: once
  results or a selection span folders, a flat, filterable listing of
  *that set* (relative paths, root+query header) is how bulk work gets
  reviewed. Tam-file gets this from delegated search + the frozen
  register (PH03/PH04) without logging whole volumes first.
- **Inotify-style freshness — consider (PH02).** Auto-refreshing a
  changed listing matters once the UI is non-blocking (PH03 workers):
  a directory that changes under the cursor should say so and refresh
  in place, preserving cursor identity. Bounded to the *open*
  directory, never a volume watcher.
- **Kitty-protocol key disambiguation with fallback — consider (PH01).**
  Distinguishing Ctrl-m from Enter (and friends) only where the
  terminal offers it, degrading silently on `TERM=linux`, is the right
  shape for tam-last/tam-file input. Record as a libtam question with a
  legacy fallback contract; do not build a second key dialect around it.
- **Repo-visible QA gates (`AUDIT`/`TRUST`/`PR_GATE`) — consider as
  process.** A small C project publishing its merge gates and safety
  posture is good hygiene tam-file can mirror cheaply (its sanitizer
  harness and tests already exist, PH01). Process idea only; no code.

## Things to avoid

- **Whole-volume logging into memory — reject, decisively.** It is
  background crawling/indexing with a memory bill, decided against for
  tam-file: browse on demand, search by delegation to `fd`/`rg` (PH04),
  bound every job, label partial results. On old laptops this model is
  the failure mode, not a feature.
- **In-archive write operations — reject for now.** Copy/move/rename/
  delete/mkdir *inside* archives via libarchive multiplies the PH03
  safety problem (atomicity, rollback, zip-slip) by a container format.
  Read-only archive browsing (PH04) first; writes need their own plan.
- **GPL-3.0 code reuse — reject by default** (and the licence file was
  not even opened this run). Ideas only, recorded in `UPSTREAM.md` if
  that ever changes.
- **Treating gate/self-review claims as verified quality.** AI-assisted
  authorship with repo gates is described honestly by the project; it
  is still unverified here. Nothing was run, audited or benchmarked.
- **Feature-completeness as a goal.** Multi-volume + split + archive
  writes + global views in a pre-release is scope tam-file's phased
  roadmap (PH01–PH06) exists to avoid.

## Where to look

- [YtreeNova README](https://github.com/robkam/ytreenova) — logger model,
  pre-release banner, AI-assisted methodology, feature list; primary
  source read this run.
- `docs/USAGE.md`, `docs/TRUST.md`, `docs/AUDIT.md` in the repo — open
  before quoting any safety/quality claim; not opened this run.
- The repo's licence file — locate and open it before repeating
  “GPL-3.0” as primary-verified; guessed `LICENSE` path 404'd here.

## Evidence

- **Grade: README-only** (primary `README.md@main` read 2026-12-19; no
  C source read, no linked docs opened, nothing run or built).
- CSV gaps flagged: licence rests on CSV + secondary detection, not an
  opened licence file; maintainer full name secondary; release dates
  beyond the README's beta banner unverified.
- The logger model's costs (scan time, RAM on large volumes) are the
  project's own framing, unmeasured here — and the reason for reject.

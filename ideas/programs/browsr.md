# Ideas from browsr

## What it is

- **Maintainer:** Justin Flannery (juftin), named in the primary `LICENSE`.
- **Language:** Python (Textual TUI; see README install via `uv`/`pipx`).
- **Licence:** MIT — `LICENSE` file read at source this run.
- **Status/version:** Active; CSV records 1.26.0 (Oct 2026) on PyPI. The
  PyPI version was not re-checked in this run.
- **Repo:** https://github.com/juftin/browsr
- **Model:** One explorer, location addressed by URL scheme: local paths,
  GitHub, SSH, S3, GCS and Azure Blob are all browsable through the same
  navigation. Files preview as code, images, Markdown, or navigable data
  tables (JSON/CSV/parquet-style data).
- **Size:** No size claim verified; Python/Textual weight on old hardware
  is the open question, flagged not measured.

## Ideas worth taking

- **URL-scheme-as-location — consider (PH06, later).** A single string
  that names scheme + place (`ssh://…`, a mounted remote, an archive)
  is a clean navigation contract and composes with tam-pane window sets.
  For tam-file the honest near-term form is narrow: local paths and
  `file://` now, archive-as-directory next, and remotes only by delegating
  to a mount or `rclone`-style tool (PH06) — never a built-in cloud stack
  in C17. Record the *grammar*, reject the backend sprawl.
- **Data files as navigable tables — consider (PH04 preview).** Turning
  CSV/JSON into a scrollable, sortable table in the preview pane is a
  genuinely useful preview idea that text dumping misses. Tam-file can
  stage it cheaply: delegated external previewer via `tam_exec` (PH04)
  with a plain-text fallback on `TERM=linux` 24-row panes, bounded and
  cancellable like every other preview job.
- **Optional-extras packaging (`browsr[remote]`, `browsr[data]`) — adopt
  the principle.** Heavy capabilities are opt-in extras, not core weight.
  Tam-file's equivalent is PH04's rule: `fd`/`rg`/`fzf`/`zoxide` are
  delegated if present, with clean text fallbacks when absent. Keep the
  core dependency-free (libtam only) and say what is missing in the UI.
- **Syntax-highlighted / formatted previews — consider, with a ceiling.**
  Highlighting helps code preview, but on a 24-row VT it must degrade to
  plain text without ceremony and never block the event loop (PH04
  cancellation, stale-job discard).

## Things to avoid

- **Do not adopt Python/Textual or any non-C runtime.** Tam-file is pure
  C17 + `libtam` only, and repo scripts are Lua 5.5 — “no Python in
  Tamlinux repositories” applies to borrowed tooling too.
- **Do not build S3/GCS/Azure/GitHub backends.** That is `rclone`/mount
  territory (PH06 at the earliest); reimplementing it in C would be the
  largest possible scope for the least Tamlinux-specific gain.
- **Do not let “supports all filesystems” become a promise.** Each scheme
  browsr adds is a credential, error-handling and offline story; tam-file
  should only address locations it can fail on honestly.

## Where to look

- [browsr README](https://github.com/juftin/browsr) — scheme list, extras,
  preview types; primary source read this run.
- [browsr documentation](https://juftin.github.io/browsr/) — check the
  remote/data extras before quoting any scheme capability.
- [synthesis.md](../synthesis.md) preview rules (PH04) for the bounded,
  cancellable preview contract this would have to fit.

## Evidence

- **Grade: README-only plus licence read** (primary `README.md` and
  `LICENSE` at `juftin/browsr@main` read 2026-12-19; no source read,
  nothing run).
- CSV gaps carried over honestly: platform matrix beyond “Python” and the
  exact 1.26.0 release date were not re-verified against PyPI this run.
- Unverified: startup weight and behaviour over SSH on a slow link; both
  matter for old laptops and neither is claimed here.

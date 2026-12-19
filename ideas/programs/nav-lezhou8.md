# Ideas from nav (lezhou8)

## What it is

- **Maintainer:** lezhou8 (handle only; `LICENSE` copyright reads
  “2023 lezhou8”).
- **Language:** Go, on Bubble Tea / bubbles / lipgloss, with `sahilm/fuzzy`
  for filtering and `atotto/clipboard` for the clipboard.
- **Licence:** MIT — `LICENSE` file read at source this run. (The CSV
  said “Unverified”; that gap is now closed by direct inspection.)
- **Status/version:** Unverified. The README gives `go install …@latest`
  and no version; no release page was checked this run. Treat activity
  as unknown, not dormant or active.
- **Repo:** https://github.com/lezhou8/nav (module path via pkg.go.dev in
  the CSV; the GitHub repo itself was read this run, branch `master`).
- **Model:** Deliberately minimal navigator. Fuzzy filter, vi keys,
  copy/cut/paste — and an explicit refusal list: no delete, no preview,
  no CLI emulation, because “these operations are better left for the
  user's existing command-line.” Selections exit via an environment
  variable and the clipboard; a shell function `cd`s on exit.
- **Size:** Go/Bubble Tea weight; unmeasured here, and not wanted (below).

## Ideas worth taking

- **Refusal as design — adopt as a principle (PH02–PH04).** nav-lezhou8
  states what it will not do and *why* (the shell does it better), then
  makes the handoff excellent. Tam-file should keep an equally explicit
  refusal list next to its decided rules: no background indexing/crawling,
  no built-in search engine (delegate to `fd`/`rg`/`fzf`, PH04), no
  shell emulator. A written refusal is a feature users can rely on.
- **Selection export on exit (`$N` + clipboard) — consider (PH05).**
  “Select here, consume in the shell” (`echo $N | xargs cat`) is the
  same seam as `--chooser-file` (PH05), extended to arbitrary commands.
  Tam-file's version must be safer than nav's: session-only register,
  quoted paths, full review before any command runs (synthesis.md
  collect-review rule, PH03), and never a cache file another instance
  can scribble in — nav's `~/.cache/nav/.nav_d`/`.nav_env` files are the
  anti-pattern to improve on, not copy.
- **Copy/cut/paste allowed only where the shell route is inconvenient —
  consider (PH03).** The boundary is argued, not arbitrary: operations
  that are miserable via the handoff (moving a yanked set) stay built-in,
  everything else delegates. Tam-file's PH03 clipboard (Ctrl+C/X/V) plus
  delegated search already draws nearly this line; keep arguing it line
  by line rather than by habit.
- **vi keys as *a* keymap, `hjkl` + `g/G`/`~`/`.` — consider.** Every
  binding here already exists in tam-file's 0.2.2 set or the shared
  tam-idol keymap. The lesson is minimalism of the *set*: if a binding
  needs a paragraph to justify, it goes in the user keymap (PH05), not
  the built-in one.

## Things to avoid

- **Do not adopt Go/Bubble Tea/lipgloss or any festive terminal stack.**
  Pure C17 + `libtam` only, 24-row `TERM=linux` first-class.
- **Do not copy the cache-file handoff.** Writing cwd/selection to
  predictable paths under `XDG_CACHE_HOME` races between instances and
  leaks private filenames; use the `--cwd-file`/`--chooser-file`
  contracts (PH02/PH05) with per-invocation files.
- **Do not mistake “no delete/preview” for tam-file's scope.** Tam-file
  *is* a manager (PH03 operations, PH04 previews are decided); nav's
  refusals fit a navigator. Borrow the explicitness, not the list.
- **Clipboard-on-exit without review — reject.** Dumping a selection to
  the system clipboard silently is exactly the invisible side-effect
  synthesis.md warns against; selections stay visible until consumed.

## Where to look

- [nav README](https://github.com/lezhou8/nav) — minimalism section,
  key table, `cd`-on-exit snippet; primary source read this run.
- `LICENSE` (MIT, ©2023 lezhou8) — verified this run.
- [synthesis.md](../synthesis.md) “Collect” steps (PH03) for the
  reviewed, frozen-register version of nav's export idea.

## Evidence

- **Grade: README-plus-licence read** (primary `README.md` and
  `LICENSE` at `lezhou8/nav@master` read 2026-12-19; no Go source read,
  nothing run).
- CSV gaps: licence was unverified in the CSV — now primary-verified
  MIT. Status/version and platform matrix remain unverified this run;
  pkg.go.dev was opened but its useful content is the module path only.
- No performance, weight or maintenance claim is made or relied on.

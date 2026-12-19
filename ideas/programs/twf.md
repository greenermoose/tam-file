# Ideas from twf

## What it is

- **Maintainer:** Willem Van Lint (wvanlint).
- **Language:** Go.
- **Licence:** Not stated. No `LICENSE` file exists at the guessed
  paths (`LICENSE` 404 this run), and LinuxLinks (search snippet this
  run) says the project states no licence. **This blocks code reuse
  entirely** — ideas only, and even those must be re-derived, not lifted.
- **Status/version:** Dormant per CSV (updated Dec 2021 per index);
  that date was not re-verified against the repo this run.
- **Repo:** https://github.com/wvanlint/twf
- **Model:** “Tree View Find”: a standalone, fzf-inspired tree explorer
  for vim, the shell, or any program. It prints the selected path to
  stdout on exit. `/` invokes an external program (`fzf` by default) to
  find a file and highlight it in the tree. Optional inline display
  (`--height=0.5`) for embedding in a shell prompt.
- **Size:** Unclaimed and unmeasured; Go binary, moot for tam-file (below).

## Ideas worth taking

- **Stdout-picker contract — adopt (PH05).** `cat $(twf)`, `vim $(twf)`:
  the selected path goes to stdout and every program can consume it.
  This is `--chooser-file`'s twin (PH05) with the file replaced by
  stdout, and it is the simplest possible picker interface. Tam-file
  should document both forms in PH05: file for portals/scripts, stdout
  for shell substitution — one selection model behind both.
- **Find-in-tree via an external finder — adopt (PH04).** twf's `/`
  does not fuzzy-search itself; it calls `fzf` and highlights the winner
  in the tree. That is exactly tam-file's delegation rule (PH04:
  `fd`/`rg`/`fzf`/`zoxide`, text fallbacks when absent) arrived at a
  decade early, in Go. Validate the pattern, keep the C17 implementation.
- **Reveal a given path (`twf path/to/file` highlights it) — consider
  (PH04).** Opening the navigator already focused on a specific file is
  the “reveal in folder” half of synthesis.md's results trial: Back
  returns to the same path, scroll and query. Cheap once revealing is
  a first-class operation; essential for search results to be useful.
- **Inline height mode — reject for tam-file, note for tam-last.**
  A half-height tree inside a prompt line is a shell-widget idea;
  tam-file is a full-screen 24-row program. If tam-clam/tam-last ever
  wants an inline picker, twf is the reference — via the PH05 chooser
  contract, not a new mode here.
- **Configurable preview command + bindable keys — adopt the seam (PH04/
  PH05).** Both already exist in tam-file's plan as delegated previewers
  via `tam_exec` and the shared `keymap.ini`. twf confirms the seam
  shape: preview is a user command with timeouts, bindings are data.

## Things to avoid

- **Any code reuse — reject outright while unlicensed.** No licence file,
  no copying, however small the snippet. Ideas must be reimplemented
  from the contract, which PH04/PH05 already specify.
- **Do not adopt Go, the `termbox`-era TUI, or twf's flag-grammar config.**
  Tam-file config is INI; keybindings come from the one shared keymap.
- **Do not resurrect a dormant picker as a dependency.** twf is a
  reference for contracts (stdout, reveal, delegate-the-find), not a
  component to ship or pin.

## Where to look

- [twf README](https://github.com/wvanlint/twf) — stdout contract,
  keybindings, flags, vim/zsh integrations; primary source read this run.
- Absence of a licence file — verify at the repo root before ever
  revisiting reuse; LinuxLinks' “not stated” is secondary corroboration.
- [synthesis.md](../synthesis.md) PH04/PH05 entries for the delegation
  and chooser contracts these ideas feed.

## Evidence

- **Grade: README-only** (primary `README.md@master` read 2026-12-19;
  no source read, nothing run).
- Licence gap is the headline: CSV said “Not stated” (partial — absence
  not confirmed in repo); this run confirms no `LICENSE` at the fetched
  path and a secondary source agrees. Say “no licence found”, not a name.
- Unverified: dormancy dates, Go toolchain weight, and whether the
  external-finder protocol still matches current `fzf` behaviour.

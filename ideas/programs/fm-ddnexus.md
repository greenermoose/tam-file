# Ideas from fm (ddnexus)

## What it is

- **Maintainer:** Domizio Demichelis (ddnexus).
- **Language:** Zsh (the manager runs inside zsh; launchers exist for
  other shells). `fzf` is the TUI engine; `ripgrep` is required.
- **Licence:** GPL-3.0 — `LICENSE.txt` in the repo (GPL-3 text seen via
  search snippet this run; the file itself was not opened in full).
  GitHub licence detection reports NOASSERTION per CSV.
- **Status/version:** Not archived; README copyright runs through 2026
  (CSV). No version number taken from the README this run.
- **Repo:** https://github.com/ddnexus/fm (default branch `master`, not
  `main` — the `main` raw README 404s; verified by fetching `master`).
- **Model:** Shell-native manager: `fzf` does the interactive listing,
  `rg` the content search, optional `eza`/`fd`/`bat` enrich it. A zsh
  widget inserts chosen paths into the command being typed; custom tools
  are added through `FM__*` variables in `.zshrc`.
- **Size:** A shell script's size story, not a binary's; startup depends
  on zsh + fzf + rg already being warm. Unmeasured here.

## Ideas worth taking

- **Delegate the TUI/search engine to `fzf` + `rg` — adopt (PH04).**
  fm is the clearest proof in this category that a file manager can be
  a thin, honest layer over tools tam-file already plans to delegate to
  (PH04: `fd`/`rg`/`fzf`/`zoxide`). Tam-file keeps its own C17/libtam UI
  for the 24-row VT, but the *search and fuzzy-find labour* belongs to
  those tools, with text fallbacks when they are absent.
- **Path-picker widget while typing a command — consider (PH05).**
  Inserting a chosen path into the shell line being composed (`zle`
  widget in fm) is the picker seam facing the *typist*, distinct from
  `--chooser-file` (PH05) which faces other programs. Worth a tam-clam
  conversation: tam-last invoking tam-file as a filter, result spliced
  into the command line. Needs quoting discipline tam-file owns.
- **Filterable menu as the single help/feature surface — consider.**
  `ctrl-space` opens an unobtrusive, filterable menu that is also the
  documentation. Tam-file's equivalent is the which-key overlay (PH05)
  plus `?` help: one searchable surface for bindings, none of fm's
  zsh-variable sprawl. Filter-as-you-type must stay non-blocking.
- **Favorites/history jump palette — adopt the idea (PH02/PH04).**
  Quick access to favorites and recent directories is the cheap half of
  frecency; pair it with `zoxide` delegation (PH04) rather than a
  private history file. On a 24-row screen this is a jump list, not a pane.
- **Custom tools via environment/`FM__*` variables — adopt the seam,
  reject the spelling.** Let users add menu tools that receive the
  current selection (PH04 external-command plugins), but configure them
  in tam-file's INI (`tam-file.ini`/`keymap.ini`), not shell variables
  only zsh users can reach.

## Things to avoid

- **Do not reimplement fm in zsh, and do not require zsh.** Tam-file is
  pure C17 + `libtam`, usable on a bare `TERM=linux` VT where the user's
  shell may be anything from tam-clam to `sh`. Shells are clients of the
  `--cwd-file`/chooser contracts (PH02/PH05), never the host.
- **Do not copy the GPL-3.0 code.** Ideas and contracts only; anything
  borrowed at code level needs the licence recorded in `UPSTREAM.md`.
- **Do not inherit the optional-tool cliff.** fm's best experience wants
  `eza` + Nerd Font icons + `bat` + `fd`; tam-file must be complete with
  none of them installed, icons never load-bearing (PH04 fallbacks).
- **Automatic sudo prompting inside the manager — reject.** Privilege
  steps in Tamlinux are one-at-a-time, approved, with a rollback point;
  a manager that escalates inline normalises exactly what we avoid.

## Where to look

- [fm README](https://github.com/ddnexus/fm) — prerequisites, widget,
  `FM__*` config, launchers; primary source read this run (`master`).
- `LICENSE.txt` in the repo — open it in full before any reuse.
- [synthesis.md](../synthesis.md) shell-seam discussion for the
  tam-clam `--cwd-file`/chooser contracts (PH02/PH05).

## Evidence

- **Grade: README-only** (primary `README.md@master` read 2026-12-19;
  no source files read, nothing run, no zsh session attempted).
- Licence: GPL-3.0 rests on the `LICENSE.txt` snippet seen via search
  this run plus the CSV note (GitHub NOASSERTION) — flagged secondary
  until the file is opened directly.
- Gaps: current version, `fm compile` startup benefit, and widget
  behaviour under non-zsh shells are all unverified here.

# Ideas from broot

## What it is

- **Maintainer:** Denys Séguret (Canop / dystroy).
- **Language:** Rust.
- **Licence:** MIT (badge and `LICENSE` link in the primary README).
- **Status/version:** Active; CSV records v1.63.0 (2026-12-12). That exact
  version was not re-checked against a release page in this run.
- **Repo:** https://github.com/Canop/broot
- **Model:** Navigation-first trimmed tree. The tree is pruned to fit one
  screen, with `unlisted` counts where entries are hidden, rather than
  paginating a huge `tree`-style dump.
- **Size:** No binary/source size claimed here; Rust binary weight on old
  hardware is unmeasured in this run (claim flagged, not benchmarked).

## Ideas worth taking

- **Trimmed tree with unlisted counts — adopt.** This is the category's
  strongest layout idea for `TERM=linux` at 24 rows: show the relevant
  branches, collapse the tail, and say `+N unlisted` instead of scrolling
  or truncating silently. It fits a tam-file tree/results view (PH04/PH06)
  without background crawling: pruning is a display decision over entries
  already read, computed off the UI loop (PH03 worker model).
- **Hierarchy-preserving fuzzy/regex/content search — consider.** Broot
  keeps matches in tree context instead of flattening to a hit list.
  Tam-file should keep this as a *view* rule for PH04 results: reveal the
  hit in its folder, preserve the original listing for Back, and show
  relative paths — but delegate the search itself to `fd`/`rg`/`fzf`
  (PH04) rather than rebuilding a Rust-style engine in C17.
- **Interruptible, non-blocking search — adopt.** “Any keystroke interrupts
  the current search” matches tam-file's decided non-blocking rule and
  the stale-job discard already planned for previews (PH04). Spell it out
  as a contract: new input cancels/supersedes the in-flight job, late
  replies are dropped, partial results are labelled.
- **`.gitignore`/hidden toggles with visible counts — consider.** Broot
  toggles gitignored and hidden files and replaces the hidden tail with
  counts. For tam-file, adopt the *feedback*, not a reimplementation of
  ignore matching: respect `.gitignore` via the delegated tools (PH04),
  keep the toggles in the shared keymap/INI, and always show what is hidden.
- **Verbs and a staging area — consider (PH03).** Short verb prefixes for
  actions on the focused path, plus staging several paths before acting,
  anticipate synthesis.md's “collect, then review” flow. Tam-file's
  equivalent is the frozen register + Review row in PH03; verbs belong in
  `keymap.ini`, never as a second built-in keybinding dialect.
- **Shell `cd` integration (`alt-enter`, shell functions) — adopt (PH02).**
  Already tam-file's `--cwd-file` direction (PH02/PH05 chooser contract).
  Keep one contract: print/ write the chosen path, let the shell own cwd.
- **Kitty-graphics preview / whale-spotting sizes — reject for now.**
  Graphics preview depends on what tam-last speaks on `TERM=linux`; disk
  usage by recursive sizing is a crawl tam-file has decided against.
  Text-first preview with delegated `rg`/`fd` metadata (PH04) covers the
  need without either cost.

## Things to avoid

- **Do not copy broot's search combinators wholesale.** Its pattern language
  (`/regex`, `c/content`, `!`, `&`, `|`) is powerful but is a second query
  dialect to learn, test, and keep compatible. Tam-file gets more from one
  small filter grammar shared with its CLI face (see FileView) than from
  importing broot's.
- **Do not adopt the Rust stack, panels, or verb config format.** Pure
  C17 + `libtam` only; config is INI (`tam-file.ini`, `keymap.ini`).
- **Do not treat speed claims as evidence.** They are project-reported and
  unbenchmarked here; any PH04 trial must run on the old hardware.

## Where to look

- [broot README](https://github.com/Canop/broot) — trimmed tree, toggles,
  search prefixes, verbs; primary source read this run.
- [broot documentation](https://dystroy.org/broot/) — navigation, input
  patterns, panels, preview; check before acting on any search idea.
- Synthesis “inspect several hits” trial in
  [synthesis.md](../synthesis.md) for how preserved hierarchy maps to PH04.

## Evidence

- **Grade: README-only** (primary README read 2026-12-19; no source read,
  nothing run). Docs site and CHANGELOG were not re-opened this run.
- CSV licence/status (MIT, v1.63.0) rest on the README badge for MIT and
  on the CSV for the version; the version/date are unverified here.
- Gaps: binary weight, startup cost, and Kitty-preview behaviour in
  tam-last are all unmeasured. Treat every performance claim as a claim.

# Ideas from tere

## What it is

- **Maintainer:** mgunyho (handle; no real name established in the
  primary sources read — the CSV flags this too).
- **Language:** Rust.
- **Licence:** EUPL-1.2 — `LICENSE` file read at source this run
  (European Union Public Licence v1.2). A copyleft licence: fine to use
  the program, careful about borrowing code into tam-file.
- **Status/version:** Quiet but alive per CSV (v1.6.0 Sep 2024, code
  pushed 2026) — the push/release dates were not re-verified this run.
- **Repo:** https://github.com/mgunyho/tere (now `mgunyho/tere-rs`;
  README linked from `master` on the redirected repo, read this run).
- **Model:** Single-purpose folder navigator: type-to-filter as you
  type, print the chosen path on exit, shell function `cd`s there.
  Explicitly *not* a file manager — cannot create, rename or delete —
  and by default searches folders only. GUI type-ahead is the stated
  inspiration.
- **Size:** No size claim made or verified; a Rust binary, weight
  unmeasured here.

## Ideas worth taking

- **Type-to-filter-then-print-path as a primitive — adopt (PH02/PH05).**
  tere is the purest statement of the contract tam-file already chose:
  `--cwd-file` (PH02) and `--chooser-file` (PH05) are this primitive
  grown up. The refinement worth stealing is *folders-only filtering*
  as a mode — when the job is “take me to a directory,” files are noise.
  Tam-file can offer the same restraint inside its `/` find (PH02)
  without a second program.
- **Scope refusal, stated plainly — adopt as documentation practice.**
  “Not a file manager” in the first screenful tells users exactly where
  to go for the rest. Tam-file's README/roadmap should keep the same
  honesty about what it delegates (PH04) and refuses (no crawling).
- **Honest neighbour mapping — consider.** tere's README maps adjacent
  tools without disparagement. Cheap practice, good hygiene for a small
  project; tam-file's `UPSTREAM.md` and ideas/ already lean this way.
- **Shell snippets for six shells — consider (PH05 docs).** tere ships
  the `cd`-on-exit function for bash/zsh/fish/xonsh/nushell/PowerShell.
  Tam-file's seam is tam-clam first, but publishing the bash/zsh/fish
  forms (PH05) costs a README block and removes the top support question
  for portable use. Each snippet must stay three lines and auditable.

## Things to avoid

- **Do not copy tere code.** EUPL-1.2 copyleft vs tam-file's own terms:
  ideas and contracts only, unless Fred decides otherwise and it is
  recorded in `UPSTREAM.md`/`COPYRIGHT`.
- **Do not shrink tam-file into tere.** Narrowness is tere's virtue and
  its ceiling; tam-file is the decided manager (PH03 operations) that
  *contains* a navigator, not a navigator with delusions.
- **Do not add a folders-only *binary* beside tam-file.** A mode or a
  filter flag inside the one program (shared keymap, INI) beats a
  second tiny tool to install, document and keep in sync.
- **Rust/any non-C17 runtime — reject** for tam-file itself, as everywhere.

## Where to look

- [tere README](https://github.com/mgunyho/tere) — model, refusal,
  per-shell `cd` snippets; primary source read this run.
- `LICENSE` (EUPL-1.2) at `mgunyho/tere@master` — read this run; check
  EUPL terms before any code-level reuse is even proposed.
- [synthesis.md](../synthesis.md) shell-seam section (PH02/PH05).

## Evidence

- **Grade: README-plus-licence read** (primary `README.md` and
  `LICENSE` read 2026-12-19; no Rust source read, nothing run).
- CSV carry-overs flagged: maintainer real name unestablished; v1.6.0 /
  2026-push dates rest on the CSV, not re-checked against releases.
- Unverified: filtering cost on huge trees and behaviour deep in
  unreadable directories — both would need a trial (PH06 hardening
  fixtures) before any claim is repeated.

# Ideas from walk

## What it is

- **Maintainer:** Anton Medvedev (antonmedv).
- **Language:** Go.
- **Licence:** MIT — `LICENSE` file read at source this run
  (©2021 Anton Medvedev).
- **Status/version:** Active/maintenance per CSV; latest release date
  was not verified here (CSV itself flags this as partial).
- **Repo:** https://github.com/antonmedv/walk
- **Model:** Minimal `cd`+`ls` replacement invoked as `lk`: hjkl/arrows,
  `esc` exits with cd, `ctrl+c` exits without. Fuzzy search on `/`,
  Space toggles preview, `dd` deletes with `u` undo, `y`/`p` yank/paste
  one path, `.` toggles hidden files. Deliberately no copy/move/rename
  beyond yank-paste. Config is environment variables (`WALK_EDITOR`,
  `WALK_OPEN_WITH`, `WALK_REMOVE_CMD`, colours, a status-bar program).
- **Size:** Unclaimed; Go binary weight unmeasured, moot for tam-file.

## Ideas worth taking

- **Exit-with-cd vs exit-without, both first-class — adopt (PH02).**
  `esc` (cd) vs `ctrl+c` (stay) makes the seam a *choice at exit*, not a
  mode the user must remember. Tam-file's `--cwd-file` (PH02) should
  preserve this: quitting normally offers/does the cd, an explicit
  abort writes nothing. Document it in help; test both paths.
- **Scope discipline: navigate, preview, open, one delete-with-undo —
  consider as a scope review (PH02/PH03).** walk shows how far a tiny
  surface gets: the missing copy/move/rename is a statement. Tam-file
  is decidedly bigger (PH03 clipboard, trash PH05), but walk is the
  right checklist for “what would we cut if 0.2.x had to ship smaller?”
  Keep the list; don't cut decided features on its authority.
- **Per-extension openers + configurable remove command — adopt the
  seam (PH02/PH03).** `WALK_OPEN_WITH="txt:less -N;go:vim"` and
  `WALK_REMOVE_CMD=trash` are exactly PH02's `tam_exec` opener rules and
  PH05's trash redirect, expressed as data. Tam-file spells them in INI,
  with the same semantics: user text, visible command, no hidden magic.
- **Delete with immediate undo — consider (PH03/PH05).** `dd` then `u`
  is the smallest useful undo. Tam-file's PH03 task model plus PH05
  trash can offer the same gesture honestly: delete goes to trash (or a
  held register), `u` restores, with `tam_fs_tree` safety underneath
  (no symlink following, no cross-filesystem surprise). The gesture is
  worth adopting; the semantics must be PH03's, not walk's plain `rm`.
- **Preview toggle on Space — note the conflict.** walk uses Space for
  preview; tam-file reserves Space for selection (PH03, synthesis.md).
  Recorded here so nobody “fixes” it later by imitation: shared keymap
  wins, walk's mnemonic loses.

## Things to avoid

- **Environment-variable configuration sprawl — reject the mechanism.**
  Five `WALK_*` vars is un-discoverable and un-auditable; tam-file uses
  INI (`tam-file.ini`, `keymap.ini`, `theme.ini`) with `?` help.
- **Image preview “no additional setup required” — reject on
  `TERM=linux`.** Whatever protocol that needs, a 24-row VT gets text.
  PH04: optional image preview via `tam_exec` with text fallback.
- **Plain-delete without trash/review — reject.** PH03/PH05 safety
  (review, frozen register, trash with restore) is decided; walk's
  `dd`+`u` is the gesture, not the semantics.
- **Nerd Font icons as a flag — reject as a feature.** Opt-in decoration
  that must vanish entirely without the font; names never need icons.

## Where to look

- [walk README](https://github.com/antonmedv/walk) — keys, env config,
  `lk` shell functions; primary source read this run (`master`).
- `LICENSE` (MIT) at `antonmedv/walk@master` — read this run.
- [synthesis.md](../synthesis.md) PH02/PH03 rules (Space=select, frozen
  register, review-before-paste) that bound the borrowings above.

## Evidence

- **Grade: README-plus-licence read** (primary `README.md` and
  `LICENSE` at `antonmedv/walk@master` read 2026-12-19; no Go source
  read, nothing run).
- CSV gaps carried honestly: latest release/version unverified here;
  platform/install details beyond the README are secondary.
- Unverified: undo scope (one level? session?), yank-paste across
  filesystems, and preview cost on a VT — none relied on above.

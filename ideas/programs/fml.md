# Ideas from fml

## What it is

- **Maintainer:** `wick3dr0se` (handle only). **Language:** Bash
  v5+ (README says “heavy bashisms not intended for portability”;
  repo description says Bash v4.2+ — the discrepancy is noted, not
  resolved). **Licence:** GPL-3.0 (GitHub API `spdx_id`, checked
  2026-12-19). **Status:** small project created 2022; last push
  2024-02-03 (GitHub API).
- **Repo:** <https://github.com/wick3dr0se/fml>
- **Layout:** single Bash script, raw VT100 ANSI (no terminfo, no
  external dependencies claimed), colon command execution,
  in-TUI viewing then `$EDITOR` handoff.
- **Size:** no size/RAM claim; a single script whose cost is
  Bash startup plus per-keypress work, unmeasured here.
- **Grade for tam-file: D — reject as implementation; keep only
  the readable-single-script lesson and the colon-command shape.**
  Dormant, GPL-3.0, Bash-only: nothing here can be built on.

## Ideas worth taking

- **Raw-VT100 output with no terminfo — consider (PH01).**
  fml writes VT100 escapes directly, the same floor dfm targets.
  For tam-file this is already libtam's problem (`tam_tty`), but
  fml is a useful reminder in review: any tam-file assumption
  beyond VT100 (colours, alternate screen, mouse) needs an
  explicit fallback path for `TERM=linux`. No code transfer —
  the rendering discipline only.
- **Single-character destructive verb made visible — consider
  as a warning (PH03).** fml binds `-` to delete in a five-key
  interface (`.`, `/`, `:`, `>`, `-`). Readable, yes; safe, no.
  Tam-file's PH03 delete path (trash by default, PH05; permanent
  delete only behind review) must never collapse to one-key
  permanent removal. fml is the exhibit for why the delete verb
  needs a review screen showing full paths.
- **View in TUI, edit in `$EDITOR` — adopt (already planned).**
  fml's “in-TUI viewing then `$EDITOR` handoff” matches PH04
  (text previews in tam-file, editing handed to `tam-edit` at
  PH06). Nothing new to build; confirms the boundary.

## Things to avoid

- **Bash TUI implementation — reject.** Per-keypress forks, raw
  terminal parsing in shell, quoting hazards, and no place for
  `tam_fs_tree` safety semantics. Tam-file is C17+libtam (PH01).
- **“No external dependencies” as a virtue claim — reject.**
  Zero dependencies bought with shell-quoting risk and
  unportable Bash (README admits heavy bashisms) is not
  frugality; tam-file's frugality is small C with testable
  primitives.
- **GPL-3.0, dormant since 2024 — reject as a base.** Ideas only,
  reimplemented fresh if ever used.
- **Vim-style HJKL/HJKL-caps movement as ideologically loaded —
  reject as default.** Tam-file defaults come from `tam-idol`;
  movement keys follow that map (PH02 already builds arrows +
  h/j/k/l + gg/G per the shared map), not fml's.

## Where to look

- README (controls, VT100 claim, install):
  `raw.githubusercontent.com/wick3dr0se/fml/master/README.md`
- <https://github.com/wick3dr0se/fml>

## Evidence

- **README-only**, 2026-12-19: README read; licence and last-push
  date via GitHub API (`GPL-3.0`, `pushed_at` 2024-02-03).
- Gaps: script source not read this run (README is 1,410 bytes,
  mostly badges), no run. “No external dependencies” is a README
  claim; the Bash version floor disagrees between README (v5+)
  and repo description (v4.2+).

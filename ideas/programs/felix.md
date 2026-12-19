# Ideas from felix

## What it is

- **Maintainer:** Kyohei Uto. **Language:** Rust. **Licence:** MIT
  (GitHub API `spdx_id`, checked 2026-12-19). **Status:** v2.16.1
  (2025-04-13) per README release notes; maintenance pace.
- **Repo:** <https://github.com/kyoheiu/felix>; docs
  <https://kyoheiu.dev/felix>
- **Layout:** single list with a toggleable split preview; vim-like
  normal/visual modes, named registers, undo/redo.
- **Size:** no binary/RAM claim in the README sections read; Rust
  static-binary weight on old hardware is unmeasured here.
- **Grade for tam-file: B — registers, visual-range and undo
  semantics are worth taking; Rust, YAML and vim-mode defaults are
  not.** A compact single-list model suits 24-row terminals.

## Ideas worth taking

- **Named registers as the copy/cut source — consider (PH03).**
  felix has register zero plus `"ayy`/`"ay`/`"ap` append/put forms:
  yank now, put later, append to a named set deliberately. This
  sharpens tam-file's planned cross-directory yank/cut registers
  (PH03, 0.3.0) and the synthesis rule "never append implicitly":
  replace vs append should be two visible actions, exactly as
  nnn's collect-across-folders idea needs. One unnamed register
  plus named registers only if Fred's trial shows the need.
- **Linewise visual range with explicit yank/delete verbs —
  consider (PH03).** `V` selects a range; `y`/`d` act on the range
  as a set. Tam-file plans Space toggle, visual range, select-all
  and invert (0.3.0); felix confirms range-then-verb reads well
  and that select-all/invert must scope to *visible* entries only.
- **Undo of put/delete/rename — consider (PH03).** felix's `u`
  undoes put/delete/rename. Tam-file's PH03 already requires
  rollback on partial failure and trash instead of delete (PH05);
  a bounded "undo last completed operation" (trash the duplicate
  on copy-undo, restore on delete-undo, never undo an overwrite)
  is the honest scope. Full undo history is out of scope.
- **Bulk rename in the editor, `c` on a visual selection —
  adopt (PH04).** Already planned (0.4.3: open selection in
  `tam-edit`, validate collisions/cycles, apply atomically);
  felix confirms editor-rename of the *marked set* (not just the
  directory) is the useful form.
- **Toggleable split preview — consider (PH01/PH04).** Same
  lesson as cfiles: preview that can yield the full width on a
  narrow VT, with chafa/bat as external renderers only. Tam-file
  equivalents are PH04 external previewers with text fallback.
- **Exit-to-last-directory (ZZ/ZQ family) — adopt (PH02).**
  Shell cd-on-exit is planned as `--cwd-file` (0.2.3); felix's
  variant confirms users expect a quit-that-carries-directory
  binding, distinct from plain quit.

## Things to avoid

- **Vim modal defaults, including `"a` register prefixes and
  `V` visual mode as built-ins — reject.** Tam-file's built-in
  map is the shared `tam-idol` keymap; vim chords may be supplied
  by a user `keymap.ini` in PH05 (0.5.3), never as a mode switch.
  Borrow the register *semantics*, bind them in tam-idol style.
- **Rust implementation — reject.** Tam-file is pure C17 on
  libtam; no Rust toolchain, no crates. Ideas transfer, code does
  not (MIT would allow copying; the stack rule forbids it).
- **YAML config — reject.** Tam-file config is INI via `tam_ini`
  (PH01). felix's broken-YAML-falls-back-to-defaults behaviour is
  worth copying as a *rule* (bad config never bricks startup),
  not the format.
- **Hard external preview deps — reject as required deps.**
  chafa ≥1.10 and `bat` are optional renderers in PH04 terms,
  never requirements for listing or text preview.

## Where to look

- README (key manual, registers, undo, config, release notes):
  `raw.githubusercontent.com/kyoheiu/felix/master/README.md`
- Default `config.yaml` in the repo root, named by the README.
- <https://github.com/kyoheiu/felix>, <https://kyoheiu.dev/felix>

## Evidence

- **README-only**, 2026-12-19: README read in full (key manual and
  configuration sections); licence/status via GitHub API.
- Gaps: docs site sections beyond the README not opened, no
  source read, no build/run. Register/undo behaviour is as
  documented, not observed.

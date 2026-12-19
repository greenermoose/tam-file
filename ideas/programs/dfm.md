# Ideas from dfm

## What it is

- **Maintainer:** Dylan Araps. **Language:** C99. **Licence:** MIT
  (survey CSV; README build section read this run). **Status:**
  v0.99.0 reported Feb 2026; treat as active but young.
- **Repo:** <https://github.com/dylanaraps/dfm>
- **Layout:** single column, hand-written TUI (no terminfo), vim-like
  keys, multi-entry marking, incremental search, picker mode.
- **Size — project-reported, unverified:** README claims ~90KiB
  (`CONFIG_SMALL`), ~40KiB (`CONFIG_TINY`, clang), ~150KiB static,
  ~1.5MiB static footprint, no dynamic allocation. Author-machine
  figures; not benchmarked here, not a tam-file promise.
- **Grade for tam-file: A — strongest small-C reference here.**
  Rendering/idle discipline transfers; config/coreutils do not.

## Ideas worth taking

- **Does nothing unless a key is pressed — adopt (PH01).** dfm's
  idle-zero loop (block on input, no polling, no timers) is the
  right default for old hardware and battery. Tam-file's `tam_tty`
  loop should likewise do no periodic redraw or directory re-stat
  when idle; filesystem change notification, if added, must be
  event-driven (inotify) rather than polling, and must be able to
  be off entirely on VT.
- **Low-bandwidth partial rendering — adopt (PH01).** dfm renders
  only changed cells/lines with hand-written VT100 sequences.
  Tam-file on `TERM=linux` at 24 rows benefits identically: diff
  the frame, emit only changed lines, never assume alternate
  screen (dfm's `DFM_CLEAR_EDIT` note for terminals without XTerm
  alt-screen is the same caution). This is a rendering rule, not
  a library choice: libtam still owns output, tam-file owns the
  diffing discipline.
- **Truncation made visible — adopt (PH02).** When a directory
  exceeds dfm's storage, the statusline sort indicator becomes
  `[T]`, sorting disables, and the line turns red: the user is
  told the listing is incomplete instead of silently seeing a
  prefix. Tam-file's incremental scanner (PH02) needs the same
  honesty: a "still loading / truncated" marker in the status row
  beats a plausible-looking partial list, especially before a
  select-all.
- **Bounded marks materialised in chunks — consider (PH03).**
  dfm's design note explains marks as virtual same-directory
  entries, materialised only when a command needs `argv`, chunked
  when they do not fit. The transferable part is the accounting:
  a cross-directory register must have a stated bound and a
  chunking story before PH03 freezes the selection model, not a
  surprise `E2BIG` at paste time. Tam-file's answer can be disk-
  backed or capped-with-warning; it cannot be unbounded-by-accident.
- **Picker mode and cd-on-exit as stdout contracts — adopt
  (PH02/PH05).** `-p` prints the selected path and exits;
  `Q` prints the absolute cwd for `cd "$(dfm)"`. These are exactly
  tam-file's planned `--cwd-file` (PH02, 0.2.3) and
  `--chooser-file` (PH05, 0.5.2); dfm confirms stdout-path is the
  simplest contract that works in any shell, no wrapper function
  required. Prefer a file/stdout contract over shell functions.
- **Optional modern sequences, VT100 floor — adopt (PH01).**
  Bracketed paste, alt-screen and synchronised updates are
  optional enhancements over a VT100 base, with an explicit
  opt-out. That layering matches `TERM=linux` first, fancy
  Wayland terminal second.

## Things to avoid

- **Coreutils file operations — reject (PH03).** dfm shells out to
  `cp`/`rm`/`mkdir` and its own design note calls the TOCTOU and
  error-handling pain "massive". Tam-file mutations go through
  `tam_fs_tree` (reflink where supported, never follow symlinks,
  atomic writes, rollback on partial failure). Do not import the
  shortcut dfm itself regrets.
- **Compile-time config via a custom preprocessor — reject.**
  dfm configures through `./configure -D` macros processed by
  Dylan's `dpp`, plus `config.h.in`/`config_key.h.in`. Tam-file
  uses INI (`tam_ini`: `tam-file.ini`, `keymap.ini`, `theme.ini`)
  per PH01; a recompile-to-reconfigure model fails the Tamlinux
  configuration rule and Fred's plain-editing expectation.
- **Vim-like keys as default — reject.** Tam-file's built-in map
  is the shared `tam-idol` map, vim chords only via user
  `keymap.ini` (PH05).
- **No-dynamic-allocation as a hard rule — consider, don't adopt
  blindly.** PH06 100k hardening wants streaming/fixed buffers,
  but scanner/registers need *some* growth: bounded, chunked,
  visible limits (above), not static-arena ideology.
- **Image modes (sixel/kitty/chafa) as core — reject for PH01–02.**
  Optional at best in PH04, gated on tam-last, with fallback.

## Where to look

- README (claims, build configs, design considerations):
  `raw.githubusercontent.com/dylanaraps/dfm/master/README.md`
- Source layout named in README: `lib/term.h`, `lib/term_key.h`,
  `lib/vt.h`, `dfm.c`, `config.h.in`, `config_key.h.in`
- <https://github.com/dylanaraps/dfm>

## Evidence

- **README-only**, 2026-12-19: full README read incl. Design Considerations.
- Gaps: no source read (`lib/term.h`/`dfm.c` named, not opened), no
  build/measurement. All KiB figures are author README claims.

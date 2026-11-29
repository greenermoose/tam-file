# P01: Foundation and three-pane compositor

- **Phase:** PH01
- **Status:** done (version 0.1.0; Fred tried the build on 2026-11-28)
- **Versions:** 0.1.0

## Goal

Establish the build system, sanitizer harness, INI configuration, and
flicker-free three-pane Miller-column terminal layout.

## Versions

- **0.1.0:**
  - `Makefile` with strict C17 flags (`-std=c17 -Wall -Wextra -Werror`)
    and `make test` under ASan/UBSan.
  - `tam_ini` configuration loading (`tam-file.ini`, `keymap.ini`,
    `theme.ini`) via `tam_xdg_path`.
  - Three-pane Miller-column compositor on `tam_tty`, `tam_key`, and
    `tam_uni` (parent pane, current directory pane, preview pane, top tab
    bar, bottom status/prompt bar).

## Acceptance

- `make` and `make test` pass cleanly under ASan/UBSan.
- `tam-file --version` prints `VERSION`; `readelf -d` lists libc only.

## Dependencies

`libtam` (static) and POSIX libc only.

## Risks

- Layout fidelity on `TERM=linux` vs graphical terminals; test both early.

## Decided

- **Default keymap (2026-11-28):** the built-in keys follow
  `tam-idol/keys/keybindings.md`. There is no built-in vi mode; Vim
  chords may be a user keymap in PH05. See `keys/keybindings.md`.

## Open points

- None.

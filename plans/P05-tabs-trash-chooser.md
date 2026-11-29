# P05: Multi-tab, trash, chooser, and customization

- **Phase:** PH05
- **Status:** not started (target version 0.5.0)
- **Versions:** 0.5.0

## Goal

Complete core Yazi feature parity for daily use.

## Versions

- **0.5.0:**
  - Multi-tab workspace (`1`–`9`, tab open/close/cycle).
  - FreeDesktop Trash support (`~/.local/share/Trash`) alongside
    permanent delete.
  - `--chooser-file` mode for `xdg-desktop-portal` / `tam_portal` / CLI
    picker integration.
  - `which-key`-style popup hint overlay on multi-key prefixes.

## Acceptance

- Multi-tab, trash/restore metadata, and `--chooser-file` tests pass
  under ASan/UBSan.

## Dependencies

`libtam` (static) and POSIX libc only.

## Risks

- Cross-filesystem trash moves; handle `EXDEV` cleanly.

## Open points

- None.

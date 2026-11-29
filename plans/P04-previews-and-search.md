# P04: Previews, external search, and bulk rename

- **Phase:** PH04
- **Status:** not started (target version 0.4.0)
- **Versions:** 0.4.0

## Goal

Rich file inspection and power-user search/rename workflows.

## Versions

- **0.4.0:**
  - Scrollable preview pane with caching and cancellation: directory
    listing, UTF-8/binary-safe text preview, archive/PDF/media metadata
    via `tam_exec`, optional Sixel/Kitty/Chafa image preview.
  - External tool integration via `tam_exec`: `fzf`, `zoxide`, `fd`,
    `rg`.
  - Bulk rename opening selected paths in `$EDITOR` (`tam-edit`) and
    validating/applying renames atomically.

## Acceptance

- Preview cancellation, external tool dispatch, and bulk rename cycle
  detection pass unit tests under ASan/UBSan.

## Dependencies

`libtam` (static); optional external tools invoked via `tam_exec`.

## Risks

- Slow previewers stalling navigation; enforce timeouts and cancel
  in-flight previews on cursor move.

## Open points

- None.

# P02: Directory browser and navigation MVP

- **Phase:** PH02
- **Status:** in progress (target version 0.2.0)
- **Versions:** 0.2.0

## Goal

Fast, daily-usable directory browsing, sorting/filtering, and file
opening.

## Versions

- **0.2.0:**
  - Incremental/streaming directory loading with `stat`/`lstat` metadata
    and sorting (natural, alphabetical, size, mtime, extension,
    dirs-first).
  - Navigation (`h`/`j`/`k`/`l`, arrows, `gg`/`G`, `~`, `-`), incremental
    filter, and find.
  - File opener rules via `tam_exec` (MIME/extension dispatch) and
    `--cwd-file` for shell `cd`-on-exit integration.

## Acceptance

- Directory browsing, sorting, filtering, and `--cwd-file` pass unit and
  PTY tests under ASan/UBSan.

## Dependencies

`libtam` (static) and POSIX libc only.

## Risks

- Unreadable or slow filesystems blocking the UI; keep directory reads
  incremental.

## Open points

- None.

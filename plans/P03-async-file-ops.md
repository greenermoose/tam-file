# P03: Async file operations and task scheduler

- **Phase:** PH03
- **Status:** not started (target version 0.3.0)
- **Versions:** 0.3.0

## Goal

Safe, non-blocking file manipulation with live progress tracking.

## Versions

- **0.3.0:**
  - Selection model (`Space`, visual range, select all, invert) and
    cross-directory yank/cut registers.
  - Background task scheduler (worker queue + `poll()` pipe
    notifications) with task manager overlay showing progress,
    cancellation, and errors.
  - File mutations via `tam_fs_tree`: `tam_fs_clone_or_copy`, `rename`,
    `tam_fs_remove_tree`, `mkdir`, `chmod`, and symlink creation.

## Acceptance

- Copy/move/delete/cancel tests pass on temporary directory fixtures
  under ASan/UBSan without following symlinks or crossing filesystems.

## Dependencies

`libtam` (static) and POSIX libc (pthreads if worker pool used).

## Risks

- Data loss on partial copy or symlink traversal; rely on `tam_fs_tree`
  invariants and atomic writes.

## Open points

- None.

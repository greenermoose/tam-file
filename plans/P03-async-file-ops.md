# P03: Async file operations and task scheduler

- **Phase:** PH03
- **Status:** not started (target version 0.4.0)
- **Versions:** 0.4.0

## Done early, 0.3.14

Copy, move and rename of one entry, with progress, Stop and no loss when
interrupted (`src/ops.c`, `tests/test_ops.c`). The job runs in a child
process, not a thread pool. It does not use `tam_fs_clone_or_copy`, which
cannot report progress or stop part way, and it does cross filesystems to
copy, though never into a mount point inside the source. Still for 0.4.0:
selection, several jobs and a task list, delete, mkdir and chmod.

## Goal

Safe, non-blocking file manipulation with live progress tracking.

## Versions

- **0.4.0:**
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

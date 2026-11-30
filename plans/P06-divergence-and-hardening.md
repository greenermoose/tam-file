# P06: Tamlinux divergence and v1.0.0 hardening

- **Phase:** PH06
- **Status:** not started (target version 1.0.0)
- **Versions:** 1.0.0

## Goal

Tailor `tam-file` to the Tamlinux ecosystem and harden for 1.0.0 daily
use.

## Versions

- **1.0.0:**
  - First-class Tamlinux integration: handoff to `tam-edit`, `tam-grid`,
    `tam-view`, and `tam-clif`; lightweight built-in git status indicator
    and mount/unmount view (no Lua plugin engine, no DDS server, no
    Windows code; see `ideas/yazi.md`).
  - Stress testing on 100k-entry directories, ASan/UBSan fuzzing, and
    published cold-start and RSS benchmarks.

## Acceptance

- Full unit, stress, and sanitizer suites pass; benchmarks recorded; Fred
  accepts daily use.

## Dependencies

`libtam` (static) and POSIX libc only.

## Risks

- Large directory performance; verify 100k-entry responsiveness under
  benchmarks.

## Open points

- None.

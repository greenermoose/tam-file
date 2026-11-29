# tam-file roadmap

`tam-file` is Tamlinux's pure-C17 terminal file manager built on
`libtam`, inspired by Yazi and tailored for Tamlinux workflows across
modern terminals and bare Linux consoles (`TERM=linux`).

- **Current version:** `0.1.0` (branch `dev`; foundation code, awaiting a trial)
- **Progress:** 0 of 6 phases done (PH01 in progress)
- **Versioning:** Semantic versioning; pre-1.0 minor versions mark
  phases, culminating in `1.0.0` for Tamlinux integration and hardening.

## Phase summary

| Phase | Versions | Goal | Plan | Status |
| --- | --- | --- | --- | --- |
| **PH01** | 0.1.0 | Build/sanitizer harness, INI config, and three-pane Miller-column compositor | [P01-foundation.md](plans/P01-foundation.md) | In progress |
| **PH02** | 0.2.0 | Directory scanner, sorting/filtering, navigation, file opener, `--cwd-file` (MVP) | [P02-browser-mvp.md](plans/P02-browser-mvp.md) | Planned |
| **PH03** | 0.3.0 | Multi-select, yank/cut/paste, async task scheduler, `tam_fs_tree` mutations | [P03-async-file-ops.md](plans/P03-async-file-ops.md) | Planned |
| **PH04** | 0.4.0 | Previewer pipeline, `fd`/`rg`/`fzf`/`zoxide` integration, bulk rename | [P04-previews-and-search.md](plans/P04-previews-and-search.md) | Planned |
| **PH05** | 0.5.0 | Multi-tab workspace, FreeDesktop Trash, `--chooser-file`, `which-key` overlay | [P05-tabs-trash-chooser.md](plans/P05-tabs-trash-chooser.md) | Planned |
| **PH06** | 1.0.0 | Tamlinux divergence (`tam-edit`/`tam-data`/`tam-clif` hooks, git/mount), 100k-entry hardening | [P06-divergence-and-hardening.md](plans/P06-divergence-and-hardening.md) | Planned |

## Decided

- **Pure C17 and `libtam` only:** static link against `libtam.a`, zero
  external library dependencies beyond POSIX libc.
- **Non-blocking UI and worker pool:** directory reads, file mutations,
  and previews run off the main `tam_tty` event loop.
- **Filesystem safety via `tam_fs_tree`:** reflink/extent sharing where
  supported, never following symlinks or crossing filesystems on delete,
  atomic writes.
- **First-class Linux VT and modern terminal support:** usable on
  `TERM=linux` and modern Wayland terminals alike.
- **Shared default keymap (2026-11-28):** the built-in bindings follow
  `tam-idol/keys/keybindings.md`; Yazi's Vim-style chords stay possible
  as a user keymap, not a built-in mode. See P01.

## Phases and milestones

### Phase PH01: Foundation and three-pane compositor (0.1.0) — [P01-foundation.md](plans/P01-foundation.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.1.0** | Repo skeleton, C17 Makefile, ASan/UBSan tests, `tam_ini` config, `tam_tty` 3-pane Miller-column shell | In progress |

### Phase PH02: Directory browser and navigation MVP (0.2.0) — [P02-browser-mvp.md](plans/P02-browser-mvp.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.2.0** | Incremental directory scanner, sorting/filtering, navigation, file opener rules, `--cwd-file` | Planned |

### Phase PH03: Async file operations and task scheduler (0.3.0) — [P03-async-file-ops.md](plans/P03-async-file-ops.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.3.0** | Selection and yank/cut registers, background task scheduler/overlay, `tam_fs_tree` copy/move/delete | Planned |

### Phase PH04: Previews, external search, and bulk rename (0.4.0) — [P04-previews-and-search.md](plans/P04-previews-and-search.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.4.0** | Cancellable preview pane (dir/text/archive/image), `fzf`/`zoxide`/`fd`/`rg` hooks, atomic bulk rename | Planned |

### Phase PH05: Multi-tab, trash, chooser, and customization (0.5.0) — [P05-tabs-trash-chooser.md](plans/P05-tabs-trash-chooser.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.5.0** | Multi-tab workspace, FreeDesktop Trash, `--chooser-file` picker mode, prefix hint overlay | Planned |

### Phase PH06: Tamlinux divergence and v1.0.0 hardening (1.0.0) — [P06-divergence-and-hardening.md](plans/P06-divergence-and-hardening.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **1.0.0** | `tam-edit`/`tam-data`/`tam-clif` handoff, built-in git/mount status, 100k-entry stress/fuzz/benchmarks | Planned |

## How a milestone is done

A milestone is done when its acceptance checks in the phase plan pass and
Fred has tried the build. When a milestone lands, bump `VERSION`, update
the phase plan's status, and update this roadmap in the same change.

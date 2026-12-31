# tam-file roadmap

`tam-file` is Tamlinux's pure-C17 terminal file manager built on
`libtam`, inspired by Yazi and tailored for Tamlinux workflows across
modern terminals and bare Linux consoles (`TERM=linux`).

- **Current version:** `0.3.21` (branch `dev`; PH02 in progress)
- **Progress:** 1 of 6 phases done (PH02 directory browser in progress)
- **Versioning:** Semantic versioning; pre-1.0 minor versions mark
  phases, culminating in `1.0.0` for Tamlinux integration and hardening.

- **0.3.21** — [P07 file viewer Workshop](plans/P07-file-viewer.md), an isolated comparison. The installed viewer behaves as in 0.3.20.

## Phase summary

| Phase | Versions | Goal | Plan | Status |
| --- | --- | --- | --- | --- |
| **PH01** | 0.1.0–0.1.1 | Build/sanitizer harness, INI config, and three-pane Miller-column compositor | [P01-foundation.md](plans/P01-foundation.md) | Done |
| **PH02** | 0.2.x | Directory scanner, sorting/filtering, navigation, file opener, `--cwd-file` (MVP) | [P02-browser-mvp.md](plans/P02-browser-mvp.md) | In progress |
| **PH03** | 0.4.0–0.4.3 | Multi-select, yank/cut/paste, async task scheduler, `tam_fs_tree` mutations | [P03-async-file-ops.md](plans/P03-async-file-ops.md) | Planned |
| **PH04** | 0.5.0–0.5.3 | Previewer pipeline, `fd`/`rg`/`fzf`/`zoxide` integration, bulk rename | [P04-previews-and-search.md](plans/P04-previews-and-search.md) | Planned |
| **PH05** | 0.6.0–0.6.3 | Multi-tab workspace, FreeDesktop Trash, `--chooser-file`, `which-key` overlay | [P05-tabs-trash-chooser.md](plans/P05-tabs-trash-chooser.md) | Planned |
| **PH06** | 0.7.0–1.0.0 | Tamlinux divergence (`tam-edit`/`tam-grid`/`tam-clif` hooks, git/mount), 100k-entry hardening | [P06-divergence-and-hardening.md](plans/P06-divergence-and-hardening.md) | Planned |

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

### Phase PH01: Foundation and three-pane compositor (0.1.0–0.1.1) — [P01-foundation.md](plans/P01-foundation.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.1.0** | Repo skeleton, C17 Makefile, ASan/UBSan tests, `tam_ini` config, `tam_tty` 3-pane Miller-column shell | Done |
| **0.1.1** | Rebuild and acceptance against the libtam 0.20.7 floor; preserve the foundation build and test baseline | Done (2026-12-03) |

### Phase PH02: Directory browser and navigation MVP (0.2.x) — [P02-browser-mvp.md](plans/P02-browser-mvp.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.2.0** | Incremental directory scanner with `stat`/`lstat` metadata, streaming directory loading, and stable entry identity | Done (2026-12-27) |
| **0.2.1** | Sorting and filtering; natural/alphabetical/size/mtime/extension modes, dirs-first, and per-folder view/sort persistence | Done (2026-12-27) |
| **0.2.2** | Navigation and history: arrows, h/j/k/l, gg/G, ~, -, type-ahead path entry, incremental find, and parent/current pane movement | Done (2026-12-27) |
| **0.2.3–0.2.4** | musl linkage and readelf failure checks | Done |
| **0.2.5** | `--binds` prints the keys in effect, for tam-keys | Done (2026-12-24) |
| **0.2.6** | Make runs without the timer when it cannot start | Done (2026-12-26) |
| **0.3.0** | The shared terminal interface (`libtam-tui`): lists that scroll, menus, prompts, help and the mouse | Done (2026-12-27) |
| **0.3.1** | `..` is a row that opens the folder above | Built (2026-12-26); Fred used it |
| **0.3.2** | Entries of `/` are listed as `/boot/` | Built (2026-12-26); Fred used it |
| **0.3.3** | The left column is empty at `/` | Built (2026-12-26); replaced by 0.3.4 |
| **0.3.4** | Fred's three columns: folders on the left, the chosen folder in the center, the chosen file's details and text on the right; the pointer chooses, a click locks, and links are followed | Done (2026-12-27) |
| **0.3.5** | The left arrow goes up a level in the left column | Done (2026-12-27) |
| **0.3.6** | The right arrow opens a folder in the center column | Done (2026-12-27); Fred accepted the build |
| **0.3.7** | Plain `g` opens the help, also shown with `q` on the bottom row; `g g` is gone | Built (2026-12-27); Fred's trial pending |
| **0.3.8** | `G`, `h` and `l` are gone; `j` and `k` stay | Built (2026-12-27); Fred's trial pending |
| **0.3.9** | Files open through `tam-open` and closing them returns to the same row; a link to a file opens it | Built (2026-12-27); Fred's trial pending |
| **0.3.13** | Four-column center listing (Name, Size, Created, Updated) with clickable sortable headers, ascending/descending indicators, non-file type labels (`<dir>`, `<link>`, `<broken>`, `<pipe>`, `<sock>`, `<dev>`), and `15 50 35` default ratios | Built (2026-12-28); Fred's trial pending |
| Unassigned | `--cwd-file` shell integration | Planned |

0.3.14 brought the first part of PH03 forward: copy, move and rename of one
entry ([P03](plans/P03-async-file-ops.md)). 0.3.15 pasted into a right-clicked
folder. 0.3.16 brought FreeDesktop Trash delete and restore forward from PH05
as Compost ([P05](plans/P05-tabs-trash-chooser.md)).
0.3.18 adds the window: the same columns, keys and commands on the desktop,
from the same core ([W28](work/W28-window)).
0.3.17 moves **Enter a path** from `Ctrl+P` to `Alt+P`, leaving `Ctrl+P`
available for Pause.

### Phase PH03: Async file operations and task scheduler (0.4.0–0.4.3) — [P03-async-file-ops.md](plans/P03-async-file-ops.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.4.0** | Selection model: Space, visual range, select all, invert, and cross-directory yank/cut registers | Planned |
| **0.4.1** | Worker queue and task-manager overlay: progress, notification pipe, cancellation, and error presentation | Planned |
| **0.4.2** | `tam_fs_tree` copy/move and no-overwrite conflict handling, including reflink/extent sharing and rollback on partial failure | Planned |
| **0.4.3** | Delete, mkdir, chmod, and symlink operations plus permanent-delete fixtures that never follow symlinks or cross filesystems | Planned |

### Phase PH04: Previews, external search, and bulk rename (0.5.0–0.5.3) — [P04-previews-and-search.md](plans/P04-previews-and-search.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.5.0** | Native directory and UTF-8/binary-safe text previews with caching, scrolling, cancellation, and stale-job discard | Planned |
| **0.5.1** | Archive/PDF/media metadata and optional terminal image previews through `tam_exec`, with text fallback and a shared thumbnail cache | Planned |
| **0.5.2** | External search and jump delegation for `fd`, `rg`, `fzf`, and `zoxide`, including clean text fallbacks when tools are absent | Planned |
| **0.5.3** | Bulk rename by opening selected paths in `$EDITOR` (`tam-edit`), validating collisions/cycles, and applying the set atomically | Planned |

### Phase PH05: Multi-tab, trash, chooser, and customization (0.6.0–0.6.3) — [P05-tabs-trash-chooser.md](plans/P05-tabs-trash-chooser.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.6.0** | Multi-tab workspace: tabs 1-9, open/close/cycle, and per-tab current-directory/navigation state | Planned |
| **0.6.1** | FreeDesktop Trash support under `~/.local/share/Trash`, restore metadata, cross-filesystem moves, and permanent delete | Planned |
| **0.6.2** | `--chooser-file` mode with a stable CLI output contract and `xdg-desktop-portal` / `tam_portal` integration | Planned |
| **0.6.3** | `which-key` prefix hints, documented keymap loading, and optional Vim chords supplied only through `keymap.ini` | Planned |

### Phase PH06: Tamlinux divergence and v1.0.0 hardening (0.7.0–1.0.0) — [P06-divergence-and-hardening.md](plans/P06-divergence-and-hardening.md)

| Version | Milestone | Status |
| --- | --- | --- |
| **0.7.0** | Tamlinux handoff contracts for `tam-edit`, `tam-grid`, `tam-view`, and `tam-clif` with context-safe return behavior | Planned |
| **0.7.1** | Lightweight built-in git status and mount/unmount views; no Lua runtime, DDS server, VFS abstraction, or Windows code | Planned |
| **0.7.2** | 100k-entry stress, ASan/UBSan fuzz coverage, cancellation/load regressions, and cold-start/RSS measurement | Planned |
| **1.0.0** | Recorded benchmark corpus and final Fred daily-use acceptance across terminal and Linux VT workflows | Planned |

## How a milestone is done

A milestone is done when its acceptance checks in the phase plan pass and
Fred has tried the build. When a milestone lands, bump `VERSION`, update
the phase plan's status, and update this roadmap in the same change.

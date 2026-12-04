# Synthesis of Ideas

This file gathers the best ideas from `yazi.md` and `folio.md` by topic,
using the phase/version labels from ROADMAP.md (PH01=0.1.0, PH02=0.2.0,
PH03=0.3.0, PH04=0.4.0, PH05=0.5.0, PH06=1.0.0).

## Layout and Navigation

| Idea | Source | Verdict |
|------|--------|---------|
| Three-pane Miller columns (parent, current, preview) | yazi | adopt (PH01, 0.1.0) |
| Three views: columns, list, grid (Ctrl+1/2/3) | folio | adopt (PH01, 0.1.0) |
| Incremental directory scanner, sorting, filtering | yazi | adopt (PH02, 0.2.0) |
| Per-folder view mode and sort persistence | folio | consider (PH02, 0.2.0) |
| Navigation: arrows, Enter, Backspace, Alt+←/→ | folio | adopt (PH02, 0.2.0) |
| Type-ahead path entry (Ctrl+L) | folio | adopt (PH02, 0.2.0) |
| Search within and below (/) | folio | adopt (PH02, 0.2.0) |

## Configuration

| Idea | Source | Verdict |
|------|--------|---------|
| Plain INI configuration (`tam-file.ini`, `keymap.ini`, `theme.ini`) | yazi | adopt (PH01, 0.1.0) |
| Shared default keymap (tam-idol owns one standard map) | yazi | adopt (PH01, 0.1.0) |
| Vim chords as user keymap, not built-in mode | yazi | adopt (PH05, 0.5.0) |

## File Operations

| Idea | Source | Verdict |
|------|--------|---------|
| Non-blocking file operations (worker pool, task overlay) | yazi | adopt (PH03, 0.3.0) |
| `tam_fs_tree` safe primitives (reflink, extent sharing, atomic writes) | yazi | adopt (PH03, 0.3.0) |
| Copy, cut, paste (Ctrl+C/X/V) with other apps | folio | adopt (PH03, 0.3.0) |
| Rename (F2), duplicate, compress, delete to trash | folio | adopt (PH03-PH05, 0.3.0-0.5.0) |
| No-overwrite safety on paste | folio | adopt (PH03, 0.3.0) |
| FreeDesktop Trash with restore | yazi, folio | adopt (PH05, 0.5.0) |
| Bulk rename with validation before apply | yazi | adopt (PH04-PH05, 0.4.0-0.5.0) |

## Previews

| Idea | Source | Verdict |
|------|--------|---------|
| Cancellable, cached previews (drop stale job on cursor move) | yazi | adopt (PH04, 0.4.0) |
| Space previews: images, video, audio, PDFs, text, Markdown, archives | folio | adopt (PH04, 0.4.0) |
| Native text/directory rendering, external renderers via `tam_exec` | yazi | adopt (PH04, 0.4.0) |
| Shared thumbnail cache (`~/.cache/thumbnails`, freedesktop spec) | folio | adopt (PH04, 0.4.0) |
| Preview window at full size | folio | adopt (PH04, 0.4.0) |

## External Tool Delegation

| Idea | Source | Verdict |
|------|--------|---------|
| Delegate to `fd`, `rg`, `fzf`, `zoxide` (text fallbacks) | yazi | adopt (PH04, 0.4.0) |
| External-command plugin system (manifest + executables, JSON I/O) | folio | adopt (PH04, 0.4.0) |
| Share menu entries (Dropbox, Taildrop, LocalSend) as plugins | folio | consider (PH05, 0.5.0) |

## Sidebar and Places

| Idea | Source | Verdict |
|------|--------|---------|
| Sidebar: Home, Pinned, Recents, Trash, Drives | folio | consider (PH05, 0.5.0) |
| Pinned folders shared with GTK file dialogs | folio | consider (PH05, 0.5.0) |
| Tailnet machines over SFTP (GVfs/FUSE at OS layer) | folio | reject (OS layer) |

## Multi-Window and Tabs

| Idea | Source | Verdict |
|------|--------|---------|
| Multi-tab workspace | yazi | adopt (PH05, 0.5.0) |
| Split window (Ctrl+Alt+N) for moving between folders | folio | adopt (PH05, 0.5.0) |
| New window (Ctrl+N) | folio | adopt (PH05, 0.5.0) |

## File Chooser / Picker Mode

| Idea | Source | Verdict |
|------|--------|---------|
| `--chooser-file` picker mode | yazi | adopt (PH05, 0.5.0) |
| xdg-desktop-portal FileChooser (`folio chooser`) | folio | adopt (PH05, 0.5.0) |
| Floating window sizing (875×600), app ID `folio-chooser` | folio | consider (PH05, 0.5.0) |

## Things to Avoid (Consolidated)

| Idea | Source | Verdict |
|------|--------|---------|
| Embedded Lua runtime and package manager (`ya`) | yazi | reject |
| DDS pub-sub syncing between instances | yazi | reject |
| Built-in SFTP and pluggable VFS | yazi | reject |
| Windows and cross-platform support | yazi | reject |
| Vim chords as built-in default map | yazi | reject |
| C++ and Qt Quick dependency | folio | reject |
| GUI-only, no Linux VT support | folio | reject |
| Background crawling or indexing | folio | reject |
| Built-in GVfs/SFTP mounting in file manager | folio | reject |
| Rich plugin framework (polling, sections, views, details) | folio | reject |
| Omarchy-tied i18n catalog | folio | reject |

## Where to Look (Consolidated)

- `yazi` clone (via `tools/pull-references`): `arch/yazi-evaluation.md` — scheduler, entries, preview locks, key routing
- `folio` GitHub (no local clone): `src/backend.cpp`, `src/foldermodel.cpp` — directory reading, three view models
- `folio`: `src/previewer.cpp`, `src/MediaPreview.qml`, `src/PdfPreview.qml` — preview pipeline
- `folio`: `src/fileops.cpp` — copy/move/delete/trash, conflict handling
- `folio`: `src/plugins.cpp`, `docs/plugins.md` — external-command plugin architecture
- `folio`: `src/chooser.cpp` — xdg-desktop-portal file chooser
- `folio`: `src/thumbnails.cpp` — freedesktop thumbnail cache
- `folio`: `bin/build`, `CMakeLists.txt` — build system (reference only)

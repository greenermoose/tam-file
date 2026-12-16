# File browser ideas for tam-file

[Survey, 2026-12-16](../upstream/2026-12-16-file-browsers.md) ·
[Midnight Commander](mc.md) · [nnn](nnn.md) · [Vifm](vifm.md) ·
[Dolphin](dolphin.md) · [Yazi](yazi.md) · [Folio](folio.md)

## First trial — can I tell what Copy will take?

**Consider for PH03.** Keep Yazi's columns for browsing. Combine MC's
contextual key labels with Dolphin's selection actions in the status
row tam-file already draws. The important moment is when the cursor
moves away from a marked file. The user needs to see which will win.

Imagine marking three files and then filtering to PDFs. One mark is
now hidden. The cursor rests on an unmarked fourth file. These are
successive states of one row, with illustrative action names.

```text
3 marked (1 hidden) | filter .pdf | Review | Copy
Copy 3 from Downloads | 1 hidden | Review | Cancel
Copy 3 ready | Paste into ~/Receipts | Review
2 copied | 1 skipped (name exists) | Show skipped
```

1. **Browse.** Use distinct cursor and mark glyphs, for example
   `> [ ]` and `  [x]`. Space toggles the mark under the cursor as
   planned in P03. With no marks, Copy takes the cursor item. An empty
   view with no marks has no target.
2. **Narrow.** Find moves within visible entries. Filter changes the
   list. Neither changes marks. Select all and Invert affect visible
   entries only. Label them accordingly. If scanning continues, freeze
   the visible set at invocation so later arrivals cannot join it.
3. **Collect.** Copy takes all marks in the source view. When any are
   hidden, show the full set for review before accepting. Cancel keeps
   the marks. Freeze accepted paths in a separate register so travel
   and new marks cannot change a pending paste. Following nnn, consider
   explicit Add from another folder later. Never append implicitly.
4. **Paste.** Show the target folder and operation verb. Recheck source
   identity before dispatch. Report changed or missing entries separately
   and keep conflicts available for review. A retry should include only
   unresolved items. A move must never remove a failed copy's source.

In [draw_status](../src/ui.c), 18 columns currently go to the version
at widths of 48 or more. Reclaim those before losing the hidden count.
Show bindings from the active keymap. Drop optional hints first, then
shorten paths with the final component visible. Give prompts and errors
priority and restore selection feedback on dismissal. Review must show
full escaped paths, including ambiguous names and control characters.

**Try before committing to the design.** At 80×24 and 40 columns without
color, repeat the example with a re-sort and a late scan result. Ask
which names will copy and where, before each action. Compare a count
alone with the proposed row. Keep the simpler one if both yield correct
predictions without extra trips back to the source.

## Next trial — inspect several hits without losing the search

**Consider for PH04.** MC's Panelize makes results useful after the
search ends. Vifm's list recall suggests a small first step. Keep one
read-only results view in memory. Show the root and query above relative
paths such as `src/README` and `tests/README`. Use the preview for the
focused hit. Reveal in folder should return via Back to the same path,
scroll position and query. Leaving results restores the original folder
and filter. Keep the folder's saved sort and filter untouched.

Stream a bounded list from P04's search tools. Label partial, cancelled
and truncated lists. Ignore late replies from older searches. Test two
same-named hits, an unreadable subtree and a vanished hit on return.
Keep a missing row identifiable until refresh. Defer bulk operations
until duplicate destinations have an explicit resolution.

## When would two listings earn their space?

MC makes repeated transfers easy because both endpoints stay visible.
Folio and Dolphin offer splits. nnn keeps more width for names by
switching contexts. **Consider** a pinned destination first. For one
transfer, a destination label and review may suffice. For three round
trips between deep folders, compare navigation steps, wrong-target
attempts and clipped names with two independent listings. Preserve both
cursors on resize. Defer a split unless it wins on repeated trips.

**Defer comparison.** Start with a read-only list of names missing on
the other side. Keep comparison flags independent of marks. Offer byte
comparison only on request, with cancellation. Avoid automatic sync and
never infer content equality from timestamps.

## Earlier ideas by topic

These verdicts record design preferences from Yazi and Folio. The
[roadmap](../ROADMAP.md) governs actual milestones. In 0.2.2 the
directory browser is built through navigation and awaits trial.
Proposals above add no commitments or default shortcuts.

## Layout and Navigation

| Idea | Source | Verdict |
|------|--------|---------|
| Three-pane Miller columns (parent, current, preview) | yazi | adopt (PH01, 0.1.0) |
| Columns, list, grid | folio | columns built in PH01, list and grid remain ideas |
| Incremental directory scanner, sorting, filtering | yazi | adopt (PH02, 0.2.0) |
| Per-folder preferences | folio | sort and filter built in PH02, consider view mode |
| Navigation: arrows, Enter, Backspace, Alt+←/→ | folio | adopt (PH02, 0.2.0) |
| Type-ahead path entry (Ctrl+P in 0.2.2) | folio | adopt (PH02, 0.2.0) |
| Find within (/) and filter (Ctrl+F) | folio, vifm | built (PH02). Recursive results under consideration for PH04 |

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
| Previews (Space reserved for selection in P03) — images, video, audio, PDFs, text, Markdown, archives | folio | adopt (PH04, 0.4.0) |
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
| Split window for moving between folders | folio, mc, dolphin | consider after transfer trial |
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

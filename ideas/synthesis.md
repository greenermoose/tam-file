# File browser ideas for tam-file

[Survey, 2026-12-16](../upstream/2026-12-16-file-browsers.md) ·
[Midnight Commander](mc.md) · [nnn](nnn.md) · [Vifm](vifm.md) ·
[Dolphin](dolphin.md) · [Yazi](yazi.md) · [Folio](folio.md)

**83-program survey, 2026-12-19.** Detailed reports for the 83
terminal file managers in [linux-file-managers-2026-12-19.csv](linux-file-managers-2026-12-19.csv)
([research notes](linux-file-managers-research-2026-12-19.md)) live in
[programs/](programs/) (the four above — yazi, mc, nnn, vifm — expanded
in place; folio and dolphin are GUI-boundary references, not among the
83). Each report carries an evidence grade (source-read, docs-read,
README-only, secondary; checked 2026-12-19, nothing run-tested). The
section "What the 83-program survey adds" below harvests the best new
ideas; the trials above it are unchanged and still govern PH03/PH04.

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

## What the 83-program survey adds (2026-12-19)

Verdicts below are proposals for Fred, judged against the decided
constraints: pure C17 + `libtam` only, `TERM=linux` at 24 rows,
non-blocking workers, `tam_fs_tree` safety, one shared tam-idol
keymap, plain INI config. Links go to the [program reports](programs/);
evidence grades live in each report.

### Delete safety, trash and undo — decide on day one (PH03)

The field's clearest convergence: trash by default, a bounded undo of
the last operation, and a shown plan before bulk apply. Adopt the
semantics, in this order:

- **Bounded last-op undo — adopt (PH03).** Undo of a copy trashes the
  duplicate; undo of a delete restores from trash; an overwritten file
  is never undoable ([fyzenor](programs/fyzenor.md),
  [sff](programs/sff.md), [felix](programs/felix.md), [vifm](vifm.md)).
  State the bound in the UI text ("undo last copy only"), log what,
  where and when through `tam_fs_tree`, and never offer undo across
  an overwrite.
- **Conflicts listed before the operation starts — adopt (PH03).**
  Show name clashes, changed/missing sources and links-to-copy-as-links
  in Review, before dispatch, instead of discovering them mid-paste
  ([file-commander-violetgiraffe](programs/file-commander-violetgiraffe.md),
  [far2l](programs/far2l.md)). Per-file vs overwrite-all granularity
  (`y/n/Y/N`, goful/far2l) belongs in that review step.
- **Operations as a first-class cancellable screen — adopt (PH03,
  0.3.1).** A queue with per-item state, gauge/bps/ETA and cancel
  ([goful](programs/goful.md), [adbtuifm](programs/adbtuifm.md)) is the
  task overlay grown up; partial failures stay listed for retry of
  unresolved items only (first trial, step 4).
- **Neighbour-directory paste default — adopt (PH03).** Pasting into
  the folder beside the source is the common case
  ([goful](programs/goful.md)); the destination is still named and
  reviewed before dispatch.
- **Silent watcher-sync — reject.** termscp's edit-watch propagation
  to a remote contradicts no-overwrite safety; nothing mutates another
  location unreviewed ([termscp](programs/termscp.md)).

### The shell seam (PH02/PH03/PH05/PH06)

- **Composer seam with visible quoting — consider (PH03/PH06).**
  Selection becomes an editable, quoted command line for `tam-clam`;
  `cd`/`rm` typed there route through `tam_fs_tree` review instead of
  executing raw ([clex](programs/clex.md), [clifm](programs/clifm.md),
  [fm-awk](programs/fm-awk.md)). This is the alternative to executing
  operations directly: decide which seam tam-file offers, deliberately.
- **Selection/portability contracts — adopt (PH02/PH05).** Print-path
  on exit (`-r`/`--selection-path`, [midday-commander](programs/midday-commander.md))
  beside `--cwd-file`, and a stdout picker form beside `--chooser-file`
  (`vim $(twf)`, [twf](programs/twf.md)): one selection model, two
  output forms. Cd-on-exit stays the shell's job.
- **Creates-no-files hygiene — adopt (PH01–PH03).** Session-only
  registers; disk state only where the user names the file
  (`--cwd-file`, `--chooser-file`, optional save-marks)
  ([rover](programs/rover.md); anti-nnn `.selection`, [nnn](nnn.md)).

### Edit the directory as text (PH04)

The second founding metaphor, still live in Lua editors today.
tam-file is a stand-alone C17 TUI, not an editor plugin, so adopt the
cheap, safe rung only:

- **Bulk rename by opening the selection in `$EDITOR`, with a
  mandatory diff-confirm — adopt (PH04, 0.4.3).** Whole-set validation
  first (collisions, cycles, line-count), the old→new plan shown as a
  diff, apply per-entry reporting through `tam_fs_tree`
  ([oil-nvim](programs/oil-nvim.md), [emacs-dired](programs/emacs-dired.md),
  [mini-files](programs/mini-files.md), [total-commander](programs/total-commander.md)).
  Multi-rename with preview is the same idea from the orthodox side.
- **Create-by-new-line (`file`, `dir/subdir/`) — consider (PH04).**
  Creations appear as creations in the diff; `..`/absolute escapes are
  rejected ([mini-files](programs/mini-files.md)).
- **Full buffer-as-directory, LSP-aware rename, editor hijack —
  reject.** Host-editor machinery does not transfer to a C17 binary;
  the diff-confirm step is where the safety lives, not the buffer.

### Finding: search, flat views and truncation made visible (PH04)

- **Interruptible search contract — adopt (PH03/PH04).** Any keystroke
  supersedes the in-flight job; late replies are dropped; partial,
  cancelled and truncated lists are labelled in the status row
  ([broot](programs/broot.md)). The second trial already requires this;
  broot makes it a stated contract.
- **One query grammar for UI, CLI and JSON — adopt (PH04).**
  `ext:rs git:changed text:TODO` style filters (`ext:`/`text:`/`git:`)
  as the single grammar, content search still delegated to `rg`
  ([fileview](programs/fileview.md)). Do not import broot's combinator
  dialect wholesale ([broot](programs/broot.md) report).
- **Hierarchy preserved in results — adopt as a view rule (PH04).**
  Reveal the hit in its folder and return via Back (second trial),
  rather than a flattened hit list; broot and twf/fzf delegation agree
  ([broot](programs/broot.md), [twf](programs/twf.md)).
- **Truncation made visible — adopt (PH02).** An `[T]`-style
  incomplete-listing marker; select-all must never silently act on a
  prefix of a still-loading or trimmed list ([dfm](programs/dfm.md),
  [ytree](programs/ytree.md)). Broot's `+N unlisted` counts are the
  display-side form for huge directories — pruning over entries
  already read, never a background crawl.
- **Flat tagged/results set — consider (PH03/PH04), without whole-volume
  logging.** XTree's logged-disk + branch-flat view is the
  refurbished-laptop cleanup view: scan once (non-blocking), then
  filter/tag/bulk-operate with size sorting, writes revalidated
  ([xtree](programs/xtree.md), [ztreewin](programs/ztreewin.md),
  [ytree](programs/ytree.md)). Every logger-adjacent report rejects
  persistent whole-volume logging for tam-file; the flat view over a
  bounded, labelled scan earns its place, the log does not.
- **Snapshot listings — consider (PH04/PH05).** Search/glob results
  materialised as an operable, bookmarkable plain-text path list,
  stale entries marked, duplicate basenames explicit
  ([dired-plus](programs/dired-plus.md) — weakest evidence in the
  survey, read `dired+.el` before acting; [sunrise-commander](programs/sunrise-commander.md),
  [vim-netrw](programs/vim-netrw.md), MC Panelize in [mc](mc.md)).

### Selection model refinements (PH03/PH05)

- **Marks are the sole operand, distinct from flags — adopt (PH03).**
  Mark-by-regex/extension, marks valid across directories, stale
  marks reported at apply ([emacs-dired](programs/emacs-dired.md),
  [telescope-file-browser](programs/telescope-file-browser.md)).
  Cross-directory sets need the parent/child guard yazi source shows
  ([yazi](yazi.md), source-read).
- **Recursive marked-set size in confirm screens — adopt (PH03).**
  State the symlink/cross-filesystem policy where the size is shown
  ([sunrise-commander](programs/sunrise-commander.md)).
- **Contexts/tabs converge — adopt (PH05).** Fixed numbered tabs, new
  tab copies state, compact `[2/3]` indicator
  ([nnn](nnn.md), [rover](programs/rover.md), [sff](programs/sff.md)).
  Event-driven refresh (inotify, [sfm](programs/sfm.md)) and
  auto-refresh preserving cursor/marks ([neo-tree](programs/neo-tree.md))
  belong to PH02/PH03 beside it.

### Previews (PH04)

- **External previewer protocol with geometry/prefetch — adopt (PH04).**
  lf's protocol (path in, preview out, geometry args) with timeouts and
  caching, built-ins only for text/directory/archive listing
  ([lf](programs/lf.md), docs-read). Ranger's `scope.sh`/`pistol`-style
  subprocess contracts are the same seam ([ranger](programs/ranger.md)).
- **Sig-keyed cache, cancel on cursor move — adopt (PH04).** Already
  yazi-sourced; source-read confirms `Preview.scope` and the preview
  lock/signature machinery ([yazi](yazi.md)).
- **Graceful degradation tiers — adopt (PH04).** Core previews always
  work; rich previews (poppler/ffmpeg-class tools) appear only when
  present, text fallback first ([elio](programs/elio.md)); width-aware
  degradation (rendered Markdown ≥80 cols, raw below) keeps 40-column
  and VT use honest ([fileview](programs/fileview.md)).
- **FIFO preview contract — consider (PH04).** Path-out/preview-in with
  superseded jobs discarded ([nnn](nnn.md), [xplr](programs/xplr.md));
  images gated on what tam-last itself speaks.

### Frugality as a stated budget (PH01/PH06)

- **State and test a budget — adopt as discipline.** Binary size, RSS
  and startup time as numbers to defend on old hardware, with a
  rescue-grade mode that works on `TERM=linux` with no mouse
  ([volkov-commander](programs/volkov-commander.md),
  [nnn](nnn.md), [clifm](programs/clifm.md)). All field figures are
  project-reported and unbenchmarked in the survey; measure tam-file's
  own, don't inherit slogans.
- **Idle-zero rendering — adopt (PH01).** Block on input, diff frames,
  VT100 floor with optional modern sequences; inotify refresh, never
  polling ([dfm](programs/dfm.md), [shfm](programs/shfm.md),
  [noice](programs/noice.md), [sfm](programs/sfm.md)).
- **Refusal list as design documentation — adopt as practice.** State
  plainly what tam-file will not do (no crawling, no search engine, no
  shell emulator) ([nav-lezhou8](programs/nav-lezhou8.md),
  [tere](programs/tere.md)); the consolidated avoid table below is
  that list.

### Archives, remote filesystems and openers (PH02/PH05/PH06)

- **Open-with chooser that saves the default — adopt (PH02).** XDG
  Open-With reading desktop entries/MIME and remembering the choice
  ([fyzenor](programs/fyzenor.md)); opener rules in a plain editable
  INI table, commands shown before they run
  ([emelfm](programs/emelfm.md), [nffm](programs/nffm.md),
  [ranger](programs/ranger.md) rifle).
- **Archive-as-directory — consider (PH06), read-only first.** Same
  verbs, backend named in the header, writes always explicit, zip-slip
  protection a correctness requirement ([fyzenor](programs/fyzenor.md),
  [dos-navigator](programs/dos-navigator.md), [mc](mc.md)).
- **SFTP/cloud backends in the manager — reject.** They belong to
  rclone/sshfs/FUSE at the OS layer; the manager shells out or mounts,
  never reimplements ([termscp](programs/termscp.md),
  [yazi](yazi.md), [folio](folio.md)).

### Extensibility and the Lua seam (PH04/PH06)

- **Lua 5.5 (written 5.4-compatible) as an external seam — consider
  (PH06 only).** Small stable surface (selection, cwd, register
  verb/previewer/opener, run-with-undo-log), out-of-process or
  sandboxed; FAR's Lua macros and fyzenor/FileView are the references
  ([far-manager](programs/far-manager.md), [fyzenor](programs/fyzenor.md),
  [fileview](programs/fileview.md)). Yazi's own `mlua lua55` confirms
  Lua 5.5 is what a modern embedded runtime uses ([yazi](yazi.md),
  source-read) — but tam-file's decided PH06 line remains external
  commands, not an embedded runtime, until a community exists.
- **Embedded LuaJIT (Lua 5.1) — reject.** xplr's seam conflicts with
  the Lua 5.5 rule outright ([xplr](programs/xplr.md)). Rich plugin
  frameworks (polling sections/views, package managers) stay rejected
  ([folio](folio.md), [yazi](yazi.md)).

### Layouts not chosen, and why they still matter

Orthodox two-pane (mc, far2l) optimises transfer; Miller columns
(ranger→yazi) optimise browsing; single-pane optimises speed; tree/
navigation optimises finding. tam-file has chosen Miller columns
(PH01) — the survey's lesson is to keep the selection/operation core
layout-independent so a second view is a view, not a fork. Vifm is the
proof one program can offer several views over one selection model
([vifm](vifm.md)); broot's trimmed tree is the strongest candidate
second view for huge directories (PH04/PH06, consider).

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
| Trimmed tree with `+N unlisted` counts | broot | consider (PH04/PH06) second view for huge directories |
| Truncation made visible (`[T]` incomplete-listing marker) | dfm, ytree | adopt (PH02) |
| Event-driven refresh (inotify, no polling) | sfm, dfm, neo-tree | adopt (PH02/PH03) |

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
| Bounded last-op undo (copy→trash duplicate, delete→restore, never overwrite) | fyzenor, sff, felix, vifm | adopt (PH03, 0.3.0) |
| Conflicts and links listed in Review before dispatch | file-commander-violetgiraffe, far2l | adopt (PH03, 0.3.2) |
| Neighbour-directory paste default | goful | adopt (PH03, 0.3.0) |
| Operations queue/screen with progress, ETA and cancel | goful, adbtuifm | adopt (PH03, 0.3.1) |
| Open-with chooser that saves the default (XDG, INI opener table) | fyzenor, emelfm, nffm | adopt (PH02, 0.2.3) |

## Previews

| Idea | Source | Verdict |
|------|--------|---------|
| Cancellable, cached previews (drop stale job on cursor move) | yazi | adopt (PH04, 0.4.0) |
| Previews (Space reserved for selection in P03) — images, video, audio, PDFs, text, Markdown, archives | folio | adopt (PH04, 0.4.0) |
| Native text/directory rendering, external renderers via `tam_exec` | yazi | adopt (PH04, 0.4.0) |
| Shared thumbnail cache (`~/.cache/thumbnails`, freedesktop spec) | folio | adopt (PH04, 0.4.0) |
| Preview window at full size | folio | adopt (PH04, 0.4.0) |
| External previewer protocol (geometry args, timeouts, caching) | lf, ranger | adopt (PH04, 0.4.0) |
| Graceful preview tiers; width-aware degradation | elio, fileview | adopt (PH04, 0.4.0) |
| Sig-keyed preview cache (source-confirmed) | yazi | adopt (PH04, 0.4.0) |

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
| Stdout picker form beside `--chooser-file` | twf | adopt (PH05, 0.5.0) |
| Print-path-on-exit selection contract | midday-commander | adopt (PH02/PH05) |
| Portal enable/status UX | elio | consider (PH05, 0.5.0) |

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
| Embedded LuaJIT / Lua 5.1 plugin seam | xplr | reject |
| Silent watcher-sync to another location | termscp | reject |
| Persistent whole-volume logging/indexing | xtree, ztreewin (cautionary) | reject |
| Full buffer-as-directory / editor hijack as the product | oil.nvim, mini.files (machinery only) | reject; `$EDITOR` diff-confirm rung adopted |
| Python/Rust/Go/Textual/Qt runtime stacks in tam-file | ranger, rovr, superfile, folio | reject (ideas transfer, stacks don't) |

## Where to Look (Consolidated)

- `yazi` clone (via `tools/pull-references`): `arch/yazi-evaluation.md` — scheduler, entries, preview locks, key routing
- `folio` GitHub (no local clone): `src/backend.cpp`, `src/foldermodel.cpp` — directory reading, three view models
- `folio`: `src/previewer.cpp`, `src/MediaPreview.qml`, `src/PdfPreview.qml` — preview pipeline
- `folio`: `src/fileops.cpp` — copy/move/delete/trash, conflict handling
- `folio`: `src/plugins.cpp`, `docs/plugins.md` — external-command plugin architecture
- `folio`: `src/chooser.cpp` — xdg-desktop-portal file chooser
- `folio`: `src/thumbnails.cpp` — freedesktop thumbnail cache
- `folio`: `bin/build`, `CMakeLists.txt` — build system (reference only)

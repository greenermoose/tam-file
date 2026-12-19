# Ideas from Folio

## What it is

Omarchy's file manager, built in C++ and Qt Quick. It is MIT licensed,
maintained by `omacom` (primarily `dhh`), and known for a keyboard-first
three-view layout (columns, list, grid), Space previews, a sidebar with
pinned folders and tailnet machines over SFTP, a split-window mode, and a
plugin system based on external commands. Source:
<https://github.com/omacom/folio>. No local clone is listed in `sources`;
these are starter notes from the GitHub README and file listing (main branch,
571 commits) checked against source before acting.

## Ideas worth taking

- **Three views: columns, list, grid** — adopt (PH01, 0.1.0). The column
  view mirrors Miller columns; list and grid add density and preview
  options. Ctrl+1/2/3 switching is a clean, discoverable binding.
- **Space previews for images, video, audio, PDFs, text, Markdown,
  archives** — adopt (PH04, 0.4.0). Full-size preview window, cancellable
  when cursor moves; `tam_exec` can run external renderers with text
  fallbacks.
- **Sidebar with Home, Pinned, Recents, Trash, Drives, Tailnet (SFTP)** —
  consider (PH05, 0.5.0). Pinned folders shared with GTK file dialogs is a
  nice integration; Trash with restore and tailnet machines over SFTP are
  valuable but need GVfs/FUSE at the OS layer, not built into tam-file.
- **Right-click menu: open with, rename, duplicate, compress, share,
  delete** — adopt (PH03-PH05, 0.3.0-0.5.0). Copy/paste with other apps,
  no-overwrite safety, and share entries (Dropbox, Taildrop, LocalSend)
  map to tam-file's external-tool delegation; compress and duplicate are
  file operations for P03.
- **Split window (Ctrl+Alt+N) for moving between folders** — adopt (PH05,
  0.5.0). Dual-pane workflow fits multi-tab workspace; a split view is a
  natural extension of tabs.
- **External-command plugin system** — adopt (PH04, 0.4.0). Plugins are
  folders with a manifest and executables; Folio runs commands and reads
  JSON, never loading plugin code. This matches tam-file's delegation to
  `fd`/`rg`/`fzf`/`zoxide` and keeps the C17 binary small.
- **File chooser portal (`folio chooser`) for xdg-desktop-portal** — adopt
  (PH05, 0.5.0). `--chooser-file` picker mode is planned; Folio's portal
  implementation (with `folio-chooser` app ID, floating window sizing)
  is a reference for Tamlinux integration.
- **Shared thumbnail cache via `~/.cache/thumbnails`** — adopt (PH04,
  0.4.0). Thumbnails made on demand, shared with other apps; tam-file can
  use the same freedesktop thumbnail spec.
- **Per-folder sort and view persistence** — consider (PH02, 0.2.0).
  Folio remembers view mode and sort per folder; tam-file's INI config
  can store this.
- **Type-to-filter here, `/` to search below** — adopt (PH02/PH04).
  The README separates "show only what matches here" (typed name) from
  `/` "search here and below". That split is exactly tam-file's Find
  (visible entries) vs Filter distinction, with recursive results as
  the PH04 Panelize-style list; naming the two gestures differently
  stops a filtered-hidden file looking deleted.
- **List view opens folders in place as a tree** — consider (PH04,
  0.4.0). Expanding in place keeps context without a navigation jump;
  in tam-file this is a preview-pane or overlay treatment, not a
  second navigation model, and must stay read-only until selection
  semantics are settled (synthesis, second trial).
- **`?` opens every other shortcut** — consider (PH05, 0.5.0). A
  cheat-sheet overlay is the GUI form of tam-file's planned which-key
  overlay; discoverability without a manual, on a VT too.
- **Chooser details worth copying** — adopt (PH05, 0.5.0). Save dialogs
  pre-select the name to save under (extension only), app-supplied
  filters sit by the view buttons, and the dialog states plainly what
  it leaves out (app-specific choices keep their defaults). tam-file's
  `--chooser-file` contract should publish the same exclusions.

## Things to avoid

- **C++ and Qt Quick dependency** — reject. tam-file is pure C17 with
  `libtam` only; a Qt dependency contradicts the static-link, zero-
  external-library design.
- **GUI-only, no Linux VT support** — reject. Folio targets Wayland/X11
  graphical environments; tam-file must be usable on `TERM=linux` and
  modern terminals alike (decided in ROADMAP.md).
- **Background crawling or indexing** — reject (already avoided). Folio
  reads folders only when opened; tam-file's incremental scanner (P02)
  follows the same principle.
- **Built-in GVfs/SFTP mounting in the file manager** — reject. Remote
  filesystems belong at the OS layer (FUSE, sshfs) or in external tools;
  tam-file delegates to `mount`/`sshfs` commands, not a VFS abstraction.
- **Plugin manifest with polling and section/view hooks** — reject as a
  built-in framework. Folio's plugin system is richer (polling, sidebar
  sections, views, details column); tam-file's needs are met by external
  command delegation (P04) and user keymaps (P05), not a plugin framework.
- **Internationalization via Omarchy language codes** — reject. Tamlinux
  uses its own locale handling; folio's i18n catalog approach is tied to
  Omarchy's language codes.

## Where to look

- `src/backend.cpp`, `src/foldermodel.cpp` — directory reading, sorting,
  and the three view models (columns, list, grid).
- `src/previewer.cpp`, `src/MediaPreview.qml`, `src/PdfPreview.qml` —
  preview pipeline, cancellable jobs, external renderers.
- `src/fileops.cpp` — copy/move/delete/trash operations, conflict handling.
- `src/plugins.cpp`, `docs/plugins.md` — external-command plugin
  architecture, manifest schema, polling, actions, details.
- `src/chooser.cpp` — xdg-desktop-portal file chooser implementation.
- `src/thumbnails.cpp` — freedesktop thumbnail cache integration.
- `bin/build`, `CMakeLists.txt` — build system (for reference only; tam-file
  uses Make).

## Evidence

- Grade: **docs-read** (checked 2026-12-19). The upstream README was
  read this run (raw `README.md` on `main`: three views, Space previews,
  sidebar, right-click actions, split, plugins, chooser, key table,
  C++/Qt Quick, MIT); the repo page was also fetched. No local clone:
  `sources` lists none, and per-file claims above (backend, previewer,
  fileops, plugins, chooser, thumbnails) rest on the earlier
  file-listing pass (571 commits) — starter notes to re-check against
  source before acting on any one of them, per `README-ideas`.
- Gaps: commit count and per-file behaviour not re-verified this run;
  no runtime testing. Folio is a GUI-boundary reference for tam-file,
  not one of the 83 terminal programs in the 2026-12-19 survey.

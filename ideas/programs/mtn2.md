# Ideas from MTN2 (Modern Terminal Navigator 2)

## What it is

- **Maintainer:** Laex (GitHub handle).
- **Language/runtime:** Object Pascal/Delphi (FireMonkey, Skia canvas)
  for the GUI window; true `mtn2-tui` terminal and SDL2 window on
  Linux (README). CSV notes Rust for a WASM plugin target.
- **Licence:** MPL-2.0 (README badge inspected this run).
- **Status/version:** active; releases in 2026 per CSV, package formats
  .deb/.rpm/.tar.gz named in README. Exact version not verified here.
- **Repo:** https://github.com/Laex/MTN2
- **Layout:** dual panels with tabs; text UI rendered on a virtual
  character grid in a GUI window (Windows), real terminal on Linux;
  built-in terminal tabs, viewer/editor, archives, network panels.
- **Size/startup:** not project-reported in sources inspected. README
  claims search streams "up to 50,000 results straight into a panel"
  — project-reported, unbenchmarked here.

## Ideas worth taking

- **Real terminal tabs inside the manager — consider (PH06).** ConPTY
  tabs (cmd/PowerShell/WSL/SSH) where TUI programs run "as in a regular
  terminal" is the strong form of mc's subshell. Tamlinux analogue is
  a tam-last/tam-clam handoff (PH06 contracts), not an embedded
  terminal emulator in tam-file.
- **Everything-is-a-folder, with streamed results — consider
  (PH04/PH06).** Archives/SFTP/FTP/WebDAV/S3/Docker/Android as panels,
  background copy/move/delete jobs, large files streamed. Transfer as
  mounted/archive views + worker jobs; do not reimplement backends.
- **Command palette with explanations (Shift+F9), F1 context help,
  key hints in new situations — adopt (PH05, 0.5.3).** "Nothing to
  memorise" is the which-key goal stated early: findable commands,
  keys shown beside names, hints at the moment of need.
- **Lua macros + native/WASM plugins — consider as seam design
  (PH06).** Three plugin kinds in one manager is a useful map of
  trust levels. tam-file's seam stays INI + quoted `tam_exec` commands
  (PH04/PH06); if scripting ever comes, Lua 5.5-written/5.4-compatible
  is the Tamlinux rule — WASM plugins are out.
- **Two-way folder sync carrying deletions — reject-by-default,
  consider only with a plan screen (PH03+).** Sync that propagates
  deletes is exactly what tam_fs_tree no-follow/no-overwrite safety
  must gate behind an explicit, listed plan.
- **Themes named for ancestors (Far/Norton/Midnight/Total) — consider
  (PH05).** Familiar colour schemes lower switching cost; ship as
  `theme.ini` presets, colours only.

## Things to avoid

- **Delphi/FireMonkey/Skia build chain — reject.** Cannot enter a
  C17 zero-deps build; AI-assisted development noted in CSV listing
  also means README claims need extra scepticism, not adoption.
- **GUI-window-rendered text grid as the Linux story — reject.**
  tam-file's first-class surface is the VT/`TERM=linux` terminal;
  `mtn2-tui` is the part worth noting, not the Skia grid.

## Where to look

- README (raw): https://raw.githubusercontent.com/Laex/MTN2/master/README.md
  — Why MTN2, quick-start keys, platform split.
- `docs/FEATURES.md`, `CHANGELOG.md` (linked in README; not opened).

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch (truncated; claims above are in fetched text).
  No source read, no run test.
- Unverified: version/date, plugin quality, 50k streaming performance.

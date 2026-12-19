# Ideas from FAR Manager

## What it is

The active text-mode Windows orthodox file manager: begun by Eugene
Roshal (1996–2000), continued by the Far Group from 2000. C++ with Lua
macro/plugin scripting. Its plugin API pioneered the OFM plugin model:
archive and FTP panels are plugins, there is a temporary panel, Lua
macros reach near the full plugin API via LuaFAR, and configuration is
portable SQLite. The Linux fork `far2l` is a separate survey row.

- Era: 1996–present (active).
- Maintainer/vendor: Eugene Roshal, then Far Group.
- Language/platform: C++; Lua for macros/plugins; Windows text mode.
- Licence: BSD-3-Clause (CSV; history/licence secondary per CSV notes,
  repository README primary).
- Status: active.
- Repository: `https://github.com/FarGroup/FarManager`.

## Ideas worth taking

- **Lua-scriptable manager — adopt.** FAR is the closest historical
  precedent for a Lua-scriptable orthodox manager: macros with access
  to the plugin API, not just keystroke playback. For tam-file that
  means Lua 5.5 (written 5.4-compatible) as the config and user-command
  seam, with the INI file holding keymap and simple preferences — the
  same split, at terminal scale.
- **Temporary panel — adopt.** A panel that is a saved, operable
  snapshot of a file set (search results, a tagged collection) rather
  than a real directory. It is the tam-file answer to "show me those
  files again": read-only first, actions through `tam_fs_tree` checks,
  discarded like a buffer, never written to disk as state.
- **Plugins as panels (archives, FTP) — consider.** FAR made archive
  and network browsing ordinary panels via plugins. tam-file should
  hold the same seam (a pane backend) without FAR's Windows plugin
  ABI: built-in or Lua-called helpers, on a 24-row screen, with
  non-blocking operations and visible cancel.
- **Portable configuration — consider.** FAR's portable SQLite config
  proved users move setups between machines. tam-file's INI files serve
  the same human purpose more simply; the lesson is that config must be
  a plain, inspectable file a user can copy, never a binary blob.

## Things to avoid

- **Windows runtime and plugin ABI — reject.** Win32 console assumptions
  and the FAR plugin binary interface cannot run on `TERM=linux`.
  Study the LuaFAR API surface as a design document, not as code.
- **Unbounded macro power without a sandbox story — reject.** Macros
  with full API access are powerful and dangerous. tam-file's Lua seam
  should grow capabilities explicitly, with destructive operations
  confirming and revalidating paths every time.

## Where to look

- Repository README at `https://github.com/FarGroup/FarManager`
  (primary, per CSV verification notes).
- LuaFAR documentation for the macro API surface; `far2l` notes in the
  research file for the Linux port's TTY/backend ladder.

## Evidence

Docs-read (README) plus secondary history, dated 2026-12-19. Source:
historical row of `ideas/linux-file-managers-2026-12-19.csv`. Gaps:
release recency and licence history rest partly on Wikipedia per the
CSV; no source tree was compiled or run for this report.

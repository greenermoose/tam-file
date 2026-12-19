# Ideas from Total Commander

## What it is

Christian Ghisler's Windows orthodox file manager (with an Android
version), in development since 1993 and still active (11.x per CSV):
Object Pascal (Delphi; Lazarus for the 64-bit build). Its signature
features are the multi-rename tool, a typed plugin taxonomy
(WCX packers, WDX content, WFX filesystem, WLX listers), FTP/SFTP and
archive handling. A flagged Windows/GUI boundary case — influence only.

- Era: 1993–present (active, 11.x).
- Maintainer/vendor: Christian Ghisler.
- Language/platform: Object Pascal (Delphi/Lazarus); Windows, Android.
- Licence: shareware (Windows) / freeware (some platforms).
- Status: active.
- Repository: none found (proprietary).

## Ideas worth taking

- **Multi-rename tool — adopt.** Total Commander's rename-many-files
  tool (patterns, replacements, counters, preview) is the single most
  stealable feature in this category. tam-file's version: build the
  full old→new plan, show it as a diff, apply through `tam_fs_tree`
  revalidation only on confirm. This is Dired's writable buffer with
  guardrails, and it earns its screen time at 24 rows because the
  plan must be reviewable before anything moves.
- **Typed plugin taxonomy — consider.** Splitting extensions by kind
  (packer, content, filesystem, lister) is a better contract than "a
  plugin can do anything". tam-file can hold the same seam cheaply:
  opener rules (by type), pane backends (filesystem), previewers
  (lister) as distinct INI/Lua sections, each with its own failure mode.
- **One-developer longevity — consider.** Thirty years of one maintainer
  keeping keystrokes stable is a product lesson: compatibility is a
  feature users pay shareware for. tam-file's shared keymap should be
  treated the same way — additions, not silent remappings.

## Things to avoid

- **Proprietary Windows GUI runtime — reject.** Shareware/freeware
  binaries for Windows and Android cannot be reused, audited or ported
  to pure C17+libtam on `TERM=linux`. Ideas only, explicitly.
- **Plugin ABI breadth — reject.** Four binary plugin types sized for a
  Windows GUI are far more surface than a terminal manager needs.
  Lua user commands plus INI tables cover the same ground with less
  to break.

## Where to look

- Wikipedia (secondary, flagged in the CSV as a Windows/GUI boundary).
- The Double Commander row in the research notes for the open
  reimplementation of this plugin model.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: no primary source or
repository was read; licence split (shareware/freeware) is as recorded
in the CSV; feature claims rest on Wikipedia.

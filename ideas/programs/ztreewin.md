# Ideas from ZTreeWin / ZTreeBold

## What it is

Kim Henkel's (Zedtek Inc.) XTreeGold clone in C, kept alive into the
32/64-bit era by preserving XTreeGold keystrokes exactly: it logs
millions of files, offers the branch (flat) view, searches inside
documents and archives, and runs from a USB/floppy-sized footprint.
ZTreeWin targets Windows; ZTreeBold targets OS/2. Active shareware,
with betas reported into 2026 (per CSV).

- Era: XTreeGold lineage carried from DOS into modern Windows/OS/2.
- Maintainer/vendor: Kim Henkel, Zedtek Inc.
- Language/platform: C (per CSV, from a prototype account); Windows,
  OS/2.
- Licence: shareware / proprietary.
- Status: active shareware (betas into 2026).
- Repository: none found.

## Ideas worth taking

- **Logged disk at scale — adopt.** ZTreeWin's logging of millions of
  files into a flat branch view is XTree's idea matured: scan once,
  then search, filter and bulk-operate across the whole volume. For
  tam-file this is the refurbished-laptop cleanup view — non-blocking
  scan with progress and cancel at 24 rows, size sorting, and every
  write revalidated through `tam_fs_tree` because a log goes stale.
- **Search inside documents and archives — consider.** Extending the
  logged-disk search into file contents and archive members is real
  leverage on old machines drowning in unnamed downloads. Keep it a
  named, cancellable job kind with its own result listing (the
  temporary-panel pattern), never a silent background indexer.
- **Keystroke compatibility as a feature — consider.** Thirty years
  of users' muscle memory is why ZTreeWin exists. tam-file's version
  is not XTree's keymap, but the principle: the shared keymap changes
  additively, INI-remappable, so a volunteer's habits survive upgrades.

## Things to avoid

- **Windows/OS/2 shareware runtime — reject.** Proprietary binaries
  for Windows and OS/2 cannot enter a pure C17+libtam `TERM=linux`
  program. Ideas only, explicitly.
- **Floppy-footprint marketing as a budget — reject.** "Runs from a
  floppy" is a reported claim, not a measured budget. tam-file should
  state and test its own size/RSS/startup numbers rather than inherit
  anyone's slogan.

## Where to look

- Wikipedia and the Zedtek site (secondary, per CSV; C language from a
  prototype account).

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv`. Gaps: no primary manual or
repository was read; language attribution is second-hand; beta activity
into 2026 is as recorded in the CSV, not independently verified here.

# Ideas from rover

## What it is

- **Maintainer:** `lecram` (real name not verified this run).
  **Language:** C with curses. **Licence:** Public Domain (README
  "Copying" section and man page read this run). **Status:**
  dormant; man page dated 2020-06-04 (rover 1.0.1), repo update
  Jan 2023 per survey.
- **Repo:** <https://github.com/lecram/rover>
- **Layout:** multi-tab single panel — always ten tabs (0–9),
  exactly one visible, tab number top-right, CWD at top;
  vi-like `hjkl`, opens in `$PAGER`/`$EDITOR`, shell in cwd.
- **Size:** no byte/RAM claim found. The man page states rover
  “will not use or create any external file during its execution,
  except when asked” (`--save-cwd`/`--save-marks`) — a hygiene
  claim, not a footprint claim.
- **Grade for tam-file: B — tabs-by-number, save-cwd and
  creates-no-files hygiene are directly usable; config.h-only
  configuration is the deal-breaker.** Public-domain C: code may
  be consulted freely, unlike most of this category.

## Ideas worth taking

- **Ten fixed tabs, digits 0–9, one visible — adopt (PH05).**
  Tam-file PH05 already plans tabs 1–9 with per-tab state
  (0.5.0); rover's fixed ten with the active number always shown
  is the same design with the display rule spelled out: the
  current tab identity costs one character at top-right and is
  never hidden at narrow widths. Startup seeding (tab 0 = `$HOME`,
  args fill tabs 1–9, rest start at parent cwd, invalid paths
  fall back to `$HOME`) is a complete, copyable spec for
  `tam-file dir1 dir2` invocation.
- **`--save-cwd` / `-d FILE` cd-on-exit — adopt (PH02).**
  Writing the last visited path to a file before exit is
  tam-file's planned `--cwd-file` (0.2.3) in its simplest form;
  rover confirms the file contract needs no shell cooperation
  beyond `cd "$(cat file)"`. Note the man page also offers
  `--save-marks` (append marked paths): consider whether PH05's
  `--chooser-file` should likewise be able to emit the *marked
  set*, not just one path — but only on explicit request.
- **Creates no external files by default — adopt as hygiene
  rule (PH01–PH03).** No cache files, no state files, no
  selection file unless the user asked for one. This is the
  positive form of the nnn `.selection` rejection: session state
  lives in memory; anything written to disk is named on the
  command line by the user.
- **Env-overridable external programs (`VISUAL`, `ROVER_VISUAL`,
  `$RVSEL` for user commands) — consider (PH04/PH06).** A
  `TAMFILE_*`-style prefixed override that does not collide with
  the global environment is a neat INI-adjacent seam: defaults
  in `tam-file.ini`, one-run overrides in the environment,
  `$EDITOR`/`$PAGER` respected underneath. User commands receive
  the selection via `$RVSEL`-like variable; tam-file version
  must show the expanded command first (PH03 task model).
- **Shell spawn in current directory — consider (PH02).** A
  “shell here” action that opens `$SHELL` in the tab's cwd makes
  the manager a good neighbour to `tam-clam` without owning a
  subshell (PH06 handoff contracts cover the fuller version).

## Things to avoid

- **`config.h` recompile-only configuration — reject.** Keys and
  colours change only by editing `config.h` and rebuilding
  (README "Configuration"). Tam-file uses INI (`tam_ini`, PH01)
  and a user-loadable `keymap.ini` (PH05); rebuilding to rebind
  a key is disqualifying for a daily-use tool.
- **Unbounded fixed-tab assumption at 24 rows — consider, don't
  copy blindly.** Ten tabs are fine because only one renders;
  tam-file must still show *which* tab and its directory within
  40 columns (compact `[2/3]`-style indicator), or tabs become
  invisible state — the exact failure the nnn report warns about.
- **Vi-like defaults as the built-in map — reject.** `hjkl`
  movement already coincides with tam-idol's PH02 map, but
  rover's full vi chord set does not become tam-file's default;
  vim chords stay a user `keymap.ini` option (PH05).

## Where to look

- Man page (tabs, entries, options, creates-no-files):
  `raw.githubusercontent.com/lecram/rover/master/rover.1`
- README (configuration limits, public-domain licence):
  `raw.githubusercontent.com/lecram/rover/master/README.md`
- <https://github.com/lecram/rover>

## Evidence

- **docs-read**, 2026-12-19: man page and README both read from
  the repo. Licence (public domain) and tab/save-cwd semantics
  are stated in both primary documents.
- Gaps: no C source read this run (public domain would permit
  it), no build/run. Status dates are survey-secondary.

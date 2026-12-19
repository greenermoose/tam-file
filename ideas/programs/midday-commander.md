# Ideas from Midday Commander

## What it is

- **Maintainer:** Konstantin Goncharuk (CSV/LinuxLinks; README fetched
  this run names the project `mdc`, binary `mdc`).
- **Language/runtime:** Go 1.21+ (README build section).
- **Licence:** CSV records MIT; not stated in the README inspected
  this run — unverified here.
- **Status/version:** active-looking releases for macOS/Windows/Linux,
  Homebrew tap, Cloudsmith .deb/.rpm hosting (README). No version
  number verified in fetched text.
- **Repo:** https://github.com/kooler/MiddayCommander
- **Layout:** dual panels with independent navigation/selection; left
  panel starts in cwd, right in home; Tab switches; tabs are pane
  *pairs* (Ctrl-N).
- **Size/startup:** "single binary, no runtime dependencies" is
  project-claimed in README; no size/RSS figures given — none claimed
  here beyond that wording.

## Ideas worth taking

- **Archive browsing as virtual directories — consider (PH04).**
  ZIP/TAR/7z/RAR/GZ/BZ2/XZ/LZ4 entered like directories. tam-file
  should get read-only archive panels via external tools/`tam_exec`
  in PH04, with zip-slip-style path validation, not a Go archive lib.
- **SSH/SFTP panel in either pane — consider (PH06).** Backend per
  pane (here: local or SSH) matches adbtuifm's lesson. PH06 route:
  mounted sshfs or `tam_exec` seam, explicitly not a built-in VFS.
- **cd-on-exit via `-r` — adopt (PH02/PH05).** `mdc -r` prints the
  active panel path on exit for a shell wrapper (`mdcd`). Same seam
  as tam-file's `--cwd-file` (PH02): stable contract, shell cooperates.
- **TOML themes with live preview (Ctrl-T) — consider (PH05).**
  Browsing themes with instant preview is good `theme.ini` UX; keep
  format INI and never let a theme change bindings/layout.
- **Every key remappable via config — adopt the principle (PH05).**
  README: configurable keybindings in `config.toml`. tam-file's form
  is `keymap.ini` over the shared tam-idol default.
- **Quick view follows cursor in other pane (Ctrl+Q, read-only) —
  consider (PH04).** The mc quick-view idea, cursor-following and
  read-only: safe default for preview without surrendering a pane.

## Things to avoid

- **Go single-binary stack — reject for tam-file.** C17/libtam only;
  "no runtime deps" still means a Go runtime image.
- **Copy-path picker / clipboard variants as core scope — defer.**
  Shift+F5 path-variant picker is a nicety; PH03 selection and the
  chooser contract (PH05) come first.
- **TOML config formats — reject format, keep principle.** INI only.

## Where to look

- README (raw): https://raw.githubusercontent.com/kooler/MiddayCommander/master/README.md
  — Features list, `-r` cd-on-exit snippet, install routes.

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch (fetched text truncated mid-README; claims
  above fall in the fetched portion). No source read, no run test.
- Unverified: licence, version/activity cadence, archive/SSH quality.

# Ideas from fm.awk

## What it is

- **Maintainer:** `huijunchen9260` (handle only). **Language:**
  AWK plus a shell wrapper. **Licence:** GPL-3.0-or-later per
  Gentoo metadata in the survey; licence file not read this run,
  treat as unverified. **Status:** experimental, v1.3 packaged in
  Gentoo per survey; upstream activity unverified.
- **Repo:** <https://github.com/huijunchen9260/fm.awk>
- **Layout:** single listing with toggleable preview pane
  (`v` toggles, `<`/`>` adjust ratio), numbered entries
  (`[num]`, `[num]+G`), search (`/`), command-line mode (`:`).
- **Size:** no size/RAM claim in the README read. It is a script;
  “almost entirely AWK yet ranger-like” is the project's framing.
- **Grade for tam-file: C — one good command-mode idea (`{}`),
  otherwise reject.** AWK is not the Tamlinux scripting seam and
  the ueberzug preview is X11-era.

## Ideas worth taking

- **`:cmd {}` per-selection command mode — consider (PH03/PH05).**
  In command mode, `{}` expands to the selected files and the
  command runs per item; `><` enters a destination-choosing mode.
  This is the shell-composition seam made explicit: the user
  types the verb, the manager supplies the reviewed selection as
  quoted arguments. Tam-file analogue (PH03 task model/PH05
  chooser): a compose action where `{}`-style expansion is
  visible in the line before anything runs, executed through
  the worker queue with progress/cancellation, mutations only
  via `tam_fs_tree`.
- **Numbered-entry jumping (`[num]`, `[num]+G`) — consider
  (PH02).** Same lesson as clifm ELNs: digits name visible
  entries, `[num]G` pages. Cheap to add to a tam-idol binding
  set and useful at 24 rows; must not collide with PH05 tab
  numbers 1–9, so scope it to the listing (e.g. only while the
  list has focus, or a prefix key).
- **Cd-on-exit by command substitution — adopt as contract
  (PH02).** `cd $(fm.awk)` needs no shell function; tam-file's
  `--cwd-file` (0.2.3) plus stdout-path options should likewise
  work when pasted into any shell rc. The shell-integration doc
  must show the one-liner, not a required wrapper function.
- **Last-path/history files — consider, with suspicion (PH02).**
  Remembering the last directory across runs is ordinary; fm.awk's
  `LASTPATH` file is the minimalist form. Tam-file's per-folder
  view/sort persistence (0.2.1) already covers the useful part;
  a global last-path file adds little and risks stale-state
  confusion between instances.

## Things to avoid

- **AWK as the implementation — reject.** Tam-file is C17+libtam;
  Tamlinux scripts are Lua 5.5, and AWK TUI code would be neither.
  The `{}` idea ports; the language does not.
- **Editing the script header to configure — reject.** fm.awk
  config lives in a “Configuration” section at the top of the
  script. Tam-file uses INI files via `tam_ini` (PH01), editable
  in `tam-edit` without touching program text.
- **ueberzug image preview — reject.** X11 overlay previews fail
  on Wayland/VT; PH04 gates images on tam-last capability with
  text fallback.
- **GPL-3.0 code reuse without licence verification — reject.**
  Read the actual licence file before borrowing even a snippet;
  survey metadata is not a licence.

## Where to look

- README (key bindings, preview, configuration header, cd-on-exit):
  `raw.githubusercontent.com/huijunchen9260/fm.awk/master/README.md`
- <https://github.com/huijunchen9260/fm.awk>

## Evidence

- **README-only**, 2026-12-19: README read from the repo.
- Gaps: licence file not read (Gentoo metadata via survey only),
  no AWK source read, no run. Feature claims (preview, bulk
  selection, completion) are documented, not observed.

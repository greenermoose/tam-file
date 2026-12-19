# Ideas from adbtuifm

## What it is

- **Maintainer:** darkhz (handle only, from repo).
- **Language/runtime:** Go, Bubble Tea-family TUI (project README).
- **Licence:** not stated in the README inspected this run; CSV records MIT — unverified here.
- **Status/version:** "work in progress", tested only on Linux per README; release count/date not verified this run.
- **Repo:** https://github.com/darkhz/adbtuifm
- **Layout:** two panes, each independently switchable between local and ADB
  Android device; top-down or right-left layout toggle and pane swap.
- **Size/startup:** not project-reported in sources inspected; none claimed here.

## Ideas worth taking

- **Each pane can switch its backend — consider (PH06).** A pane is a
  location plus a backend (local/ADB), not a hardcoded disk. For tam-file
  that generalises cheaply: the same pane should later hold local,
  archive, or sshfs-mounted views without a layout change. Keep it as a
  pane property, not a VFS layer (PH06 rules out a VFS abstraction).
- **Operations as a first-class screen — adopt (PH03, 0.3.1).** Transfers
  can be monitored and cancelled on a separate operations page (`o`).
  This matches the planned task-manager overlay: long copies must be
  visible, cancellable, and off the navigation path. Cancel must reach
  the worker, unlike goful's quit-to-cancel.
- **Selections editor — consider (PH03, 0.3.0).** Multiselection is an
  editable list (`S`), separately from inverse/all (`a`/`A`). A visible,
  editable selection fits tam-file's cross-directory register plan and
  makes accidental marks inspectable before a destructive operation.
- **Foreground/background command toggle — consider (PH03).** Commands
  run on device or locally, fore- or background. The transferable idea
  is explicit user choice of blocking, not ADB itself.
- **Layout toggle for narrow screens — consider (PH05).** Top-down vs
  side-by-side and pane swap acknowledge 24-row VTs and narrow tiles.
  tam-pane tiles make this worth a manual toggle, defaults aside.

## Things to avoid

- **Go/Bubble Tea stack — reject.** tam-file is pure C17 + libtam with
  zero external deps; only the interaction ideas transfer.
- **ADB device surface as core scope — reject for now.** Phone handling
  belongs behind a mounted/device seam (PH06), not in the default build.
- **Paste variants that duplicate silently — reject.** `p` vs `P`
  (duplicate / don't duplicate) must not be the only guard; tam-file's
  no-overwrite conflict list (PH03) comes first.

## Where to look

- README (raw): https://raw.githubusercontent.com/darkhz/adbtuifm/master/README.md
  — features, flags `--remote/--local`, and the full keybinding table.
- Research row: `ideas/linux-file-managers-2026-12-19.csv` (adbtuifm).

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream README
  above via web_fetch. No source read, no run test.
- Unverified: licence, current release/activity, Go module deps, and
  whether pane backend switching still works as described.

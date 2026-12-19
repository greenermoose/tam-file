# Ideas from sfm (simple file manager)

## What it is

- **Maintainer:** afify (GitHub handle).
- **Language/runtime:** C, pthreads; Linux inotify / BSD kqueue event
  notification (README inspected this run).
- **Licence:** CSV records ISC; the README fetched this run shows only
  a FOSSA badge, no licence text — unverified here.
- **Status/version:** not verified this run (README gives install-from-
  latest-release instructions, no version in fetched text).
- **Repo:** https://github.com/afify/sfm
- **Layout:** dual pane, bookmarks, open-by-extension, bottom status
  bar, search. Inspired by vifm and noice; suckless philosophy.
- **Size/startup:** "no dependencies" is project-claimed; README shows
  a `perf stat` invocation but no figures — no numbers claimed here.

## Ideas worth taking

- **Event-driven refresh, no timers — adopt (PH02/PH03).** inotify/
  kqueue read by pthreads, "no timers": the directory view updates
  because the kernel said so, costing nothing at idle. tam-file's
  scanner/worker design (PH02/PH03) should prefer inotify watches
  plus manual rescan over polling loops — battery and CPU both win.
- **Dual-pane minimalism as a scope discipline — consider (PH06).**
  sfm proves the orthodox core (two panes, bookmarks, search, status
  bar) fits in a suckless-sized C program. Useful counterweight when
  PH04/PH06 tempt feature growth: every addition needs a phase home.
- **Open-by-extension table — adopt (PH02, 0.2.3).** MIME/extension
  dispatch to openers is already tam-file's planned opener-rule work;
  sfm is a minimal precedent for keeping the table small and explicit.
- **Compile-time config (`config.h`) — consider only as a caution.**
  Recompile-to-configure keeps sfm fast (README claims), but tam-file
  chose runtime INI so Fred can retune keys/theme without a rebuild.
  Note the trade-off; do not adopt the mechanism.

## Things to avoid

- **Vim-like keys as the only dialect — reject as default.** README
  lists vim-like bindings. tam-idol shared keymap is tam-file's
  default; vim chords remain a user `keymap.ini` option (PH05).
- **Patches-repo extensibility — reject.** Customisation via a second
  repo of patches (`sfm-patches`) is compile-time config's cousin;
  tam-file uses INI + hooks.
- **Assuming inotify everywhere — caution (PH02).** Watches must
  degrade to rescan-on-action where watches are unavailable (network
  mounts, huge trees); events are an optimisation, not correctness.

## Where to look

- README (raw): https://raw.githubusercontent.com/afify/sfm/master/README.md
  — Description list (inotify/kqueue/pthreads/no timers), Configuration.
- `man sfm` (referenced in README; not fetched this run).

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch. No source read, no run test, no `perf` figures
  reproduced — README prints none.
- Unverified: licence, version/activity, dependency claim in practice.

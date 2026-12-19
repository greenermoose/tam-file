# Ideas from fff

## What it is

- **Maintainer:** Dylan Araps. **Language:** Bash (coreutils only).
  **Licence:** not verified in sources read this run (survey CSV
  also leaves it unverified). **Status:** unmaintained per
  surveys; README still presents releases/Travis badges.
- **Repo:** <https://github.com/dylanaraps/fff>
- **Layout:** single-pane bash TUI, vim keys, smooth scrolling,
  as-you-type search, file-picker mode for vim/neovim, `xdg-open`
  integration, `LS_COLORS` support.
- **Size:** no binary-size claim (it is a script); "Fucking Fast"
  is the project's name/branding, not a measurement. Bash startup
  and per-keypress fork costs are unmeasured here.
- **Grade for tam-file: C− — one transferable seam (picker mode),
  otherwise a proof-of-concept, not a reference.** Same author as
  dfm/shfm; dfm is the serious version of this idea.

## Ideas worth taking

- **Picker mode for other programs — consider (PH05).** fff runs
  inside vim/neovim as a file picker (`fff.vim`) and prints a
  choice back. Tam-file's `--chooser-file` (PH05, 0.5.2) is the
  same seam facing `tam-edit`/`tam-clif` and editors generally:
  a stable stdout/file contract, no plugin protocol. fff shows
  demand for the seam from editor users.
- **A whole manager in a script as a scepticism check —
  consider (PH01).** fff (and shfm/fml) prove the *interaction
  model* needs little machinery. Use them in review as the
  null hypothesis: any tam-file feature that a bash script does
  nearly as well must justify its C17/libtam cost. This argues
  for keeping PH02's MVP to navigation, filtering and opening,
  and deferring chrome.
- **`LS_COLORS` respect — consider (PH02/PH05).** Honouring the
  user's existing colour database instead of inventing a theme
  is cheap in INI terms: an optional "use LS_COLORS" switch in
  `theme.ini`, off by default, VT-safe when colours are absent.
  Small, but it is the kind of interop Fred's existing setup
  already expects from `ls`.

## Things to avoid

- **Bash as the implementation language — reject.** Tam-file is
  pure C17 on libtam (PH01). Bash TUI per-keypress costs, quoting
  hazards with hostile filenames, and no `tam_fs_tree` safety
  (symlink/cross-filesystem rules) disqualify fff as more than a
  demo. No Python-style script exception applies either: Tamlinux
  scripts are Lua, and this is not a script slot.
- **Smooth scrolling by redraw — reject.** Flicker and bandwidth
  on `TERM=linux`; dfm's partial rendering is the correct model.
- **Unverified licence as a borrowing source — reject until
  checked.** Do not copy text/code from fff into any repo without
  confirming a licence file first.

## Where to look

- README (features, cd-on-exit setup, vim picker, keybindings):
  `raw.githubusercontent.com/dylanaraps/fff/master/README.md`
- Companion picker: <https://github.com/dylanaraps/fff.vim>

## Evidence

- **README-only**, 2026-12-19: README read from the repo.
- Gaps: licence not found in the README read; no source read, no
  run. Unmaintained status is from survey/secondary listings, not
  a statement in the README itself.

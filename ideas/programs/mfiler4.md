# Ideas from mfiler4

## What it is

- **Maintainer:** ab25cq (handle only).
- **Language/runtime:** C with ncursesw, readline, oniguruma regex,
  and the embedded xyzsh shell-scripting language (README/deps list).
- **Licence:** CSV and GitHub API probe this run both give MIT
  (API `spdx_id: MIT`); licence file itself not opened.
- **Status/version:** dormant — GitHub `pushed_at` 2013-12-29 (API
  probe this run); CSV records 1.3.1. No active development expected.
- **Repo:** https://github.com/ab25cq/mfiler4
- **Layout:** two-pane console manager; configuration and automation
  are xyzsh scripts (`~/.mfiler4/mfiler4.xyzsh`), not a config file.
- **Size/startup:** not project-reported in sources inspected.

## Ideas worth taking

- **Embedded shell as the config language — the comparator, consider
  only as a warning (PH05/PH06).** mfiler4 is the direct precedent
  for "the manager is scriptable" — and for its costs: a whole shell
  (xyzsh), its files under `~/.xyzsh/`, macros on C-x, jump/menu
  files. tam-file's seam is deliberately smaller: plain INI plus
  `tam_exec` hooks. Study mfiler4 to know what *not* to grow into.
- **Virtual directory from find/grep — consider (PH04).** README:
  "virtual directory with find or grep". Converges with mc Panelize
  and File Commander's send-results-to-panel: search output becomes
  an operable listing. tam-file version stays read-only first.
- **Wide view/sort modes — consider (PH02).** View/sort variety is
  cheap if it shares one selection model; per-folder persistence
  already in PH02 is the disciplined form.
- **Trashbox directory — consider (PH05).** A manager-owned trash
  (`~/.mfiler4/trashbox/`) is the pre-FreeDesktop form of PH05 trash;
  tam-file should use the XDG spec for interop instead.

## Things to avoid

- **xyzsh/readline/oniguruma dependencies — reject.** Each violates
  zero-external-deps; migemo optionality in README underlines the
  dependency creep.
- **Script-as-config with user dotfiles as code — reject.** tam-file
  config is declarative INI; scripts run opted-in via hooks, visibly.
- **Dormant codebase revival — reject.** 2013 code, `sudo make install`
  to /usr/local by default in README; take the lesson, not the tree.

## Where to look

- README (raw, master branch file `README`):
  https://raw.githubusercontent.com/ab25cq/mfiler4/master/README
  — deps, used-files list (`~/.mfiler4/*`, `~/.xyzsh/*`), options.
- `USAGE.txt`, `CHANGELOG` (named in README; not opened this run).

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch, plus GitHub API metadata (pushed_at, licence
  spdx) probed via curl this run. No source read, no run test.
- Unverified: exact latest version, USAGE details, xyzsh language cost.

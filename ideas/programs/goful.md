# Ideas from goful

## What it is

- **Maintainer:** anmitsu (handle only).
- **Language/runtime:** Go (README; `go install github.com/anmitsu/goful`).
- **Licence:** MIT (README badge/link inspected this run).
- **Status/version:** CSV: created 2021-01-14, 3 releases, older/slower
  pace. Exact latest version/date not verified here.
- **Repo:** https://github.com/anmitsu/goful
- **Layout:** multiple directory windows inside workspaces, in one TUI;
  copy/move default destination is the neighbour directory.
- **Size/startup:** not project-reported in sources inspected.

## Ideas worth taking

- **Neighbour-directory default destination — adopt (PH03).** Copy
  prompts pre-filled with the adjacent window's directory: orthodox
  done well. For tam-file, pre-fill paste destination from the other
  pane/neighbour and show it explicitly before applying (no silent
  target), which also serves the mc "give the second location a job"
  trial.
- **Async queued copies with gauge/bps/ETA — adopt (PH03, 0.3.1).**
  Copies run asynchronously, in queue order, drawing count/size/name,
  percent, gauge, bps and ETA. tam-file's worker queue should surface
  the same fields — and unlike goful, be cancellable (see below).
- **Override dialog `y/n/Y/N` (this/all) — adopt (PH03, 0.3.2).**
  Per-file vs overwrite-all-later is the right granularity, provided
  conflicts are also *listed before* starting (far2l/File Commander).
- **Smart-case regex finder; recursive glob marking — consider
  (PH02/PH04).** Lowercase pattern = case-insensitive, uppercase =
  sensitive (smart-case) is a small, learnable default; `g`/`G` glob
  and recursive-glob marking feed the selection model (PH03).
- **Shell macros `%f/%m/%d2` with quoting variants — consider (PH05).**
  Named placeholders for cursor file / marks / other directory, with
  quoting forms. Transfer only as visible quoted expansion in a
  command preview; never silent shell injection.
- **Windows + workspaces inside one TUI — consider (PH05).** Sets of
  directory windows mirrors Fred's home/business/Rotary sets; PH05
  tabs can carry named workspaces without adopting goful's keys.

## Things to avoid

- **"Customise by editing main.go; no config file" — reject.** README
  points users at `main.go` for keybindings. tam-file uses plain INI
  (`keymap.ini` etc.); recompiling to remap a key fails the VT test.
- **Uncancellable copies — reject.** README: copy "can not interrupt;
  quit the application". PH03 requires cancellation reaching workers.
- **Go runtime — reject.** Stack does not transfer to C17/libtam.

## Where to look

- README (raw): https://raw.githubusercontent.com/anmitsu/goful/master/README.md
  — key table, Copy/Move and Bulk Rename sections, main.go pointer.

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch (fetched text truncated at Bulk Rename;
  key/copy claims above are within the fetched portion). No source
  read beyond README's own description, no run test.
- Unverified: current activity/release recency, layout list details
  beyond the README text fetched.

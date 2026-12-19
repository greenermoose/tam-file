# Ideas from ytree

## What it is

- **Maintainer:** Werner Bregulla.
- **Language:** C (curses).
- **Licence:** GPL-2.0-or-later — the author's page quotes “version 2
  of the License, or (at your option) any later version”, and its
  “New in 2.00” note says the copyright was changed to that. Some distro
  metadata says GPL-2.0-only (CSV flags the conflict); the author's own
  page is the primary source and says or-later.
- **Status/version:** Active; 2.14 dated 2026-11-09 on the author page.
- **Repo:** No public repo found. Source is a tarball from the author's
  homepage: https://www.han.de/~werner/ytree.html
  (`ytree-2.14.tar.gz`, **125 kB** — the one size claim in this category
  that comes with a downloadable artefact behind it).
- **Model:** XTree-style split: directory tree above/beside a file list,
  for browsing filesystems *and archives* (RAR/RPM/TAR/ARC/LHA/ZIP/ZOO,
  7zip/ISO added by 2.10) as if they were directories. Logging,
  tagging, show-tagged-only, hex view/edit, UTF-8 input handling.
  Config via `$HOME/.ytree`; build is `make` + `make install` with a
  per-platform Makefile section.

## Ideas worth taking

- **Tree-first layout at tiny size — adopt as the sizing proof (PH02/
  PH06).** 125 kB of C source, curses, still releasing in 2026: this is
  the long-lived, old-hardware reference. It validates tam-file's bet
  (pure C17 + libtam, 24-row VT) better than any Rust/Go tool here.
  Keep ytree in the PH06 100k-entry hardening comparisons as the
  “does it still feel instant on the Sparc-era laptop?” control.
- **Archive-as-directory — consider (PH04).** Browsing inside
  tar/zip/RPM without extracting is the archive half of synthesis.md's
  VFS proposal, and ytree proves users want it in a tree tool, not just
  a two-pane one. Tam-file's bounded form: read-only archive listing/
  preview via delegated tools (`tar`/`libarchive` through `tam_exec`,
  PH04), list first, extract on explicit action, zip-slip checked.
- **Show tagged files only (2.08) — adopt for the results/group view
  (PH03/PH04).** A flat view of exactly the marked/tagged set, wherever
  its members live, is synthesis.md's “collect then review” made visible.
  Tam-file's frozen register (PH03) plus a read-only group listing is
  the same idea without ytree's whole-volume logging (rejected below).
- **Tree view as a *view*, not the program — consider (PH02 layout).**
  ytree's tree+list is one layout among tam-file's Miller columns.
  Do not replace the adopted three-pane layout (PH01); if a tree pane
  earns space later, it must share the one selection model (synthesis).
- **Per-user config file `$HOME/.ytree` — note, don't copy.** Single
  rc file, honoured for decades. Tam-file's INI trio is the decided,
  documented equivalent; the lesson is only “one obvious config place”.

## Things to avoid

- **Whole-volume logging/crawling as the entry price — reject.** ytree's
  XTree logging habit (inherited by YtreeNova) is precisely the
  background indexing tam-file has decided against. Browse on demand,
  delegate searches to `fd`/`rg` (PH04), keep the UI non-blocking.
- **GPL code reuse — reject by default.** GPL-2.0-or-later code into
  tam-file needs an explicit licence decision recorded in `UPSTREAM.md`;
  ideas-only is the standing rule. The or-later/only metadata conflict
  is one more reason not to improvise.
- **Archive write operations and hex editing in scope creep.** ytree
  does both; tam-file PH04 is read-first previews, PH03 mutations on
  real files via `tam_fs_tree`. In-archive writes wait for a safety
  story, if ever.
- **Accepting the tarball as a supply chain without pinning.** No repo,
  no tags, no signatures seen here: any trial (PH06 comparisons) must
  pin the 2.14 tarball by checksum first.

## Where to look

- [Ytree home page](https://www.han.de/~werner/ytree.html) — changelog
  to 2.14, platforms, tarball, licence wording; primary source read
  this run. There is no repo to read instead.
- The 2.14 tarball itself — only after checksum-pinning; not fetched
  or built this run.
- [YtreeNova](ytreenova.md) for what the logging model becomes when
  revived with modern ambitions — and why tam-file declines it.

## Evidence

- **Grade: docs-read (author page)** (https://www.han.de/~werner/ytree.html
  read 2026-12-19; no source read, tarball not fetched, nothing run).
- Licence: author's page (GPL-2.0-or-later) is primary; distro
  GPL-2.0-only labels in the CSV are secondary and conflict — flagged,
  not resolved, and not needed since no code is taken.
- Size (125 kB) and 2.14 date rest on the author page's own listing;
  the tarball behind them was not fetched this run to confirm.

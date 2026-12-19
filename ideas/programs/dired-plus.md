# Ideas from Dired+

## What it is

- **Maintainer / host:** Drew Adams; a single-file Emacs Lisp library
  (`dired+.el`) extending GNU Emacs's built-in Dired (`dired.el`,
  `dired-aux.el`, `dired-x.el`). Host editor: Emacs.
- **Language:** Emacs Lisp, one file, no repository.
- **Licence:** Unknown — the file header snippet inspected this run
  (author, version 2024.10.20) did not show a licence line. Treat
  as *check the header before any reuse*; tam-file takes ideas
  only, so this does not block the notes below, but it blocks any
  code or text borrowing.
- **Status:** Maintained as a single-file library distributed via
  EmacsWiki; search snippet shows Version 2024.10.20, so it is
  current-ish, but no release process exists to date it better.
- **Repo / source:** EmacsWiki download,
  <https://www.emacswiki.org/emacs/download/dired+.el> (the wiki
  page `DiredPlus` returned HTTP 402 this run; see Evidence).
- **Integration model:** Dired, plus *snapshot* listings: a buffer
  built from an arbitrary set of files/holes captured at a moment —
  marked files, search results, recent files/directories — which
  then behaves like an ordinary Dired buffer (mark, copy, rename,
  delete) even though it is not one directory. Snapshots are
  bookmarkable and restorable; listings can be unioned / added to;
  an act-on-all prefix applies a command to every listed file; ops
  recurse into marked subdirectories.

## Ideas worth taking

- **Snapshot / virtual directory for search results — adopt (PH04,
  0.4.2).** This is Dired+'s headline idea and the exact shape
  tam-file needs when `fd`/`rg`/`fzf` results arrive (P04):
  materialise the hit list as an *operable listing* — same marks,
  same open/copy/rename-in-`$EDITOR` verbs as a real directory —
  rather than a dead picker list. Entries are real paths; the
  "directory" is the set. Stale entries (deleted since the search)
  must show as stale, never silently dropped or silently acted on.
- **Bookmarkable snapshots — consider (PH05).** A named, restorable
  file set ("last week's PDFs", "files from rg '*.log'") fits
  PH05's tabs/workspace work: save set + marks, restore later,
  paths revalidated on restore. Keep the on-disk form trivial
  (one path per line, like the `$EDITOR` listing) — no database.
- **Union / add-to listing — consider (PH04).** Adding the current
  directory's marked files into a search snapshot (and vice versa)
  is how ad-hoc sets grow in practice. Deterministic de-duplication
  by canonical path, sorted under the current view's rules.
- **Act-on-all-files prefix — consider (PH03).** Every Dired verb
  already takes the marked set; Dired+ makes "all listed" a
  first-class operand. Tam-file equivalent: select-all / invert
  (planned PH03 0.3.0) covers most of it; an explicit "all in this
  listing" operand matters most for snapshot listings with no
  directory to fall back on.
- **Recursive marked-subdir operations — adopt with guards (PH03).**
  Marking a directory and acting (size, copy, trash) recursing
  into it is table stakes; the Dired+ framing reminds us the
  recursion policy must be *stated in the confirm screen*
  (entry count, total size, symlink and cross-filesystem stops
  per `tam_fs_tree`), never implied.

## Things to avoid

- **Emacs- and bookmark.el-coupled machinery — reject.** Snapshot
  buffers, snapshot commands (`diredp-define-snapshot-dired-commands`),
  and bookmark integration are Emacs buffer objects. Tam-file's
  snapshot is plain data (a path list) rendered by the normal
  listing code; bookmarks are PH05 files, not editor state.
- **Single-file, no-repo distribution as a model — reject (process).**
  Whatever its merits for a personal Elisp library, an untracked
  30-year stream of edits with no licence line visible is not a
  dependency tam-file can reason about. Ideas only; nothing taken.
- **Unbounded feature accretion — reject (scope).** Dired+ extends
  Dired in dozens of directions at once. Tam-file takes exactly
  the snapshot idea into PH04 and leaves the rest; a stand-alone
  C17 TUI at 24 rows cannot absorb general-purpose accretion.

## Where to look (inspected)

- EmacsWiki file header and commentary for `dired+.el`, via search
  snippets of the download URL (author Drew Adams; Version
  2024.10.20; snapshot approaches #1/#2 from the marked set;
  `C-x D R` / `C-x D r` recent-file snapshot listings; compatibility
  GNU Emacs 20.x–26.x+ in an older mirror header).
  <https://www.emacswiki.org/emacs/download/dired+.el>
- Before acting: download `dired+.el` itself and read the
  Commentary (snapshot definition, union commands, act-on-all)
  and the licence header. Do not quote behaviour beyond the
  snippets until then.

## Evidence

- **secondary; README-only equivalent not available** — EmacsWiki
  (`/emacs/DiredPlus` and the `.el` download) returned HTTP 402
  Payment Required to direct fetch this run (2026-12-19). Claims
  above rest on the CSV row plus search-result snippets of the
  primary file header/commentary and a 2024 Emacs bug-mail quote
  of the same commentary. Flagged accordingly: grades are
  *adopt/consider* at idea level, with PH04 implementation gated
  on reading `dired+.el` itself.
- Gaps: licence unknown; exact snapshot-command names beyond
  `diredp-define-snapshot-dired-commands` unverified; no source
  read. This is the weakest evidence base in the category —
  re-inspect before PH04 work starts.
- tam-file lens: pure C17 + libtam stand-alone TUI, not an editor
  plugin; the transferable idea is the operable snapshot listing
  for search results (PH04), realised with plain path lists and
  `tam_fs_tree` safety, stale-entry handling included.

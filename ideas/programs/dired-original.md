# Ideas from Dired (original, 1972)

## What it is

One of the first file managers: a visual directory editor that predates
the orthodox two-pane manager by roughly a decade. Written for ITS at
Project MAC by Dave Lebling (1972), with a SAIL version by Stan Kugell
(c. 1974); standalone Unix versions followed by Mike Lijewski and
Stuart Cracraft. The idea lives on in Emacs Dired, not in this program.

- Era: early 1970s, ITS and early Unix.
- Maintainer/vendor: Dave Lebling (Project MAC); Stan Kugell (SAIL).
- Language/platform: not verified; ITS / historical Unix.
- Licence: not verified.
- Status: dead; the metaphor survives in Emacs Dired and editor buffers.
- Repository: none found. No public repo listed in the survey CSV.

## Ideas worth taking

- **Edit the directory as text — consider.** Dired's founding move is
  that a listing is a buffer the user edits, and the edits become file
  operations. In tam-file terms: a read-only listing is the safe 80%
  case; a writable listing belongs behind an explicit diff-and-confirm
  step, applied through `tam_fs_tree` so a stale listing can never
  rename or delete a file that changed underneath it. On a 24-row
  `TERM=linux` screen that buffer is the whole screen, so cancel must
  cost nothing and leave the directory untouched.
- **Two founding metaphors, chosen deliberately — consider.** Dired
  (edit the listing) and the later Norton Commander (source/destination
  panes) are not two skins on one idea; they answer different jobs.
  Bulk rename by regex is natural in a buffer; copy-here is natural
  with panes. tam-file should name which metaphor a view uses rather
  than blending them silently, so the shared keymap stays learnable.
- **Act on the marked set, in place — adopt.** Marking a subset of one
  listing and applying one verb to exactly that set is the cheapest
  safe bulk operation there is. It needs no second pane, no destination
  guessing, and fits a non-blocking model: snapshot the marked paths,
  show the count, then run.

## Things to avoid

- **Applying text edits immediately — reject.** Wdired-style instant
  application destroys files on a typo. Any writable buffer must show
  a full diff first and revalidate every path before touching disk.
- **Emacs as the runtime — reject.** The historical program and its
  Emacs descendant are editor-coupled. tam-file is pure C17+libtam;
  the buffer idea transfers, the Emacs dependency does not.

## Where to look

- Wikipedia, "Dired" (flagged secondary in the survey; dates and
  developers not primary-verified).
- The Emacs Dired and Wdired documentation and `oil.nvim` / `mini.files`
  as the living Lua/editor descendants named in the research notes.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv` and the matching row of
`ideas/linux-file-managers-research-2026-12-19.md`. No primary source
was read; no repository exists to read. Gaps: language, licence and
exact dates are not verified in the CSV and are recorded here as such.

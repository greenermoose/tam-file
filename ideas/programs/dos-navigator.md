# Ideas from DOS Navigator

## What it is

An influential DOS orthodox file manager (OFM) by Stefan Tanurkov,
Andrew Zabolotny and Sergey Melnik (Ritlabs lineage), written in Turbo
Pascal / Virtual Pascal. It pushed the OFM virtual filesystem furthest
in its era: archives and network places appearing as panels. The source
was freed in 1999 (reported BSD-3-Clause), spawning many branches
including Linux ports; the CSV warns the licence is reportedly
compromised and must be verified before any reuse.

- Era: DOS era, 1990s; source freed 1999.
- Maintainer/vendor: Ritlabs lineage (Tanurkov, Zabolotny, Melnik).
- Language/platform: Turbo Pascal / Virtual Pascal; DOS, OS/2, Windows,
  Linux via derivatives.
- Licence: BSD-3-Clause reportedly; compromised — verify before reuse.
- Status: original dead; derivatives sporadic.
- Repository: the CSV lists `https://github.com/unxed/dn2l`, a Linux
  port, not the original upstream.

## Ideas worth taking

- **Archives and network as panels — consider.** DOS Navigator's VFS
  pushed furthest: a panel can be a directory inside an archive or on
  a network share, with the same cursor and verbs. For tam-file, take
  the read side first (browse an archive as a listing through
  `tam_fs_tree` safety checks) and keep writes explicit. The pane
  header must name the backend so a read-only archive is never mistaken
  for a writable folder.
- **A manager, not just a browser — consider.** Its extensive built-in
  tools (viewers, archivers, network) made the file manager the home
  base. The tam-file version of that instinct is a small set of
  built-in, non-blocking jobs with progress and cancel, not an
  ever-growing tool pile. On a 24-row screen each tool must earn its row.
- **Freed source as ecosystem seed — consider.** Freeing the source in
  1999 created a decade of ports. The lesson for any Tamlinux project
  is about provenance: a clean licence and a buildable tree matter more
  than feature count, because forks inherit your licence problems.

## Things to avoid

- **Reusing code under a murky licence — reject.** The CSV flags the
  reportedly compromised BSD-3 licence. Ideas may be taken; code must
  not be, unless provenance is verified file by file. This echoes the
  careful licence audit in the separate `dn` Free Pascal port.
- **Pascal/Turbo Vision runtime — reject.** Virtual Pascal and Turbo
  Vision are a dead toolchain for Tamlinux, which is pure C17+libtam.
  Porting the framework would strand the work exactly as it stranded
  DN's forks.

## Where to look

- Wikipedia and Softpanorama (secondary, flagged in the CSV).
- `https://github.com/unxed/dn2l` — a Linux derivative, not the
  original; read it only as a preservation port.

## Evidence

Secondary, dated 2026-12-19. Source: historical row of
`ideas/linux-file-managers-2026-12-19.csv` and the research notes.
Gaps: the BSD-3 licence is reported, not verified, and flagged
compromised in the CSV; no primary readme of the original was read.

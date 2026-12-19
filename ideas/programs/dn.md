# Ideas from dn (DOS Navigator, Free Pascal port)

## What it is

- **Maintainer:** unxed (port); original DOS Navigator lineage per CSV.
- **Language/runtime:** Free Pascal on magiblot tvision lineage
  (UTF-8 Turbo Vision), per upstream README.
- **Licence:** mixed and deliberately separated — DN files under the DN
  licence (not relicensed), new code MIT, tv/ under Borland disclaimer
  + MIT (README table inspected this run).
- **Status/version:** alpha on Windows, Linux, FreeBSD x86_64 and DOS;
  README warns crashes/hangs still possible. Releases via CI/nightly
  tags; no version number verified this run.
- **Repo:** https://github.com/unxed/dn/
- **Layout:** orthodox two-panel DOS Navigator revival.
- **Size/startup:** not project-reported in sources inspected.

## Ideas worth taking

- **Per-file provenance separation — adopt as practice (PH06).** The
  README splits DN-licensed, MIT, and Borland-disclaimer code by
  directory, with `PROVENANCE.md` and a licence-text packer
  (`tools/dn-notices.sh`). Tamlinux already records taken code in
  `UPSTREAM.md`/`COPYRIGHT`; dn shows the per-directory audit table
  that makes a mixed tree reviewable. Adopt the bookkeeping, not code.
- **UTF-8 Turbo-Vision porting experience — consider (PH04).** A
  text-UI framework carried to UTF-8 filenames (with a DOS UTF-8 API
  caveat) is a reminder that filename encoding is a layout/safety
  issue on the VT, relevant to tam-file's `TERM=linux` + UTF-8 text
  preview work. No Pascal is involved in tam-file itself.
- **Alpha honesty — consider.** README states reliability limits
  plainly ("treat data carefully", beta gated on crash-free use).
  tam-file's phase-trial notes should keep the same plain wording.

## Things to avoid

- **Free Pascal / tvision stack — reject.** tam-file is C17 + libtam;
  a Pascal TUI framework cannot be a dependency.
- **Mixed-licence code reuse — reject.** DN-licensed files are not
  relicensed; nothing from dn/ enters tam-file. Ideas only.
- **Class-migration churn as a model — reject.** dn is mid-migration
  from objects to classes; tam-file has no equivalent need.

## Where to look

- README (raw, master): https://raw.githubusercontent.com/unxed/dn/master/README.md
  — licence table, status, release/nightly process.
- `docs/ARCHIVE-WRAPPERS.md`, `dn/LICENSE.md`, `PROVENANCE.md` (named
  in README; not opened this run).

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch. No source read, no run test.
- Unverified: maintainer's full identity, current tag, DOS UTF-8 claim.

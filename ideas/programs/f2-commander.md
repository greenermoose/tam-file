# Ideas from F2 Commander

## What it is

- **Maintainer:** candidtim (handle only).
- **Language/runtime:** Python (Textual + fsspec), per README dev section.
- **Licence:** CSV records MPL-2.0; not stated in the README inspected
  this run — unverified here.
- **Status/version:** usable personal project, irregular pace; README
  install example names `f2_commander-0.8.0` tarball. PyPI 0.8.0 in CSV.
- **Repo:** https://github.com/candidtim/f2-commander
- **Layout:** orthodox two panels + footer menu; command palette
  (Ctrl-P); preview panel (text/syntax, image, directory tree).
- **Size/startup:** not project-reported in sources inspected.

## Ideas worth taking

- **"Filesystem = anything that seems to contain files" — consider
  (PH04/PH06).** The README's definition (local disk, blob storage,
  cloud drive, compressed file) is the right user-level abstraction,
  provided tam-file implements it as mounted/archive views plus
  `tam_exec` delegation, not an in-process VFS (PH06 excludes one).
- **fsspec-style pluggable backends as a checklist — consider (PH06).**
  S3/GCS/SFTP/SMB/WebDAV enumeration shows which backends users ask
  for; tam-file should satisfy them via rclone/sshfs/mount seams, and
  explicitly not reimplement them.
- **Discoverability as a stated goal — adopt (PH05, 0.5.3).** Footer
  menu, `?` help, command palette, and breadcrumbs aim at "obvious to
  use". That maps directly onto tam-file's planned which-key overlay
  and one-action-away help, on a 24-row VT.
- **Both key dialects, one optional — consider (PH05).** README lists
  vi-like *and* traditional Fn bindings. tam-idol's shared keymap is
  the default; vim chords stay a user `keymap.ini` option (PH05),
  which is the same compromise in INI form.

## Things to avoid

- **Python/Textual runtime — reject.** Barred in tam-file itself; also
  heavy beside old-hardware goals. Ideas transfer, stack does not.
- **Remote filesystems "in preview" as a foundation — reject.**
  README flags remotes preview/unextensively tested; tam-file must not
  build its safety story (no-follow/no-overwrite) on that basis.
- **JSON config as the seam — reject.** tam-file config is plain INI
  (`tam-file.ini`/`keymap.ini`/`theme.ini`); note the model, not format.

## Where to look

- README (raw): https://raw.githubusercontent.com/candidtim/f2-commander/main/README.md
  — feature checklist with preview caveats, dev/test commands.
- Screenshots/site linked from README: https://candidtim.github.io/f2-commander/

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch. No source read, no run test; feature claims
  (incl. "everything libarchive supports") are the project's, unverified.
- Unverified: licence, maintainer identity, remote-backend quality.

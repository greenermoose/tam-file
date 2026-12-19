# Ideas from termscp

## What it is

- **Maintainer:** Christian Visintin (veeso).
- **Language/runtime:** Rust (README "Rust-powered", crates.io badges).
- **Licence:** MIT (README/crates badge inspected this run).
- **Status/version:** active; CSV reports v1.2.3 (Nov 2026) and Arch
  Extra packaging. Latest version/date not re-verified here beyond
  README's `pacman -S termscp` instruction.
- **Repo:** https://github.com/veeso/termscp
- **Docs:** https://docs.termscp.rs (user manual) and https://termscp.rs
- **Layout:** remote-first dual pane — local explorer opposite a
  remote pane over SCP/SFTP/FTP/FTPS/SMB/WebDAV/S3/GCS/Kube.
- **Size/startup:** not project-reported in sources inspected.

## Ideas worth taking

- **Remote-first pane pairing — consider (PH06).** termscp's whole UI
  assumes one pane local, one remote, with bookmarks/recent
  connections. For tam-file the PH06 form is a remote pane via
  sshfs/mount or `tam_exec`, with the same pairing grammar; the
  protocol breadth itself belongs to rclone/sshfs, not reimplementation.
- **Watcher-syncs-edits-to-remote — reject by default, consider only
  behind a plan (PH03/PH06).** "Keep file changes synchronized with
  the remote host" by watching edits is convenient and dangerous:
  silent propagation violates no-overwrite/no-follow safety unless
  every propagated change is listed and confirmable. Strongest
  caution in this category.
- **Bookmarks + recent connections — adopt (PH05).** Named places and
  recents are cheap, high-value navigation. tam-file form: INI
  bookmarks (PH05 tabs/hotlist territory), no keyring machinery.
- **Custom explorer format/sorting — consider (PH05).** User-chosen
  columns and sort order per explorer preview the per-tab view state
  in PH05; keep to `theme.ini`/`tam-file.ini` keys, plainly listed.
- **Arch Extra packaging — consider as distribution evidence (PH06).**
  A Rust TUI in official Arch repos shows the pacman path Tamlinux
  ecosystem deps already use; tam-file itself, being bespoke C17,
  still installs by recorded delivery/`make install`, not pacman.

## Things to avoid

- **Rust stack and protocol zoo in tam-file — reject.** Nine-plus
  remote protocols built in is the opposite of zero-deps; old-hardware
  footprint and audit surface both suffer.
- **OS keyring password storage — reject.** Credentials belong to the
  system ssh-agent/keyring seam, never stored by the file manager.
- **Desktop notifications on transfer completion — reject as core.**
  Tamlinux surfaces (tam-dock) own notification policy; a VT manager
  reports through its task overlay (PH03).

## Where to look

- README (raw): https://raw.githubusercontent.com/veeso/termscp/master/README.md
  — protocol list, features (watcher sync, keyring, embedded terminal),
  install incl. Arch.
- Manual: https://docs.termscp.rs

## Evidence

- Grade: **README-only**. Checked 2026-12-19 against the upstream
  README via web_fetch. No source read, no run test; CSV's Arch Extra
  and version claims rest on the research pass, flagged unverified here.
- Unverified: exact latest release, watcher-sync semantics in detail.

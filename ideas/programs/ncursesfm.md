# Ideas from ncursesFM

## What it is

- **Maintainer:** Federico Di Pierro (`FedeDP`). **Language:** C
  with ncurses. **Licence:** not read from a licence file this run
  (survey CSV: GPL-3.0); verify before any borrowing. **Status:**
  dormant; README badges point at old sr.ht builds, survey dates
  the last update to Jan 2019.
- **Repo:** <https://github.com/FedeDP/ncursesFM>; feature detail
  deferred to its wiki.
- **Layout:** single pane with a 2-tab synced view, sysinfo monitor
  refreshing every 30s, inotify watching open directories.
- **Size:** “lightweight” is claimed, no figure given; but the
  dependency list (below) is heavy, so treat the claim as
  contradicted by its own README.
- **Grade for tam-file: C− — two desktop-integration ideas worth
  parking (inhibit, device monitor) for PH06; the dependency
  stack is the anti-pattern.** Dormant C/ncurses fits the stack,
  nothing else does.

## Ideas worth taking

- **Power-management inhibition during file jobs — consider
  (PH03/PH06).** ncursesFM inhibits sleep while pasting a large
  copy “to avoid data loss”. Tam-file's PH03 worker queue should
  at least *record* this requirement: long copies on a laptop
  closing its lid mid-operation is a real failure mode.
  Implementable later via the desktop's inhibit interface from
  the task manager (0.3.1), never as a core dependency; on a bare
  VT there is simply nothing to inhibit.
- **Device monitor/automount via udisks2 — consider (PH06).**
  Listing only mountable devices and automounting on insertion is
  the desktop form of PH06's mount view (0.6.1). Tam-file's
  version should be a read-only mounts/devices view first
  (tam-last/VT safe), with mount actions behind the same review
  as other mutations. Do not poll: inotify/udev events or nothing.
- **Inotify event-driven refresh — adopt (PH02).** ncursesFM
  watches open directories with inotify instead of polling.
  Tam-file's scanner should do the same where available, with a
  manual-refresh fallback on filesystems without inotify; this
  is the dfm idle-zero rule applied to refresh.
- **Search inside archives — consider (PH04).** Searching the
  current tree *and inside archives* anticipates PH04's
  archive preview (0.4.1). Scope it honestly: a text listing of
  archive members via `tam_exec` to libarchive-backed tools,
  with timeouts, not an archive VFS in the core.

## Things to avoid

- **The dependency stack — reject.** libconfig (config), libarchive,
  libcups (printing), udisks2, PackageKit (installing distro
  packages!), libnotify: each violates pure-C17-plus-libtam, and
  PackageKit-driven installs from a file manager violate Tamlinux
  package discipline outright. Tam-file config is INI via `tam_ini`.
- **30-second sysinfo polling — reject.** A clock/battery widget
  that wakes the loop every 30s breaks the idle-zero rule (dfm)
  and costs battery on exactly the old hardware this category
  serves. Status belongs to tam-dock, not the file manager.
- **Case-insensitive shortcuts as a feature — reject.** “Every
  shortcut is case insensitive” creates collisions (e.g. `L` help
  vs `l` open); the shared `tam-idol` map keeps case meaningful.
- **Dormant code as a base, unverified licence — reject.**
  Read-only idea mining only.

## Where to look

- README (feature list; detail deferred to wiki):
  `raw.githubusercontent.com/FedeDP/ncursesFM/master/README.md`
- Wiki: <https://github.com/FedeDP/ncursesFM/wiki/>
- <https://github.com/FedeDP/ncursesFM>

## Evidence

- **README-only**, 2026-12-19: README read from the repo. The
  README itself defers feature/build detail to wiki pages that
  were not opened this run, so libarchive/udisks/PackageKit
  behaviour is documented, not verified.
- Gaps: licence file not read, no source read, no build/run,
  status date from survey secondary sources.

# Ideas from lf

## What it is

- **Maintainer:** Gökçehan Kara (`gokcehan`); LICENSE “Copyright
(c) 2016 Gökçehan Kara”. Full name via LICENSE/GitHub profile,
not README body.  - **Language:** Go (`CGO_ENABLED=0 go install …
-ldflags="-s -w"`; single static binary).  - **Licence:** MIT.  -
**Status/version:** Active. Latest release `r42` (releases API, seen
2026-12-19); exact date not verified from primary source this run.  -
**Repo:** <https://github.com/gokcehan/lf> (default branch `master`)
— docs `doc.md` in repo, wiki <https://github.com/gokcehan/lf/wiki>
- **Layout:** Ranger-inspired Miller columns with preview pane;
configurable ratios; deliberately no tabs/windows, no built-in
pager/editor.  - **Claimed size/perf:** “Fast startup and
low memory footprint due to native code and static binaries”,
“single binary without any runtime dependencies”, async I/O
(README). **Project-reported, unbenchmarked here** — no numbers given.

## Ideas worth taking

- **Delegate operations to shell commands — adopt principle,
adapt (PH03/PH06).** lf has no built-in file-operation commands;
`mkdir`/`touch`/`chmod`/`ln` etc. are shell tools, bound as
commands (`shell`, `shell-async`, `shell-pipe`, `shell-wait`
in `doc.md`). tam-file should keep safe built-in mutations via
`tam_fs_tree` (undo, no-overwrite, symlink rules) *and* compose visible
shell commands for everything else — lf proves the delegate half
keeps a manager small.  - **No tabs/windows; the terminal owns them
— consider (PH05).** lf’s non-feature list (“tabs or windows
— better handled by window manager or terminal multiplexer”)
is the minimalist counterweight to joshuto/yazi tabs. tam-pane
can tile instances; tam-file’s planned multi-tab (PH05, 0.5.0)
should justify itself against this — or ship tabs only if Fred
wants in-manager contexts.  - **Server/client with `-remote` —
consider the seam, reject the daemon.** `lf -server` (headless),
`-remote 'send/query/list/quit'`, `-single` standalone client, and
`-print-selection` with `-command` for picker use (`doc.md`). The *idea*
— a scriptable command channel (`query $id maps`, picker mode printing
a selection) — maps to tam-clam/tam-last integration (PH06). A
persistent server process does not: tam-file stays single-instance,
with `--cwd-file`/`--chooser-file` contracts instead.  - **External
previewer protocol with geometry args — adopt (PH04).** Previewer
receives filename, width, height, x/y of preview pane, and next filename
(for prefetch); cleaner script receives the cached file; `dirpreviews`,
`previewer`, `watch` options (`doc.md`). tam-file’s PH04 pipeline
(native text/dir + `tam_exec` externals, cached, cancellable) should
adopt this exact calling convention shape — it is why ranger-style
`scope.sh` ecosystems work.  - **Hooks `on-cd` / `on-redraw` and `watch`
— consider (PH06).** Tiny lifecycle hooks are the Lua-seam-shaped
alternative: external commands fired on events, no embedded runtime. If
tam-file ever exposes a seam, event hooks to external scripts (Lua
5.5-written-5.4-compatible code run *outside* the C binary) fit
better than an embedded interpreter.  - **Cursor format options —
consider.** `cursoractivefmt`/`cursorparentfmt`/`cursorpreviewfmt`
(ANSI escapes distinguishing cursors per pane) is a cheap legibility
win for a 24-row Miller view; expressible in `theme.ini`.

## Things to avoid

- **Go runtime/static-binary story — reject.** “No runtime
dependencies” is Go’s gift, not tam-file’s; pure C17+libtam is
the constraint, and Go is outside the Ta/Lua stack.  - **Vi/readline
default keybindings — reject as defaults.** lf defaults mix vi
and readline; tam-file ships the shared tam-idol keymap only (user
`keymap.ini` may add the rest, PH05).  - **Server auto-start and
cross-instance state sync — reject.** Complexity, stale-state and
security surface (remote command injection into a running instance)
for no PH01–PH06 requirement.  - **Unbounded shell-command power with
no undo/plan — reject as the *only* model.** lf’s delegation is
auditable (you see the command) but unsafe-by-default for bulk delete;
tam-file wraps destructive ops in trash/confirm/undo (PH03/PH05).

## Where to look

- README:
<https://raw.githubusercontent.com/gokcehan/lf/master/README.md>
(Features, Non-Features, installation one-liner).  - `doc.md` (master):
SERVER/`-remote` section, options (`previewer`, `dirpreviews`,
`watch`, cursor formats), `shell*` commands, `on-cd`/`on-redraw`
hooks, picker example with `-print-selection`.  - LICENSE (master):
MIT, © 2016 Gökçehan Kara.

## Evidence

- **Grade: docs-read.** Inspected 2026-12-19: raw README (master),
raw `doc.md` (searched for preview/server/shell/hooks), LICENSE,
releases API (`r42`). No Go source read this run, nothing run.  -
**Gaps:** latest-release date, async implementation details, previewer
cache semantics in code, wiki tips/integrations.  - Size/perf: “fast
startup/low memory” (README) is project-reported and unbenchmarked;
no figures published in sources read.

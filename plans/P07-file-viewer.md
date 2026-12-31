# P07 — File viewer Workshop

**Ready for Fred's choice · 2026-12-30 · 0.3.22.** Supporting plan,
independent of PH03 and PH04. Both the first pass (0.3.21) and the
finished comparison (0.3.22) are under `playpen/workshop/`. No layout has
been chosen. No production version or stage is assigned.

## Start here

From the repository root run `make -C playpen/workshop check`, then
`make -C playpen/workshop run`. On a workstation with this trial registered,
`tam-workshop files` also works. Rebuild on a new checkout. The executable
is ignored and uses the dock path found at build time. For one design without
the panel use `playpen/workshop/viewer focus`.

Read the [controls](../playpen/workshop/README) and
[handoff procedure](../playpen/workshop/WORKFLOW.md). The code lives under
`playpen/workshop/`. The Workshop catalog is `files/workshop.json`, with one
directory per design. Each design opens the same native viewer with a
different layout and a fresh copy of the sample tree in `samples.h`.
The local Makefile needs a C17 compiler, pkg-config, tam-atom, libtam,
tam-dock and both Workshop commands. There are no new product dependencies.

## What Fred wants to decide

Can people reach a common destination without losing nearby folders?
Can they see which folder owns the list while looking at a filename?
When should the preview move below the list? What helps someone decide
whether to enter a folder or open another kind of item?

| Trial | Navigation | Folder heading | Selection preview |
|---|---|---|---|
| Today | Neighboring folders | Standard window header | Beside, folder metadata |
| Places | Stable destinations, favorites, siblings | Clickable path | Beside or below |
| Focus | Expandable destination chooser | Large folder name and path | Beside or below, expandable |
| Columns | Compact shortcuts above siblings | Clickable path | Beside, even when tall |

Start the comparison with Today. Places is the initial recommendation.
Judge each feature separately. A mixture is a valid outcome.

- Keep Home, Downloads, Documents, Recent, Compost and Filesystem in a
  predictable order. A place takes a click or Enter. Let the pointer explore
  neighboring folders. Distinguish pointer, selected row and locked preview.
  Try Code and tamlinux as favorites. Recent tracks opens, never hovers.
- Keep the standard header. Put Back, Up and clickable ancestors immediately
  above the filenames. Emphasize the final component. Preserve it when the
  path is long. Focus spends another row to improve recognition.
- Keep navigation full height. Use the available reading width and height to
  choose beside or below. In a very narrow window use a drawer. Keep focus,
  locks, selection and scroll position through a resize and expansion.
- Show a folder's immediate children, count and empty state. In a real
  implementation respect sort and hidden settings, read incrementally and
  discard stale work. Never walk a tree for size on hover. Offer details
  below content. Show link targets or precise errors. Never read a pipe,
  socket, device or kernel-generated content for a preview.
- Compare readable text, code, a photo, a PDF, an archive listing, a broken
  link and a composted item. Consider summary information when nothing is
  selected. Editable paths, personal favorites, devices, real media readers,
  layout preferences and file operations are later product questions.

## Handoff to the finishing agent

**Comparison complete — waiting for Fred's choice.** Run
`tam-workshop files` (or `make -C playpen/workshop run`) to compare
`Today`, `Places`, `Focus`, and `Columns`. Keep all four designs
available until Fred records a choice.

Completed in 0.3.22:

1. **Baseline matched to the real viewer.** Added sortable `Name`, `Size`,
   `Created`, and `Updated` columns with clickable sort headers (`S`/`R`
   keys too) and real non-file labels (`<dir>`, `<link>`, `<broken>`,
   `<pipe>`, `<sock>`, `<dev>`). Fixed pointer clicks to match
   `src/ui.c` and `src/window.c`: single-click enters folders and follows
   valid links, single-click on a file toggles preview lock (and moving
   across rows preserves the held preview), a slow second click unlocks
   without opening, and only a timed double-click (≤ 400 ms) opens a file.
   Unlocking resets double-click state. Fixed keyboard parity so `..` is
   reachable in the sidebar, `Enter` dispatches the same action as click,
   `PgUp`/`PgDn`/`Home`/`End` work in expanded preview, empty folders
   guard `L`, wheel scrolls the hovered region, sidebar hits clip outside
   `[first, H)`, and narrow drawer dismisses on click outside or `Esc`.
2. **Sample cases completed.** Added an inaccessible folder (`~/Private`,
   `Permission denied`), valid symlinks (`shared@` -> `~/Documents/Maps`,
   `Latest guide.pdf@` -> `Field guide.pdf`), duplicate `Recent` names
   with distinct parent paths (`README` in `tam-file` vs `tam-pane`,
   `Notes.md` in `Documents` vs `Work`), a socket (`demo.sock`), a long
   scrollable `~/Documents` directory (overflowing both listing and
   sidebar when inside a subfolder), synthetic vector previews for
   `Tidepool.jpg` and page 1 of `Field guide.pdf` (with 80×24 text
   fallbacks), real per-entry metadata instead of hardcoded text, and
   `Compost` origin/timestamp metadata.
3. **Extended verification.** `viewer check` tests all 4 designs × 5
   sizes (`1280×760`, `720×550`, `600×960`, `800×660` at 80×24, and
   `390×660`), plus timed single/double-click, lock persistence on move,
   `Back` row restoration, column sorting, valid and broken symlinks,
   permission-denied and empty folders, duplicate `Recent` rows, listing
   and sidebar scrolling, keyboard reachability of `..`, expanded preview
   scrolling, resize/`T` state survival, and narrow drawer click-outside
   dismissal.

**Verified** — `make -C playpen/workshop check` (zero warnings under
`-std=c17 -Wall -Wextra -Werror`, `tam-workshop check`, all four
`tam-workshop-showcase check` directories, and extended `./viewer check`),
offscreen PNG captures across designs, sizes, and key sample states, and
Workshop registration (`tam-workshop list` shows `files/{today,places,focus,columns}`).
The graphical view at `T` (80×24) cannot prove real console behavior, and
a person still needs to judge the four designs interactively on the
desktop (including focus on cold start inside the showcase).

## Trial and acceptance

For each design try wide, half-screen tiled, tall, very narrow and T at
80 × 24. Start in ~/Code/tamlinux/tam-file. Use the same tasks each time.

| Task | What to observe |
|---|---|
| Visit Downloads and go back | Returns to the same folder and row |
| Find browser.c without entering src | Folder preview answers the question |
| Move across rows after locking README | The visible lock identifies the held content |
| Expand a document, resize and return | Reading position and folder stay intact |
| Repeat with keys alone | Every destination and return path is reachable |

Record where a person hesitates, loses their place or needs an extra
action. Compare against Today even where it lacks the feature. Keep
observations separate from decisions. Check `tam-workshop picks` with Fred
before using notes. Record only confirmed, public design decisions here,
with the date. Ask Fred which navigation, heading, layout and preview
behaviors to keep. No choice has been recorded in this plan.

If Fred later requests integration, move the chosen behavior into the
shared UI model and the two existing front ends. Coordinate preview work
with [P04](P04-previews-and-search.md). Test actual GUI and TUI behavior,
including existing keys, narrow terminals and safe file handling.
A Workshop choice alone does not authorize integration or deployment.

# P07 — File viewer Workshop

**In progress · 2026-12-30 · first pass at 0.3.21.** Supporting plan,
independent of PH03 and PH04. Fred requested a trial and an agent handoff.
No layout has been chosen. No production version or stage is assigned.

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

**Next task** — finish the comparison in the playpen. Start with
`viewer.c` functions sidebar, listing, preview, draw, key and input.
Keep the comparison stable and change one behavior at a time.

1. Match the baseline to the real viewer. Today currently models the layout
   with a simplified Name and Type list. Compare with src/window.c,
   src/screen.c and src/ui.c for sortable fields, pointer locks, folder
   entry and double click. In particular a second click currently opens a
   held row regardless of timing. Check the keyboard and pointer agree.
2. Finish the sample cases. Add an inaccessible folder, a valid link,
   duplicate recent names from distinct parents and a long directory that
   requires scrolling. Replace the photo caption with a sample image and
   try a first page for the PDF. Keep all data synthetic. Check sidebar
   scrolling, narrow drawer dismissal and whether locks survive a resize.
3. Extend the check function for those cases, rerun the trial matrix below,
   and update this plan with what remains. Keep the other three designs
   available for comparison. Stop at Fred's choice.

**Verified in the first pass** — catalog and showcase validation, offscreen
rendering of four designs at five sizes with pointer and key assertions,
and switching designs in a private headless Workshop. Each switch opened
one focused 1040 × 620 viewer. The terminal view is a graphical grid capped
at 80 × 24. It cannot establish real console behavior. A person still needs
to judge the designs on the desktop. The launcher uses the showcase dock
hook and a short startup delay. Check focus after a cold start.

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

# Ideas from KDE Dolphin

## What it is

A full desktop file manager in C++ and Qt with a service and extension
ecosystem. [main.cpp](https://github.com/KDE/dolphin/blob/master/src/main.cpp)
is GPL-2.0-or-later. KF6 handbook notes, 2026-12-16.

## Ideas worth taking

- **Bring actions to the selection — consider.** Dolphin's selection
  mode puts actions below the view. In tam-file, the first mark could
  expose Copy and Review on the existing status row. After the last
  mark clears, restore browsing guidance. This avoids a separate mode
  that users must remember to exit.
- **Split on demand — consider later.** Dolphin lets users work in two
  locations at once. Compare repeated transfers with a single copy and
  paste. Only repeated trips may repay the width lost to a second list.
  Label the focused folder in text even on a monochrome console.
- **Selection mode entered with Space, exited with Esc — consider.**
  The handbook confirms Space toggles selection mode, clicking then
  toggles items, an action bar shows for the selection, and Esc leaves
  the mode. tam-file's planned Space-as-mark (P03) is the same gesture
  without a sticky mode: the mark persists after the cursor moves on,
  which is what the synthesis selection trial needs.
- **Per-folder display style is opt-in — adopt as a principle (PH02).**
  Dolphin shares one display style across folders by default and only
  remembers per-folder style when the user asks. tam-file already
  persists sort/filter per folder; view-mode persistence should stay
  opt-in the same way, so a saved folder never surprises on return.
- **Content icons when previews are on — consider (PH04, 0.4.0).**
  With previews enabled, icons show real content (scaled images).
  tam-file's equivalent is the shared freedesktop thumbnail cache:
  thumbnails in the listing only when cheap, preview pane otherwise,
  text fallback always.
- **History with middle-click opens in a new tab — consider (PH05).**
  Back/forward history plus "open this history entry in a new tab,
  keeping the current one" is a small, legible tab gesture; it maps
  to tam-file's multi-tab workspace without inventing new bindings.

## Things to avoid

- **Hover-only selection controls — reject.** Dolphin offers optional
  markers under the pointer. A persistent ASCII mark beside the name
  remains visible during keyboard navigation and after focus moves.

## Where to look

[The Dolphin View](https://docs.kde.org/stable_kf6/en/dolphin/dolphin/dolphin-view.html)
covers selection mode, selection markers and splitting the view.

## Evidence

- Grade: **docs-read** (checked 2026-12-19). The KF6 handbook page
  above was read this run: split views, Space selection mode with an
  action bar and Esc to exit, hover `+`/`-` selection markers, Shift
  range selection, content icons under Show Previews, per-folder
  display style as an opt-in, and back/forward history. Licence from
  the earlier `main.cpp` check (GPL-2.0-or-later), not re-read from
  source this run; no local clone (`sources` lists none).
- Gaps: handbook describes behaviour, not internals; nothing
  run-tested. Dolphin is a GUI/desktop reference — like Folio it is
  not one of the 83 terminal programs in the 2026-12-19 survey, but
  its selection/split gestures feed the same synthesis trials.

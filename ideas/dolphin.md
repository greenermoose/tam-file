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

## Things to avoid

- **Hover-only selection controls — reject.** Dolphin offers optional
  markers under the pointer. A persistent ASCII mark beside the name
  remains visible during keyboard navigation and after focus moves.

## Where to look

[The Dolphin View](https://docs.kde.org/stable_kf6/en/dolphin/dolphin/dolphin-view.html)
covers selection mode, selection markers and splitting the view.

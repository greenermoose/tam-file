# Ideas from nnn

## What it is

A small C terminal file manager, BSD-2-Clause. The [project](https://github.com/jarun/nnn)
describes a roughly 150 KiB binary. Documentation notes, 2026-12-16.

## Ideas worth taking

- **Collect across folders — consider.** nnn can carry a selection across
  directories and contexts. Let a user add two receipts from Downloads
  and one from Mail, then review all three grouped by parent before
  copying. Distinguish an explicit addition from replacing a copy set.
- **Compact location indicators — consider.** nnn identifies the current
  and other active contexts separately. For narrow tabs show the current
  folder and a position such as [2/3]. Keep the other names in a switcher.

## Things to avoid

- **Automatic selection file — reject.** nnn writes absolute paths to
  .selection. A session-only register avoids leaving private names behind
  or letting a second instance change a pending operation.

## Where to look

[Concepts](https://github.com/jarun/nnn/wiki/concepts), especially Contexts,
Dual pane and Selection. Check src/nnn.c before implementing.

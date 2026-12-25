# tam-file keybindings

tam-file follows the [Tamlinux keybinding standard](https://github.com/greenermoose/tam-idol/blob/dev/keys/keybindings.md).
The default map uses one chord per action; there is no built-in vi mode.
Yazi's Vim-style chords may be supplied as a user keymap later, without
changing the built-in meanings.

## Implemented in PH01 (0.1.0)

- `Up` / `Down` move the cursor in the current pane. `Left` steps to the
  parent pane; `Right` steps back to the current pane. Panes placehold
  until PH02 reads real directories.
- `Home` / `End` and `PageUp` / `PageDown` move by screen and by edge.
- `Enter` opens the highlighted item; `Ctrl+O` is the same action from
  any pane. Real openers arrive in PH02.
- `Ctrl+U` refreshes the view; `Ctrl+L` clears and redraws it.
- `Ctrl+G` shows the guidance line; `Escape` cancels a prompt.
- `Ctrl+Q` quits. `q` is not bound: tam-file is an editable surface, so
  the single-letter quit alias of the read-only programs does not apply.
- `Ctrl+S` cycles name, natural, size, mtime, and extension sorting.
- `Ctrl+F` starts an incremental case-insensitive filter. `Enter`
  accepts it and `Escape` cancels it.

## Implemented navigation (0.2.2)

- `h` moves to the parent directory and `l` opens the highlighted directory.
- `j` / `k` and `Up` / `Down` move the cursor.
- `gg` moves to the first entry and `G` moves to the last entry.
- `~` opens the home directory and `-` returns to the previous directory.
- `/` starts incremental find; `Ctrl+P` starts type-ahead path entry.

## Planned with later phases

- `Ctrl+F` find, `Ctrl+A` select all, `Ctrl+C` copy, `Ctrl+X` cut,
  `Ctrl+V` paste and `Ctrl+E` the named-command palette (PH02-PH03).
- `Ctrl+P` pauses a foreground child and `Ctrl+\` interrupts it when
  external previewers and search tools run (PH04).
- Prefix hints (`g`, `c`, `d`, `z`) appear only when a user binds chords
  with that prefix; they are not built in (PH05).

## Console and rebinding

Every essential binding uses keys that work on both graphical terminals
and `TERM=linux`. `Meta` belongs to `tam-pane` and is never read by
tam-file. User bindings will use the standard `bind <key> <action>` line
format in `keymap.ini` (PH05); unknown actions and keys are refused.

## Listing the keys in effect (0.2.5)

`tam-file --binds` prints the browser's keys after `keymap.ini`, one per
line: context, key, action and title, separated by tabs. A key that a
fixed binding hides is left out. Prompt keys are not listed.

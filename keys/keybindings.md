# tam-file keybindings

tam-file follows the [Tamlinux keybinding standard](https://github.com/greenermoose/tam-idol/blob/dev/keys/keybindings.md).
The default map uses one chord per action; there is no built-in vi mode.
Yazi's Vim-style chords may be supplied as a user keymap later, without
changing the built-in meanings.

## The browser (0.3.3)

`libtam-tui` turns one table in `src/binds.c` into the keys, the hints,
the menus, the help and `--binds`.

| Key | Action |
| --- | --- |
| `Up` `Down`, `k` `j` | move one row |
| `PageUp` `PageDown`, `b` `Space` | move one screen |
| `Home` `End`, `g g` `G` | first and last row |
| `Enter`, `Ctrl+O` | open the selected directory |
| `l`, `h` | enter the selected directory, go to the parent |
| `Left` `Right`, `Tab`, `Shift+Tab` or `Alt+I` | change pane |
| `~`, `-` | home directory, previous directory |
| `Ctrl+P` | type a path |
| `Ctrl+F`, `/` | find: the list narrows as you type |
| `n` `N` | next and previous match |
| `Ctrl+S` | sort by name, natural, size, mtime, extension |
| `Ctrl+U`, `Ctrl+L` | refresh the folder, redraw the screen |
| `Ctrl+G`, `Ctrl+E` | help, commands |
| `Escape` | close a box, prompt or error. Never quits |
| `q`, `Ctrl+Q` | quit |

The first row of a folder is `..`, which opens the folder above. A
folder opens with the cursor on its first entry, below `..`. A narrowed
list leaves `..` out; `h` still goes up. Entries of `/` are listed as
`/boot/`: there is no folder above them. At `/` the left column is empty,
and the keys that change pane do nothing.

In a find or path prompt, `Enter` accepts and `Escape` cancels. A find
that is accepted stays with its folder until the text is erased.

`Ctrl+S` and `Ctrl+P` differ from the shared standard, where they mean
save and pause. They are unchanged from 0.2.6.

## Mouse

A click moves to a row, and a click on the current row opens it. A right
click opens the row's menu; in a prompt it pastes. The wheel scrolls the
list under the pointer. The words on the bottom row, menu entries and
`Close` beside an error take a click. A click outside a box closes it.

## Planned with later phases

- `Ctrl+F` find, `Ctrl+A` select all, `Ctrl+C` copy, `Ctrl+X` cut,
  `Ctrl+V` paste and `Ctrl+E` the named-command palette (PH02-PH03).
- `Ctrl+P` pauses a foreground child and `Ctrl+\` interrupts it when
  external previewers and search tools run (PH04).
- Prefix hints (`g`, `c`, `d`, `z`) appear only when a user binds chords
  with that prefix; they are not built in (PH05).

## Console and rebinding

Every essential binding works on graphical terminals and on `TERM=linux`.
`Meta` belongs to `tam-pane` and is never read by tam-file. `keymap.ini`
rebinds `open`, `guidance`, `refresh`, `redraw`, `sort`, `filter` (find)
and `quit` under `[bindings]`; a configured key is taken from any other
action. The shared action files rebind any action in the context
`tam-file.browser`.

## Listing the keys in effect

`tam-file --binds` prints the keys in effect, one per line: context, key,
action and title, separated by tabs. Prompt keys are not listed.

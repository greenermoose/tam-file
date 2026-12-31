# tam-file keybindings

tam-file follows the [Tamlinux keybinding standard](https://github.com/greenermoose/tam-idol/blob/dev/keys/keybindings.md).
The default map uses one chord per action; there is no built-in vi mode.
Yazi's Vim-style chords may be supplied as a user keymap later, without
changing the built-in meanings.

## The explorer (0.4.0)

`libtam-tui` turns one table in `src/binds.c` into the keys, the hints,
the menus, the help and `--binds`.

| Key | Action |
| --- | --- |
| `Tab`, `Shift+Tab` (or `Alt+i`) | cycle focus: Find → Regex → Matches → Explorer → History → Center → Actions → Find (and reverse) |
| `Up` `Down`, `k` `j` | move focus within the active section or scroll file preview |
| `PageUp` `PageDown`, `b` `Space` | move one screen |
| `Home`, `End` | first and last row |
| `Right` | in Explorer on a folder: expand if collapsed, descend if expanded, or jump to next folder if expanded and empty |
| `Left` | in Explorer on a folder: collapse if expanded, or jump to previous folder if collapsed |
| `Enter`, `Ctrl+O` | in left column: select item and add to History; in center on folder: select across all three columns; on file: open via `tam-open` |
| `Ctrl+F`, `/` | focus the persistent top Find files and folders bar |
| `Alt+r` | toggle regular expression searching in Find |
| `Alt+v` | toggle Raw / Rendered preview for Markdown, HTML, and Mermaid |
| `Ctrl+N` | New Folder (in selected folder, or parent of selected file) |
| `New File` action/menu | create a new empty file |
| `~`, `-` | home folder, previous History item |
| `Alt+p` | enter a path |
| `Ctrl+C`, `Ctrl+X`, `Ctrl+V` | copy, cut, paste |
| `F2` | rename; on the Linux console use Rename in the menu |
| `Delete` | move the chosen entry to Compost (FreeDesktop Trash) without asking |
| `Ctrl+Z` | restore from Compost (chosen entry in Compost, or last moved entry) |
| `a`, `s`, `c`, `u` | sort center folder by Name, Size, Created, or Updated |
| `Ctrl+U`, `Ctrl+L` | refresh the view, redraw the screen |
| `g`, `Ctrl+G` | help; in a prompt or menu, where `g` is text, `Ctrl+G` |
| `Ctrl+E` | commands |
| `Escape` | close a prompt/dialog, stop a job, or clear Find |
| `q`, `Ctrl+Q` | quit |

Mouse-over moves focus (and in the left column updates the center and right
columns immediately). Click selects (and in the left column adds the item to
History). Clicking the toggle chevron to the left of any Explorer folder expands
or collapses that folder. In the center column, hover highlights a row;
single-click selects it across all three columns; double-click on a file opens
it via `tam-open`. Preview locking from 0.3.x has been removed.

On the left the arrows bring up each folder's contents as they move. The
left arrow goes up a level, and does nothing at `/`. The first row there is
`..`, or `/` at the top, where entries are listed as
`/boot/`. A narrowed list leaves that row out; the left
arrow still goes up.

In the center the right arrow opens a folder, or a link to one, because the
right column only describes those. On a file it goes to the right column,
where the arrows scroll the text. `Tab` always changes column.

`Enter` on a file asks `tam-open` for the program, and closing that comes
back to the same row. On a link it opens what the link names: a file opens
from here, and a folder is followed. When `tam-open` has something to say,
the text stays until `Enter`.

Gone since 0.3.7: `g g`, now `Home`; `g` always means help. Gone since
0.3.8: `G`, now `End`; `h`, now `Left` (twice from the center); and `l`,
now `Enter`. The menu still has Go to the parent folder.

In a find or path prompt, `Enter` accepts and `Escape` cancels. A find
that is accepted stays with its folder until the text is erased.

Since 0.3.17, `Alt+P` replaces `Ctrl+P` for entering a path. The command
is still **Enter a path** under `Ctrl+E`. This frees `Ctrl+P` for Pause.
`Ctrl+S` was replaced in 0.3.13 by plain `a`, `s`, `c` and `u`.

## In a window (0.3.18)

The keys are the same. The guide and the commands are one list, which
narrows as you type. The mouse does this too:

- A second press of a double click opens a file. The first press locks it,
  and the second takes that back.
- A right click on an entry opens its menu, under its name.
- A press on a list ends a line being typed: a narrowed list stays narrowed,
  and a rename or a path is dropped.
- `Ctrl+C` copies the selected text when some is selected in the column on
  the right, and the file otherwise.

## Copy, move and rename (0.3.14)

One entry and one job at a time. Progress and `[ Stop ]` are on the bottom
row, and Stop the copy or move is in the menu. Quitting while a job runs
asks first; closing the terminal stops it.

A folder is never replaced, or used to replace. A copy is made under a
hidden `.tam-file-part-` name and renamed into place when whole, so a
killed computer can leave such a part behind but never a half file under
the real name. A move to another filesystem removes each original only
after its copy has been read back and found the same.

`F2` does not work on the Linux console yet: `libtam` does not read the
sequence the console sends.

## Compost — delete and restore (0.3.16)

`Delete` (or **Move to Compost** in the menu) moves the chosen entry
directly into Compost (`$XDG_DATA_HOME/Trash`, defaulting to
`~/.local/share/Trash`) using the FreeDesktop Trash format (`files/` and
`info/*.trashinfo`). Because the move is reversible, it does not ask first.

**Open Compost** in the menu opens `$XDG_DATA_HOME/Trash/files`, where the
right column shows each entry's original path and deletion time. `Ctrl+Z`
(**Restore from Compost**) restores the chosen entry when browsing Compost,
or the most recently composted entry from this session when elsewhere. If a
file already exists at the original path, `tam-file` asks before replacing
it; folders are never replaced. Cross-filesystem moves use the same
verified copy-and-prune path as copy and move.

## Mouse

The pointer chooses the row it is over, and the next column shows it:

| Pointer | Over it | A click |
| --- | --- | --- |
| Folder on the left | its contents | locks it, or unlocks it |
| `..` on the left | the folder above | goes up |
| Folder in the center | its details | moves into it |
| File in the center | its details and text | locks it, or unlocks it |
| Link in the center | where it goes | goes there |

While a folder or file is locked (`*`), the choice still follows the
pointer but the next column does not change. A click on another one locks
that instead. A locked file also holds its folder. Where a terminal does
not report the pointer, a first click chooses a folder or link and a second
one opens it.

A click never opens a file; Open in the menu does. A right click opens the
row's menu; in a prompt it pastes. The wheel scrolls the
list under the pointer. The words on the bottom row, menu entries and
`Close` beside an error take a click. A click outside a box closes it.

## Planned with later phases

- `Ctrl+A` select all and copying several entries at once (PH03).
- `Ctrl+P` pauses a foreground child and `Ctrl+\` interrupts it when
  external previewers and search tools run (PH04).
- Prefix hints (`c`, `d`, `z`) appear only when a user binds chords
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

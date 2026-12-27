# PH01 compositor

`tam-file` 0.1.0 draws a three-pane Miller-column shell with `tam_tty`.
This is a layout proof, not a browser: the panes hold ten numbered
placeholders so cursor movement can be seen. PH02 replaces them with a
real folder model.

## The columns since 0.3.4

`src/ui.c` holds two lists (`struct tf_browser`, left and center) and one
file (`struct tf_preview`, right). Three functions carry the design:

- `follow` shows what is chosen, unless a lock holds it. Only the column in
  use changes the one beside it.
- `catch_up` chooses the row that waited for a list to load.
- `settle` puts the choice in the other columns back on what is shown.

Folders and files are both read a part at a time, so moving on drops the
rest.

## Opening a file since 0.3.9

`src/opener.c` suspends `libtam-tui`, runs `tam-open -- <full path>` in the
foreground, and resumes. `tam-open` owns every rule about file types.
`TAM_OPEN_HOLD=1` asks it to wait for `Enter` when it leaves text to read.
`src/ui.c` then reads the folder again, as `Ctrl+U` does.

## The screen since 0.3.0

`libtam-tui` draws the title row, the three panes, the status line, the
prompts, the menus and the help, and turns bytes from the terminal into
actions. `src/ui.c` says what each pane holds and what each action does;
`src/binds.c` holds the one table of actions. Panes share the width by
`[layout] ratios`; the right column closes first in a narrow window, then the
left.

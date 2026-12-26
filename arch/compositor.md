# PH01 compositor

`tam-file` 0.1.0 draws a three-pane Miller-column shell with `tam_tty`.
This is a layout proof, not a browser: the panes hold ten numbered
placeholders so cursor movement can be seen. PH02 replaces them with a
real folder model.

## The screen since 0.3.0

`libtam-tui` draws the title row, the three panes, the status line, the
prompts, the menus and the help, and turns bytes from the terminal into
actions. `src/ui.c` says what each pane holds and what each action does;
`src/binds.c` holds the one table of actions. Panes share the width by
`[layout] ratios`; the preview closes first in a narrow window, then the
parent.

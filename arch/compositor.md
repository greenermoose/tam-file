# PH01 compositor

`tam-file` 0.1.0 draws a three-pane Miller-column shell with `tam_tty`.
This is a layout proof, not a browser: the panes hold ten numbered
placeholders so cursor movement can be seen. PH02 replaces them with a
real folder model.

## Geometry

`src/layout.c` works in terminal cells. One row at the top holds tabs and
one at the bottom holds status and prompts. The remaining rows are split
between parent, current and preview columns. Ratios come from
`[layout] ratios` in `tam-file.ini` and default to `20 50 30`.

Every pane has a minimum width of 12 cells, so extreme ratios are clamped
and whole columns are moved between panes to fit exactly. A terminal
smaller than 40 columns or 12 rows collapses to one full-width pane;
zero-sized input still produces safe rectangles. `tests/test_layout.c`
checks normal, custom, narrow and zero-sized terminals.

## Drawing and input

`src/ui.c` writes complete lines at explicit cursor positions inside
`tam_tty_frame_begin`/`tam_tty_frame_end`. Padded lines overwrite the
previous frame without clearing the whole screen; synchronized output
keeps the redraw flicker-free. The theme selects ASCII `|` separators or
Unicode box drawing. `tam_uni_fit` clips UTF-8 text to a pane without
splitting a sequence.

`tam_key` decodes one byte stream into key events. Navigation uses
Up/Down for the cursor and Left/Right to step between panes; Home, End,
PageUp and PageDown move by edge or screen. `Enter` and `Ctrl+O` announce
the planned opener. `Ctrl+G` toggles the guidance line, `Ctrl+U` refreshes,
`Ctrl+L` clears and redraws, `Escape` cancels, and `Ctrl+Q` quits. These
defaults follow `keys/keybindings.md`; `keymap.ini` may rebind the five
named actions, and a conflicting key is refused.

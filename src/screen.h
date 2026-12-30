/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The three columns as text in a terminal, drawn through libtam-tui. */
#ifndef TAM_FILE_SCREEN_H
#define TAM_FILE_SCREEN_H

#include "ui.h"

/* One list, as the library asks for its rows. */
struct tf_pane {
	const struct tf_ui *ui;
	int column;
	bool show_time;
	char cell[NAME_MAX + 3]; /* "/", the name, a sign and NUL */
	char size[16];
	char created[24];
	char updated[24];
};

struct tf_screen {
	struct tf_ui *ui;
	tam_tui_t *tui;
	struct tf_pane panes[2];
};

/* Show `ui`, which has been set up, on `tui`. */
void tf_screen_open(struct tf_screen *s, struct tf_ui *ui, tam_tui_t *tui,
                    const tam_tui_actions_t *actions);
/* Draw one frame. */
int tf_screen_draw(struct tf_screen *s);

#endif

/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The VS Code-style explorer as text in a terminal, drawn through libtam-tui. */
#ifndef TAM_FILE_SCREEN_H
#define TAM_FILE_SCREEN_H

#include "ui.h"

#include <tam_render.h>

struct tf_pane {
	struct tf_ui *ui;
	int kind; /* 0..2 = TF_SEC_*, 3 = center, 4 = actions */
	bool show_time;
	char cell[NAME_MAX * 4 + 64];
	char sub[PATH_MAX + 32];
	char size[16];
	char created[24];
	char updated[24];
};

struct tf_screen {
	struct tf_ui *ui;
	tam_tui_t *tui;
	struct tf_pane panes[5];
	tam_tui_list_t actions_list;
	const tam_tui_actions_t *actions;
	bool guide_open;
	tam_tui_view_t guide;
	size_t guide_count;
	bool find_prompt_open;
	char find_before[256];
	/* Rendered preview lines for TUI */
	char rendered_path[PATH_MAX];
	size_t rendered_len;
	int rendered_cols;
	struct tam_render_buf rendered;
	size_t *r_lines;
	size_t r_line_count;
	size_t r_line_cap;
};

void tf_screen_open(struct tf_screen *s, struct tf_ui *ui, tam_tui_t *tui,
                    const tam_tui_actions_t *actions);
void tf_screen_close(struct tf_screen *s);
int tf_screen_draw(struct tf_screen *s);
void tf_screen_event(struct tf_screen *s, const tam_tui_event_t *ev);

#endif

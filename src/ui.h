/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The three-pane browser, drawn and driven through libtam-tui. */
#ifndef TAM_FILE_UI_H
#define TAM_FILE_UI_H

#include "binds.h"
#include "browser.h"
#include "config.h"

#include <limits.h>
#include <tam_tui.h>

enum tf_prompt {
	TF_PROMPT_NONE = 0,
	TF_PROMPT_FIND,
	TF_PROMPT_PATH
};

/* One list pane, as the library asks for its rows. */
struct tf_pane {
	const struct tf_browser *browser;
	char cell[NAME_MAX + 3]; /* "/", the name, a sign and NUL */
};

struct tf_ui {
	const struct tf_config *cfg;
	tam_tui_t *tui;
	const tam_tui_actions_t *actions;
	const char *startup_dir; /* the directory shown */
	char message[PATH_MAX];
	bool error;          /* the message is an error */
	int active;          /* 0 parent, 1 current */
	bool running;
	bool seek_parent;    /* put the parent pane on the current directory */
	bool seek_first;     /* put the cursor on the first entry after ".." */
	enum tf_prompt prompt;
	tam_tui_list_t lists[2];
	struct tf_pane panes[2];
	char filter_before[128];
	char history[32][PATH_MAX];
	size_t history_count;
	size_t history_index;
	struct {
		char path[PATH_MAX];
		enum tf_sort_mode sort_mode;
		char filter[128];
	} folders[32];
	size_t folder_count;
	struct tf_browser parent_browser;
	struct tf_browser current_browser;
};

void tf_ui_init(struct tf_ui *ui, tam_tui_t *tui,
                const tam_tui_actions_t *actions,
                const struct tf_config *cfg, const char *startup_dir);
void tf_ui_close(struct tf_ui *ui);
/* Read more of a directory that is still loading. */
void tf_ui_step(struct tf_ui *ui);
bool tf_ui_loading(const struct tf_ui *ui);
/* Draw one frame. */
int tf_ui_draw(struct tf_ui *ui);
void tf_ui_event(struct tf_ui *ui, const tam_tui_event_t *ev);
/* Show a line at the bottom until the next action. */
void tf_ui_message(struct tf_ui *ui, const char *text, bool error);

#endif

/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Three columns, drawn and driven through libtam-tui:
 *
 *   left    folders. The first row stands for the folder that holds the
 *           others: ".." opens it, and at the top it is "/" itself.
 *   center  what is in the folder chosen on the left.
 *   right   the details and text of the entry chosen in the center.
 *
 * Choosing follows the pointer and the arrow keys. A click locks a column:
 * the choice still moves, but what it shows stays until a click elsewhere.
 */
#ifndef TAM_FILE_UI_H
#define TAM_FILE_UI_H

#include "binds.h"
#include "browser.h"
#include "config.h"
#include "ops.h"
#include "preview.h"

#include <limits.h>
#include <tam_tui.h>

enum tf_prompt {
	TF_PROMPT_NONE = 0,
	TF_PROMPT_FIND,
	TF_PROMPT_PATH,
	TF_PROMPT_RENAME
};

/* The question waiting for yes or no. */
enum tf_ask {
	TF_ASK_NOTHING = 0,
	TF_ASK_REPLACE, /* replace a file and do `pending` */
	TF_ASK_STOP,    /* stop the job */
	TF_ASK_QUIT     /* stop the job and quit */
};

enum tf_column {
	TF_LEFT = 0,
	TF_CENTER,
	TF_RIGHT
};

struct tf_ui;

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

struct tf_ui {
	const struct tf_config *cfg;
	tam_tui_t *tui;
	const tam_tui_actions_t *actions;
	char message[PATH_MAX + 64];
	bool error;          /* the message is an error */
	int active;          /* the column that keys go to */
	bool open[3];        /* a narrow window closes columns */
	bool running;
	char folder[PATH_MAX]; /* the folder shown in the center */
	struct tf_browser browsers[2]; /* left and center */
	tam_tui_list_t lists[2];
	struct tf_pane panes[2];
	struct tf_preview preview;
	tam_tui_view_t view;
	bool locked[2];      /* what the column's choice shows stays */
	bool seeking[2];     /* choose a row when the list has loaded */
	char seek[NAME_MAX + 1]; /* that row in the center; "" for the first */
	enum tf_prompt prompt;
	enum tf_ask ask;
	struct tf_op pending;     /* waits for TF_ASK_REPLACE */
	struct tf_job job;        /* the one copy or move under way */
	char held[PATH_MAX];      /* what was copied or cut; "" for nothing */
	bool held_cut;
	char paste_into[PATH_MAX]; /* the folder a right click named, while its
	                            * menu is open; "" for the one on show */
	char renaming[PATH_MAX];  /* what the Rename prompt is for */
	char last_trashed[NAME_MAX + 1]; /* most recently moved to Compost */
	char find_before[128];           /* the narrowing before this find */
	char chosen_before[NAME_MAX + 1]; /* and the row */
	char history[32][PATH_MAX];
	size_t history_count;
	size_t history_index;
	struct {
		char path[PATH_MAX];
		enum tf_sort_mode sort_mode;
		bool sort_desc;
		char filter[128];
	} saved[32];
	size_t saved_count;
};

void tf_ui_init(struct tf_ui *ui, tam_tui_t *tui,
                const tam_tui_actions_t *actions,
                const struct tf_config *cfg, const char *startup_dir);
void tf_ui_close(struct tf_ui *ui);
/* Read more of a folder or file that is still loading. */
void tf_ui_step(struct tf_ui *ui);
bool tf_ui_loading(const struct tf_ui *ui);
/* Draw one frame. */
int tf_ui_draw(struct tf_ui *ui);
void tf_ui_event(struct tf_ui *ui, const tam_tui_event_t *ev);
/* Readable when the copy or move under way has news; -1 without one. */
int tf_ui_job_fd(const struct tf_ui *ui);
/* Take that news. */
void tf_ui_job_step(struct tf_ui *ui);
/* Show a line at the bottom until the next action. */
void tf_ui_message(struct tf_ui *ui, const char *text, bool error);

#endif

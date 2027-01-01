/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The VS Code-style explorer in a window, drawn through tam-atom. */
#ifndef TAM_FILE_WINDOW_H
#define TAM_FILE_WINDOW_H

#include "words.h"

#include <atom/bars.h>
#include <atom/reader.h>
#include <atom/rows.h>
#include <tam_render.h>
#include <tam_watch.h>

struct tf_window;

struct tf_win_rows {
	struct tf_window *window;
	int kind; /* 0..2 = TF_SEC_*, 3 = center */
	char name[NAME_MAX * 4 + 128];
	char sub[PATH_MAX + 32];
	char size[16], created[24], updated[24];
	/* Cache key to avoid unnecessary refreshes during hover */
	char path[PATH_MAX];
	size_t count;
	bool complete;
	bool sorted_desc;
	int sort_mode;
};

struct tf_window {
	struct tf_ui *ui;
	tam_tui_actions_t *actions;
	tam_tui_press_t press;
	char hints[160];

	atom_widget *win, *header;
	/* Persistent top Find surface */
	atom_widget *find_entry, *regex_btn, *clear_btn, *find_note, *find_scope;
	bool syncing_find, regex_on, find_err_on;
	/* Main 3-column split */
	atom_widget *outer, *inner;
	/* Left column: unified collapsible Matches, Explorer, History canvas */
	atom_widget *left_scroll, *left_list;
	size_t left_total;
	size_t left_cur;
	bool left_active, left_locked, left_restore;
	int left_restore_y, left_restore_h;
	size_t left_counts[TF_SEC_COUNT];
	unsigned left_open_mask;
	char left_sel_path[PATH_MAX];
	int left_sel_sec;
	/* Center column: mode bar + folder table + file reader */
	atom_widget *center_bar, *center_info;
	atom_widget *raw_btn, *render_btn;
	bool raw_on, render_on;
	atom_widget *center_list;
	struct tf_win_rows center_rows;
	atom_widget *reader;
	/* Right column: Details + Actions */
	atom_widget *details[TF_DETAIL_COUNT], *detail_labels[TF_DETAIL_COUNT];
	atom_widget *action_groups[TF_ACTIONS_MAX];
	atom_widget *action_btns[TF_ACTIONS_MAX];
	bool action_danger[TF_ACTIONS_MAX];
	char action_labels[TF_ACTIONS_MAX][128];
	/* Bottom prompt overlay & status */
	atom_widget *bar, *status;

	double shares[2];
	int focus_kind;     /* last synced enum tf_focus */
	size_t focus_act;   /* last synced action_index */
	bool alert, bad_note;
	char title[PATH_MAX + 16];

	/* Preview / rendered document state */
	char text_path[PATH_MAX];
	size_t text_len, text_top;
	bool using_rendered;
	int rendered_cols;
	struct tam_render_buf rendered;

	/* Double-click tracking */
	char pressed[PATH_MAX];
	/* Context menu state */
	bool menu_press, menu_wanted;
	char menu_for[PATH_MAX];

	/* External folder watches & timers */
	tam_watch_t *watch;
	int watch_id;
	char watched[PATH_MAX];
	int64_t looked;
	int later;
	int job_fd, keys_fd;
	bool over;
	int code;
};

int tf_window_open(struct tf_window *w, atom_widget *win, struct tf_ui *ui,
                   tam_tui_actions_t *actions);
bool tf_window_key(void *data, const tam_key_event_t *key);
void tf_window_action(struct tf_window *w, const char *id);
void tf_window_answer(struct tf_window *w, const char *text);
void tf_window_close(struct tf_window *w);

#define TF_NO_WINDOW (-1)
int tf_window_run(const struct tf_config *cfg, tam_tui_actions_t *actions,
                  const char *startup_dir, const char *note, char *why,
                  size_t cap);

#endif

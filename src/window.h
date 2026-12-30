/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The three columns in a window, drawn through tam-atom. main.c needs only
 * tf_window_run; the rest is here for tests/test_window.c, which draws into
 * memory. */
#ifndef TAM_FILE_WINDOW_H
#define TAM_FILE_WINDOW_H

#include "ui.h"

#include <atom/bars.h>
#include <atom/reader.h>
#include <atom/rows.h>
#include <tam_watch.h>

struct tf_window;

/* One list, as the widget asks for its rows. */
struct tf_rows {
	struct tf_window *window;
	int column;
	char name[NAME_MAX * 4 + 4];
	char size[16], created[24], updated[24];
	/* What the widget was last told. */
	char path[PATH_MAX];
	char filter[128];
	size_t count, total, shown;
	bool complete, locked;
};

struct tf_window {
	struct tf_ui *ui;
	tam_tui_actions_t *actions;
	tam_tui_press_t press;
	char hints[160];
	atom_widget *win, *outer, *inner; /* left | (center | right) */
	atom_widget *lists[2];
	atom_widget *details[7];
	atom_widget *header, *reader, *bar, *status;
	struct tf_rows rows[2];
	double shares[2];    /* of outer and inner, while a column is closed */
	int focus;           /* the column that has the keyboard */
	bool alert, bad_note; /* styles in use */
	char title[PATH_MAX + 16];

	/* What the reader shows. */
	char text_path[PATH_MAX];
	size_t text_len, text_top;

	/* A press on a file, which a second one opens. */
	char pressed[PATH_MAX];
	bool locked_before;
	/* The menu of a right click: opened after the press, for this entry. */
	bool menu_press, menu_wanted;
	char menu_for[PATH_MAX];

	/* Changes to the folders on show. */
	tam_watch_t *watch;
	int watch_ids[2];
	char watched[2][PATH_MAX];
	int64_t looked;      /* when they were last read again */
	int later;           /* the timer for changes that came too soon */
	int job_fd, keys_fd; /* being watched, or -1 */
	bool over;
	int code;
};

/* Show `ui`, which has been set up, in win. Takes `actions` over. -1 without
 * memory. */
int tf_window_open(struct tf_window *w, atom_widget *win, struct tf_ui *ui,
                   tam_tui_actions_t *actions);
/* A key press in a column. */
bool tf_window_key(void *data, const tam_key_event_t *key);
/* Do one action of the table by its name. */
void tf_window_action(struct tf_window *w, const char *id);
/* The line typed in the bar, or NULL for Escape. */
void tf_window_answer(struct tf_window *w, const char *text);
/* A left press on a row, or ATOM_ROWS_NONE; again: twice at once. */
void tf_window_press(struct tf_window *w, int column, size_t row, bool again);
/* A right press on a row. The menu opens on the next turn of the loop. */
void tf_window_menu(struct tf_window *w, int column, size_t row);
void tf_window_close(struct tf_window *w);

#define TF_NO_WINDOW (-1)
/* The whole program in a window: its exit status, or TF_NO_WINDOW with the
 * reason in `why`, and then `actions` is untouched. `note` is shown first. */
int tf_window_run(const struct tf_config *cfg, tam_tui_actions_t *actions,
                  const char *startup_dir, const char *note, char *why,
                  size_t cap);

#endif

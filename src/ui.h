/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The file manager without a screen: VS Code-style collapsible explorer core.
 *
 * Layout model shared by screen.c (terminal) and window.c (window):
 *   top     persistent Find files and folders input with regex toggle
 *   left    Matches, Explorer (rooted at "/"), and History
 *   center  sortable folder table OR file viewer (raw / rendered)
 *   right   Details metadata and context-sensitive Actions panel
 *
 * Exactly one item is always selected from the left column. Mouse-over and
 * Up/Down move focus and update center + right immediately; Enter or click
 * selects and adds the item to History.
 */
#ifndef TAM_FILE_UI_H
#define TAM_FILE_UI_H

#include "binds.h"
#include "browser.h"
#include "config.h"
#include "find.h"
#include "ops.h"
#include "preview.h"
#include "tree.h"

#include <limits.h>
#include <tam_render.h>
#include <tam_tui.h>

#define TF_HISTORY_MAX 64
#define TF_ACTIONS_MAX 16

enum tf_prompt {
	TF_PROMPT_NONE = 0,
	TF_PROMPT_PATH,
	TF_PROMPT_RENAME,
	TF_PROMPT_NEW_FOLDER,
	TF_PROMPT_NEW_FILE
};

/* The question waiting for yes or no. */
enum tf_ask {
	TF_ASK_NOTHING = 0,
	TF_ASK_REPLACE, /* replace a file and do `pending` */
	TF_ASK_STOP,    /* stop the job */
	TF_ASK_QUIT     /* stop the job and quit */
};

enum tf_focus {
	TF_FOCUS_FIND = 0,
	TF_FOCUS_REGEX,
	TF_FOCUS_MATCHES,
	TF_FOCUS_EXPLORER,
	TF_FOCUS_HISTORY,
	TF_FOCUS_CENTER,
	TF_FOCUS_ACTION
};

enum tf_left_section {
	TF_SEC_MATCHES = 0,
	TF_SEC_EXPLORER,
	TF_SEC_HISTORY,
	TF_SEC_COUNT
};

struct tf_history_item {
	char path[PATH_MAX];
	enum tf_entry_kind kind;
	bool broken_link;
};

struct tf_ui_action_item {
	const char *id;
	const char *label;
	bool enabled;
	bool danger;
};

struct tf_ui;

/* What a face does for the core. */
struct tf_face {
	/* Ask for a line of text: TAM_TUI_EVENT_CHANGE while it is typed, then
	 * SUBMIT or CANCEL. -1 if it cannot. */
	int (*prompt)(void *data, const char *label, const char *submit,
	              const char *initial);
	/* Ask a question that No answers by itself, with TAM_TUI_EVENT_ANSWER
	 * or CANCEL. -1 if it cannot. */
	int (*confirm)(void *data, const char *question);
	void (*help)(void *data);
	/* Every action, or those for the entry chosen, under its name. */
	void (*menu)(void *data, bool all);
	/* The press being handled opened the menu. */
	bool (*menu_open)(void *data);
	void (*redraw)(void *data);
	/* Show a file in the program for it. True when that worked. `why` gets
	 * what there is to say, and stays "" for nothing. */
	bool (*open)(void *data, const char *path, char *why, size_t cap);
	/* Copy text to clipboard. Optional (may be NULL). */
	bool (*copy_text)(void *data, const char *text);
	void *data;
};

struct tf_ui {
	const struct tf_config *cfg;
	struct tf_face face;
	char message[PATH_MAX + 64];
	bool error;
	bool running;

	enum tf_focus focus;
	bool open[3]; /* face hides right, then left when very narrow */

	/* Left column sections */
	bool sec_open[TF_SEC_COUNT];
	tam_tui_list_t sec_lists[TF_SEC_COUNT];
	enum tf_left_section selected_section;
	bool explorer_locked;

	/* Explorer tree rooted at "/" */
	struct tf_tree tree;

	/* Find files & folders state */
	struct tf_find find;
	char find_query[256];
	char find_root[PATH_MAX];
	bool find_regex;

	/* History (session-only, most recent first) */
	struct tf_history_item history[TF_HISTORY_MAX];
	size_t history_count;

	/* Single selected item from left column (always valid) */
	char selected_path[PATH_MAX];
	char selected_dir[PATH_MAX]; /* selected_path if dir, else parent */
	enum tf_entry_kind selected_kind;
	bool selected_broken;

	/* Center column: folder table OR file preview */
	struct tf_browser center;
	tam_tui_list_t center_list;
	bool center_seeking;
	char center_seek[NAME_MAX + 1];

	struct tf_preview preview;
	tam_tui_view_t view;
	bool render_mode; /* false = raw, true = rendered */
	enum tf_entry_kind preview_kind;
	bool preview_has_meta;
	off_t preview_size;
	time_t preview_btime;
	time_t preview_mtime;
	bool preview_has_btime;

	/* Right column actions for current selection */
	struct tf_ui_action_item actions[TF_ACTIONS_MAX];
	size_t action_count;
	size_t action_index;

	/* Prompts, confirms, async file jobs */
	enum tf_prompt prompt;
	enum tf_ask ask;
	struct tf_op pending;
	struct tf_job job;
	char held[PATH_MAX];
	bool held_cut;
	char paste_into[PATH_MAX];
	char (*paste_queue)[PATH_MAX];
	size_t paste_queue_count;
	size_t paste_queue_pos;
	bool paste_queue_cut;
	char paste_queue_dest[PATH_MAX];
	char **cut_done_paths;
	size_t cut_done_count;
	char renaming[PATH_MAX];
	char last_trashed[NAME_MAX + 1];

	/* Per-folder sort memory */
	struct {
		char path[PATH_MAX];
		enum tf_sort_mode sort_mode;
		bool sort_desc;
	} saved[32];
	size_t saved_count;
};

void tf_ui_init(struct tf_ui *ui, const struct tf_config *cfg,
                const char *startup_dir);
void tf_ui_close(struct tf_ui *ui);
void tf_ui_step(struct tf_ui *ui);
bool tf_ui_loading(const struct tf_ui *ui);
void tf_ui_event(struct tf_ui *ui, const tam_tui_event_t *ev);
int tf_ui_job_fd(const struct tf_ui *ui);
void tf_ui_job_step(struct tf_ui *ui);
void tf_ui_refresh(struct tf_ui *ui);
void tf_ui_message(struct tf_ui *ui, const char *text, bool error);

/* Focus cycling (exact Tab / Shift+Tab order). */
void tf_ui_focus_set(struct tf_ui *ui, enum tf_focus focus);
void tf_ui_focus_step(struct tf_ui *ui, int delta);

/* Find controls. */
void tf_ui_set_find(struct tf_ui *ui, const char *query);
void tf_ui_toggle_regex(struct tf_ui *ui);

/* Left column controls. */
void tf_ui_section_toggle(struct tf_ui *ui, enum tf_left_section sec);
size_t tf_ui_left_count(struct tf_ui *ui, enum tf_left_section sec);
bool tf_ui_left_info(struct tf_ui *ui, enum tf_left_section sec, size_t index,
                     const char **path, const char **label,
                     enum tf_entry_kind *kind, bool *broken);
void tf_ui_left_hover(struct tf_ui *ui, enum tf_left_section sec, size_t index);
void tf_ui_left_click(struct tf_ui *ui, enum tf_left_section sec, size_t index);
void tf_ui_left_context(struct tf_ui *ui, enum tf_left_section sec, size_t index);
void tf_ui_explorer_toggle(struct tf_ui *ui, size_t index);

/* Center column controls. */
bool tf_ui_selected_is_dir(const struct tf_ui *ui);
const struct tf_browser_entry *tf_ui_center_chosen(const struct tf_ui *ui);
void tf_ui_center_hover(struct tf_ui *ui, size_t index);
void tf_ui_center_click(struct tf_ui *ui, size_t index, bool again);
void tf_ui_set_render(struct tf_ui *ui, bool rendered);
enum tam_render_format tf_ui_preview_format(const struct tf_ui *ui);

/* Action runner (from buttons, menu, or keybinds). */
void tf_ui_action_run(struct tf_ui *ui, const char *id);
void tf_ui_panel_action(struct tf_ui *ui, size_t index);

/* Path helpers. */
bool tf_is_top(const char *path);
const char *tf_base_name(const char *path);
void tf_parent_of(const char *path, char out[PATH_MAX]);

#endif

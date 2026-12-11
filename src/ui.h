/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The PH01 three-pane shell: drawing and key handling on tam_tty. */
#ifndef TAM_FILE_UI_H
#define TAM_FILE_UI_H

#include "config.h"
#include "layout.h"
#include "browser.h"

#include <limits.h>
#include <tam_key.h>
#include <tam_tty.h>

struct tf_ui {
	const struct tf_config *cfg;
	tam_tty_t *tty;
	struct tf_layout layout;
	const char *startup_dir;
	char message[160];
	int cursor[3];
	int active;
	bool running;
	bool guidance;
	bool filtering;
	bool finding;
	bool entering_path;
	bool g_pending;
	char filter_before[128];
	char find[128];
	char path_prompt[PATH_MAX];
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

void tf_ui_init(struct tf_ui *ui, tam_tty_t *tty,
                const struct tf_config *cfg, const char *startup_dir);
void tf_ui_resize(struct tf_ui *ui);
void tf_ui_draw(struct tf_ui *ui, bool clear_screen);
void tf_ui_key(struct tf_ui *ui, const tam_key_event_t *ev);
void tf_ui_message(struct tf_ui *ui, const char *text);
void tf_ui_step(struct tf_ui *ui);

#endif

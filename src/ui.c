/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-file: the three-pane browser. libtam-tui draws the screen, lists,
 * status line, prompts, menus and help; this file holds what they show
 * and what each action does.
 */
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifndef TAM_FILE_VERSION
#define TAM_FILE_VERSION "unknown"
#endif

/* ---- Paths and folder state ----------------------------------------- */

static bool resolve_dir(const char *path, char resolved[PATH_MAX])
{
	if (!path || !*path)
		return false;
	if (path[0] == '/') {
		snprintf(resolved, PATH_MAX, "%s", path);
		return true;
	}
	char cwd[PATH_MAX];
	if (!getcwd(cwd, sizeof cwd))
		return false;
	return snprintf(resolved, PATH_MAX, "%s/%s", cwd, path) < PATH_MAX;
}

static void parent_of(const char *path, char parent[PATH_MAX])
{
	snprintf(parent, PATH_MAX, "%s", path);
	size_t len = strlen(parent);
	while (len > 1 && parent[len - 1] == '/')
		parent[--len] = '\0';
	char *slash = len > 1 ? strrchr(parent, '/') : NULL;
	if (slash)
		*slash = '\0';
	if (!slash || !*parent)
		snprintf(parent, PATH_MAX, "/");
}

static bool join(char out[PATH_MAX], const char *dir, const char *name)
{
	size_t len = strlen(dir);
	const char *sep = len && dir[len - 1] == '/' ? "" : "/";
	return snprintf(out, PATH_MAX, "%s%s%s", dir, sep, name) < PATH_MAX;
}

static size_t find_folder_state(const struct tf_ui *ui, const char *path)
{
	for (size_t i = 0; i < ui->folder_count; i++)
		if (strcmp(ui->folders[i].path, path) == 0)
			return i;
	return ui->folder_count;
}

static void save_browser_state(struct tf_ui *ui,
                               const struct tf_browser *browser)
{
	if (!browser->path)
		return;
	size_t i = find_folder_state(ui, browser->path);
	if (i == ui->folder_count) {
		if (i >= sizeof ui->folders / sizeof ui->folders[0])
			return;
		snprintf(ui->folders[i].path, sizeof ui->folders[i].path,
		         "%s", browser->path);
		ui->folder_count++;
	}
	ui->folders[i].sort_mode = browser->sort_mode;
	snprintf(ui->folders[i].filter, sizeof ui->folders[i].filter,
	         "%s", browser->filter);
}

static void restore_browser_state(struct tf_ui *ui, struct tf_browser *browser)
{
	if (!browser->path)
		return;
	size_t i = find_folder_state(ui, browser->path);
	if (i < ui->folder_count) {
		tf_browser_set_sort(browser, ui->folders[i].sort_mode);
		tf_browser_set_filter(browser, ui->folders[i].filter);
	}
}

/* Nothing is above "/": its parent pane stays empty and takes no focus. */
static bool has_parent(const struct tf_ui *ui)
{
	return ui->parent_browser.path != NULL;
}

/* Show `path`, which is absolute. */
static void load(struct tf_ui *ui, const char *path)
{
	char resolved[PATH_MAX], parent[PATH_MAX];
	snprintf(resolved, sizeof resolved, "%s", path);
	parent_of(resolved, parent);
	save_browser_state(ui, &ui->current_browser);
	save_browser_state(ui, &ui->parent_browser);
	tf_browser_cancel(&ui->current_browser);
	tf_browser_cancel(&ui->parent_browser);
	if (tf_browser_start(&ui->current_browser, resolved,
	                     ui->cfg->show_hidden) != 0)
		tf_ui_message(ui, "Cannot read this directory", true);
	bool top = strcmp(resolved, parent) == 0;
	if (!top)
		tf_browser_add_up(&ui->current_browser, parent);
	ui->startup_dir = ui->current_browser.path;
	if (top) {
		ui->parent_browser.complete = true;
		ui->active = 1;
	} else {
		(void)tf_browser_start(&ui->parent_browser, parent,
		                       ui->cfg->show_hidden);
	}
	restore_browser_state(ui, &ui->current_browser);
	restore_browser_state(ui, &ui->parent_browser);
	memset(ui->lists, 0, sizeof ui->lists);
	ui->seek_parent = !top;
	ui->seek_first = true;
}

static void navigate(struct tf_ui *ui, const char *path)
{
	char resolved[PATH_MAX];
	if (!resolve_dir(path, resolved))
		return;
	load(ui, resolved);
	if (strcmp(ui->history[ui->history_index], resolved) == 0)
		return;
	size_t max = sizeof ui->history / sizeof ui->history[0];
	ui->history_count = ui->history_index + 1;
	if (ui->history_count == max) {
		memmove(ui->history, ui->history + 1,
		        sizeof ui->history - sizeof ui->history[0]);
		ui->history_count--;
	}
	snprintf(ui->history[ui->history_count], sizeof ui->history[0],
	         "%s", resolved);
	ui->history_index = ui->history_count++;
}

static void history_back(struct tf_ui *ui)
{
	if (ui->history_index == 0) {
		tf_ui_message(ui, "No earlier directory", false);
		return;
	}
	load(ui, ui->history[--ui->history_index]);
}

/* ---- The panes ------------------------------------------------------ */

static struct tf_browser *browser_of(struct tf_ui *ui, int pane)
{
	return pane == 0 ? &ui->parent_browser : &ui->current_browser;
}

static size_t count_of(struct tf_ui *ui, int pane)
{
	return browser_of(ui, pane)->visible_count;
}

/* The first entry, or ".." when the folder holds nothing else. */
static size_t first_row(const struct tf_browser *browser)
{
	size_t up = tf_browser_up_rows(browser);
	return browser->visible_count > up ? up : 0;
}

static const struct tf_browser_entry *current_entry(struct tf_ui *ui, int pane)
{
	return tf_browser_get(browser_of(ui, pane), ui->lists[pane].current);
}

static size_t pane_count(void *ctx)
{
	return ((struct tf_pane *)ctx)->browser->visible_count;
}

static void pane_row(void *ctx, size_t index, tam_tui_row_t *out)
{
	struct tf_pane *pane = ctx;
	const struct tf_browser_entry *entry =
		tf_browser_get(pane->browser, index);
	if (!entry)
		return;
	const char *suffix = entry->kind == TF_ENTRY_DIRECTORY ? "/" :
	                     entry->kind == TF_ENTRY_SYMLINK ? "@" : "";
	/* A leading "/" says that there is no folder above this list. */
	const char *top = strcmp(pane->browser->path, "/") == 0 ? "/" : "";
	snprintf(pane->cell, sizeof pane->cell, "%s%s%s", top, entry->name,
	         suffix);
	out->cells[0] = pane->cell;
}

bool tf_ui_loading(const struct tf_ui *ui)
{
	return !ui->parent_browser.complete || !ui->current_browser.complete;
}

void tf_ui_step(struct tf_ui *ui)
{
	if (!ui->parent_browser.complete)
		(void)tf_browser_step(&ui->parent_browser, 64);
	if (!ui->current_browser.complete)
		(void)tf_browser_step(&ui->current_browser, 64);
	if (ui->seek_first && ui->current_browser.complete) {
		ui->seek_first = false;
		ui->lists[1].current = first_row(&ui->current_browser);
	}
	if (!ui->seek_parent || !ui->parent_browser.complete ||
	    !ui->current_browser.path)
		return;
	ui->seek_parent = false;
	const char *slash = strrchr(ui->current_browser.path, '/');
	if (!slash)
		return;
	for (size_t i = 0; i < ui->parent_browser.visible_count; i++) {
		const struct tf_browser_entry *entry =
			tf_browser_get(&ui->parent_browser, i);
		if (strcmp(entry->name, slash + 1) == 0) {
			ui->lists[0].current = i;
			return;
		}
	}
}

/* ---- Drawing -------------------------------------------------------- */

void tf_ui_message(struct tf_ui *ui, const char *text, bool error)
{
	snprintf(ui->message, sizeof ui->message, "%s", text ? text : "");
	ui->error = error;
}

static void draw_list(struct tf_ui *ui, int pane, tam_tui_rect_t area)
{
	if (area.cols <= 0 || area.rows <= 0)
		return;
	struct tf_browser *browser = browser_of(ui, pane);
	size_t up = tf_browser_up_rows(browser);
	if (browser->failed && browser->visible_count == up) {
		tam_tui_put(ui->tui, area, (int)up, 1, browser->error,
		            TAM_TUI_NUL, TAM_TUI_ROLE_ERROR);
		if (!up)
			return;
		area.rows = 1;
	}
	ui->panes[pane].browser = browser;
	const tam_tui_list_model_t model = {
		pane_count, pane_row, &ui->panes[pane], NULL, 0
	};
	tam_tui_list_draw(ui->tui, area, &ui->lists[pane], &model,
	                  ui->active == pane);
}

static void describe(const struct tf_browser_entry *entry, char *out,
                     size_t cap)
{
	static const char *const units[] = { "KiB", "MiB", "GiB", "TiB" };
	char size[32];
	double value = (double)entry->size;
	if (entry->size < 1024) {
		snprintf(size, sizeof size, "%lld bytes",
		         (long long)entry->size);
	} else {
		int unit = -1;
		do {
			value /= 1024;
			unit++;
		} while (value >= 1024 && unit < 3);
		snprintf(size, sizeof size, "%.1f %s", value, units[unit]);
	}

	char when[32] = "";
	time_t now = time(NULL);
	struct tm then_tm, now_tm;
	if (localtime_r(&entry->mtime, &then_tm) &&
	    localtime_r(&now, &now_tm)) {
		bool same_day = then_tm.tm_year == now_tm.tm_year &&
		                then_tm.tm_yday == now_tm.tm_yday;
		double age = difftime(now, entry->mtime);
		if (same_day)
			snprintf(when, sizeof when, "today");
		else
			(void)strftime(when, sizeof when,
			               age >= 0 && age < 6 * 86400 ?
			               "%A" : "%Y-%m-%d", &then_tm);
	}
	snprintf(out, cap, "%s, changed %s", size, when);
}

static void draw_preview(struct tf_ui *ui, tam_tui_rect_t area)
{
	const struct tf_browser_entry *entry = current_entry(ui, 1);
	if (!entry || area.cols <= 0)
		return;
	tam_tui_put(ui->tui, area, 0, 1, entry->name, TAM_TUI_NUL,
	            TAM_TUI_ROLE_TITLE);
	char line[96];
	describe(entry, line, sizeof line);
	tam_tui_put(ui->tui, area, 1, 1, line, TAM_TUI_NUL, TAM_TUI_ROLE_DIM);
}

static void draw_panes(struct tf_ui *ui)
{
	const int *ratios = ui->cfg->ratios;
	/* The preview closes first, then the parent. */
	const tam_tui_pane_t sizes[3] = {
		{ 12, ratios[0], 2 },
		{ 20, ratios[1], 3 },
		{ 16, ratios[2], 1 },
	};
	tam_tui_rect_t body = tam_tui_body(ui->tui), area[3];
	if (tam_tui_split(ui->tui, body, TAM_TUI_SIDE_BY_SIDE, sizes, 3,
	                  area) < 0)
		return;
	if (ui->cfg->borders == TF_BORDERS_ASCII) {
		/* Draw over the lines only: names keep their characters. */
		bool first = true;
		for (int i = 0; i < 3; i++) {
			if (area[i].cols <= 0)
				continue;
			if (!first)
				for (int y = 0; y < body.rows; y++)
					tam_tui_put(ui->tui, body, y,
					            area[i].col - 1 - body.col, "|",
					            1, TAM_TUI_ROLE_BORDER);
			first = false;
		}
	}
	if (area[0].cols <= 0)
		ui->active = 1;
	if (has_parent(ui))
		draw_list(ui, 0, area[0]);
	draw_list(ui, 1, area[1]);
	draw_preview(ui, area[2]);
}

static void draw_status(struct tf_ui *ui)
{
	struct tf_browser *browser = browser_of(ui, ui->active);
	char state[256];
	/* ".." is not one of the entries counted: on it, the row is 0. */
	size_t up = tf_browser_up_rows(browser);
	size_t count = browser->visible_count - up;
	int n = snprintf(state, sizeof state, "%zu/%zu   sort: %s",
	                 count ? ui->lists[ui->active].current + 1 - up : 0, count,
	                 tf_browser_sort_name(browser->sort_mode));
	if (*browser->filter && n > 0 && (size_t)n < sizeof state)
		snprintf(state + n, sizeof state - (size_t)n, "   find: %s",
		         browser->filter);
	if (ui->error) {
		const tam_tui_status_t status = {
			.left = ui->message, .left_role = TAM_TUI_ROLE_ERROR
		};
		tam_tui_status(ui->tui, &status);
		static const tam_tui_button_t close = { "Close", "cancel" };
		tam_tui_rect_t screen = tam_tui_screen(ui->tui);
		tam_tui_rect_t corner = { screen.rows - 1, screen.cols - 10,
		                          1, 10 };
		if (corner.col > 0)
			(void)tam_tui_buttons(ui->tui, corner, 0, &close, 1,
			                      SIZE_MAX);
		return;
	}
	const tam_tui_status_t status = {
		.left = *ui->message ? ui->message : state,
		.hints = tam_tui_hints(ui->tui),
		.version = TAM_FILE_VERSION,
	};
	tam_tui_status(ui->tui, &status);
}

int tf_ui_draw(struct tf_ui *ui)
{
	const struct tf_browser_entry *entry = current_entry(ui, ui->active);
	tam_tui_menu_title(ui->tui, entry ? entry->name : NULL);
	tam_tui_frame_begin(ui->tui);
	(void)tam_tui_title(ui->tui, "tam-file", ui->startup_dir);
	draw_panes(ui);
	if (ui->prompt == TF_PROMPT_FIND) {
		size_t up = tf_browser_up_rows(browser_of(ui, ui->active));
		size_t count = count_of(ui, ui->active) - up;
		char note[64];
		if (count)
			snprintf(note, sizeof note, "%zu of %zu",
			         ui->lists[ui->active].current + 1 - up, count);
		else
			snprintf(note, sizeof note, "no match");
		tam_tui_prompt_note(ui->tui, note);
	}
	draw_status(ui);
	return tam_tui_frame_end(ui->tui);
}

/* Highlight and borders from theme.ini; "reverse" is the library's own. */
static void apply_theme(struct tf_ui *ui)
{
	tam_tui_style_t style = { -1, -1, 0 };
	switch (ui->cfg->highlight) {
	case TF_HIGHLIGHT_REVERSE:
		return;
	case TF_HIGHLIGHT_UNDERLINE:
		style.attrs = TAM_TUI_UNDERLINE;
		break;
	case TF_HIGHLIGHT_BOLD:
		style.attrs = TAM_TUI_BOLD;
		break;
	case TF_HIGHLIGHT_NONE:
		break;
	}
	for (tam_tui_colors_t set = TAM_TUI_COLORS_256;
	     set <= TAM_TUI_COLORS_NONE; set++)
		(void)tam_tui_style(ui->tui, set, TAM_TUI_ROLE_CURRENT, style);
}

/* ---- Start and stop ------------------------------------------------- */

void tf_ui_init(struct tf_ui *ui, tam_tui_t *tui,
                const tam_tui_actions_t *actions,
                const struct tf_config *cfg, const char *startup_dir)
{
	memset(ui, 0, sizeof *ui);
	ui->cfg = cfg;
	ui->tui = tui;
	ui->actions = actions;
	ui->running = true;
	ui->active = 1;
	char resolved[PATH_MAX];
	if (!resolve_dir(startup_dir, resolved))
		snprintf(resolved, sizeof resolved, "%s", startup_dir);
	snprintf(ui->history[0], sizeof ui->history[0], "%s", resolved);
	ui->history_count = 1;
	apply_theme(ui);
	tam_tui_use(tui, actions, TF_VIEW);
	load(ui, resolved);
}

void tf_ui_close(struct tf_ui *ui)
{
	tf_browser_cancel(&ui->parent_browser);
	tf_browser_cancel(&ui->current_browser);
}

/* ---- Actions -------------------------------------------------------- */

static void refresh(struct tf_ui *ui)
{
	char path[PATH_MAX];
	if (!ui->current_browser.path)
		return;
	snprintf(path, sizeof path, "%s", ui->current_browser.path);
	load(ui, path);
}

static void go_up(struct tf_ui *ui)
{
	char parent[PATH_MAX];
	if (!ui->current_browser.path)
		return;
	parent_of(ui->current_browser.path, parent);
	navigate(ui, parent);
}

/* Enter a directory; with `say`, explain what cannot be opened. */
static void open_entry(struct tf_ui *ui, bool say)
{
	const struct tf_browser_entry *entry = current_entry(ui, ui->active);
	if (!entry) {
		if (say)
			tf_ui_message(ui, "No entry selected", false);
		return;
	}
	if (tf_browser_is_up(entry)) {
		go_up(ui);
		return;
	}
	if (entry->kind != TF_ENTRY_DIRECTORY) {
		if (say)
			tf_ui_message(ui, "Opening files is not available yet",
			              false);
		return;
	}
	char path[PATH_MAX];
	if (join(path, browser_of(ui, ui->active)->path, entry->name))
		navigate(ui, path);
}

static void start_prompt(struct tf_ui *ui, enum tf_prompt prompt)
{
	tam_tui_prompt_options_t options = { .label = "Path", .submit = "Open" };
	if (prompt == TF_PROMPT_FIND) {
		struct tf_browser *browser = browser_of(ui, ui->active);
		snprintf(ui->filter_before, sizeof ui->filter_before,
		         "%s", browser->filter);
		options.label = "Find";
		options.submit = "Keep";
		options.initial = ui->filter_before;
	}
	if (tam_tui_prompt(ui->tui, &options) == 0)
		ui->prompt = prompt;
}

/* The next or previous row of a narrowed list, going round. */
static void find_step(struct tf_ui *ui, int direction)
{
	struct tf_browser *browser = browser_of(ui, ui->active);
	size_t count = browser->visible_count;
	if (!*browser->filter || !count) {
		tf_ui_message(ui, "Nothing to find; press / first", false);
		return;
	}
	tam_tui_list_t *list = &ui->lists[ui->active];
	list->current = (list->current + count + (size_t)direction) % count;
}

static void act(struct tf_ui *ui, const char *id)
{
	tam_tui_list_t *list = &ui->lists[ui->active];
	tf_ui_message(ui, "", false);
	if (tam_tui_list_action(list, count_of(ui, ui->active), id))
		return;
	if (strcmp(id, "guidance") == 0) {
		(void)tam_tui_help(ui->tui);
	} else if (strcmp(id, "execute") == 0) {
		(void)tam_tui_menu(ui->tui, true);
	} else if (strcmp(id, "quit") == 0) {
		ui->running = false;
	} else if (strcmp(id, "open") == 0) {
		open_entry(ui, true);
	} else if (strcmp(id, "enter") == 0) {
		open_entry(ui, false);
	} else if (strcmp(id, "parent") == 0) {
		go_up(ui);
	} else if (strcmp(id, "left") == 0) {
		ui->active = has_parent(ui) ? 0 : 1;
	} else if (strcmp(id, "right") == 0) {
		ui->active = 1;
	} else if (strcmp(id, "next-pane") == 0 ||
	           strcmp(id, "previous-pane") == 0) {
		ui->active = has_parent(ui) ? !ui->active : 1;
	} else if (strcmp(id, "find") == 0) {
		start_prompt(ui, TF_PROMPT_FIND);
	} else if (strcmp(id, "find-next") == 0) {
		find_step(ui, 1);
	} else if (strcmp(id, "find-previous") == 0) {
		find_step(ui, -1);
	} else if (strcmp(id, "path") == 0) {
		start_prompt(ui, TF_PROMPT_PATH);
	} else if (strcmp(id, "home") == 0) {
		const char *home = getenv("HOME");
		navigate(ui, home && *home ? home : "/");
	} else if (strcmp(id, "back") == 0) {
		history_back(ui);
	} else if (strcmp(id, "sort") == 0) {
		struct tf_browser *browser = browser_of(ui, ui->active);
		tf_browser_set_sort(browser, (enum tf_sort_mode)
		                    ((browser->sort_mode + 1) % TF_SORT_COUNT));
		save_browser_state(ui, browser);
		list->current = first_row(browser);
	} else if (strcmp(id, "update") == 0) {
		refresh(ui);
		tf_ui_message(ui, "Directory view refreshed", false);
	} else if (strcmp(id, "clear-screen") == 0) {
		/* A resize, even to the same size, writes every cell again. */
		tam_tui_rect_t screen = tam_tui_screen(ui->tui);
		(void)tam_tui_resize(ui->tui, screen.rows, screen.cols);
	}
}

static void set_find(struct tf_ui *ui, const char *text)
{
	struct tf_browser *browser = browser_of(ui, ui->active);
	tf_browser_set_filter(browser, text);
	ui->lists[ui->active].current = first_row(browser);
}

void tf_ui_event(struct tf_ui *ui, const tam_tui_event_t *ev)
{
	switch (ev->type) {
	case TAM_TUI_EVENT_ACTION:
		act(ui, ev->action);
		break;
	case TAM_TUI_EVENT_FOCUS:
	case TAM_TUI_EVENT_SCROLL:
		if (ev->target != &ui->lists[0] && ev->target != &ui->lists[1])
			break;
		ui->active = ev->target == &ui->lists[1];
		tf_ui_message(ui, "", false);
		/* A right click opened the menu before the row's name was
		 * known to it: open it again under that name. */
		if (tam_tui_modal(ui->tui) == TAM_TUI_MODAL_MENU) {
			const struct tf_browser_entry *entry =
				current_entry(ui, ui->active);
			tam_tui_menu_title(ui->tui,
			                   entry ? entry->name : NULL);
			(void)tam_tui_menu(ui->tui, false);
		}
		break;
	case TAM_TUI_EVENT_CHANGE:
		if (ui->prompt == TF_PROMPT_FIND)
			set_find(ui, ev->text);
		break;
	case TAM_TUI_EVENT_SUBMIT:
		if (ui->prompt == TF_PROMPT_FIND)
			save_browser_state(ui, browser_of(ui, ui->active));
		else if (ui->prompt == TF_PROMPT_PATH && ev->len > 0)
			navigate(ui, ev->text);
		ui->prompt = TF_PROMPT_NONE;
		break;
	case TAM_TUI_EVENT_CANCEL:
		if (ui->prompt == TF_PROMPT_FIND) {
			set_find(ui, ui->filter_before);
			save_browser_state(ui, browser_of(ui, ui->active));
		}
		ui->prompt = TF_PROMPT_NONE;
		break;
	default:
		break;
	}
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-file: the three-pane shell and directory browser.
 */
#include "ui.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>

#include <tam.h>
#include <tam_uni.h>

#ifndef TAM_FILE_VERSION
#define TAM_FILE_VERSION "unknown"
#endif

static const char *pane_names[3] = { "parent", "current", "preview" };

static void write_str(tam_tty_t *t, const char *s)
{
	if (t && s && *s)
		(void)tam_tty_write(t, s, strlen(s));
}

static void writef(tam_tty_t *t, const char *fmt, ...) TAM_PRINTF(2, 3);

static void writef(tam_tty_t *t, const char *fmt, ...)
{
	char buf[128];
	va_list ap;
	va_start(ap, fmt);
	int n = vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	if (n < 0)
		return;
	if ((size_t)n >= sizeof buf)
		n = (int)sizeof buf - 1;
	(void)tam_tty_write(t, buf, (size_t)n);
}

static void move(tam_tty_t *t, int x, int y)
{
	if (x < 0 || y < 0)
		return;
	writef(t, "\033[%d;%dH", y + 1, x + 1);
}

static void set_attr(tam_tty_t *t, enum tf_highlight highlight, bool on)
{
	if (!on) {
		write_str(t, "\033[0m");
		return;
	}
	switch (highlight) {
	case TF_HIGHLIGHT_NONE:
		return;
	case TF_HIGHLIGHT_REVERSE:
		write_str(t, "\033[7m");
		break;
	case TF_HIGHLIGHT_UNDERLINE:
		write_str(t, "\033[4m");
		break;
	case TF_HIGHLIGHT_BOLD:
		write_str(t, "\033[1m");
		break;
	}
}

static void draw_line(struct tf_ui *ui, int x, int y, int w,
                      const char *text, bool selected)
{
	if (!ui->tty || w <= 0 || y < 0 || x < 0)
		return;
	char fit[256];
	int used = tam_uni_fit(text ? text : "", strlen(text ? text : ""),
	                       w, fit, sizeof fit);
	move(ui->tty, x, y);
	set_attr(ui->tty, ui->cfg->highlight, selected);
	write_str(ui->tty, fit);
	int pad = w - used;
	if (pad > 0) {
		char spaces[64];
		memset(spaces, ' ', sizeof spaces);
		while (pad > 0) {
			int n = pad < (int)sizeof spaces ? pad : (int)sizeof spaces;
			(void)tam_tty_write(ui->tty, spaces, (size_t)n);
			pad -= n;
		}
	}
	set_attr(ui->tty, ui->cfg->highlight, selected);
}

static void draw_browser_box(struct tf_ui *ui, const struct tf_rect *r,
                             const char *title,
                             const struct tf_browser *browser,
                             bool active, int cursor)
{
	if (!r || r->w <= 0 || r->h <= 0)
		return;
	char text[192];
	snprintf(text, sizeof text, " %s", title);
	draw_line(ui, r->x, r->y, r->w, text, active);

	if (browser->failed) {
		draw_line(ui, r->x, r->y + 1, r->w,
		          browser->error, active);
		return;
	}
	for (size_t i = 0; i < browser->visible_count; i++) {
		int y = r->y + 1 + i;
		if (y >= r->y + r->h)
			break;
		const struct tf_browser_entry *entry =
			tf_browser_get(browser, i);
		const char *suffix = entry->kind == TF_ENTRY_DIRECTORY ? "/" :
		                     entry->kind == TF_ENTRY_SYMLINK ? "@" : "";
		snprintf(text, sizeof text, "  %s%s",
		         entry->name ? entry->name : "?", suffix);
		draw_line(ui, r->x, y, r->w, text,
		          active && (int)i == cursor);
	}
}

static void draw_preview_box(struct tf_ui *ui, const struct tf_rect *r,
                             bool active)
{
	const struct tf_browser_entry *entry = NULL;
	if (ui->cursor[1] >= 0 &&
	    (size_t)ui->cursor[1] < ui->current_browser.visible_count)
		entry = tf_browser_get(&ui->current_browser,
		                       (size_t)ui->cursor[1]);
	char title[192];
	if (!entry)
		snprintf(title, sizeof title, " preview");
	else
		snprintf(title, sizeof title, " preview: %s",
		         entry->name ? entry->name : "?");
	draw_line(ui, r->x, r->y, r->w, title, active);
	if (!entry)
		return;
	char text[192];
	snprintf(text, sizeof text, "  %lld bytes",
	         (long long)entry->size);
	draw_line(ui, r->x, r->y + 1, r->w, text, false);
}

static void draw_tabs(struct tf_ui *ui)
{
	if (ui->tty->cols <= 0)
		return;
	int seg = ui->tty->cols / 3;
	char label[64];
	for (int i = 0; i < 3; i++) {
		int w = i == 2 ? ui->tty->cols - 2 * seg : seg;
		snprintf(label, sizeof label, "[%d] %s", i + 1, pane_names[i]);
		draw_line(ui, i * seg, 0, w, label, i == ui->active);
	}
}

static void draw_separators(struct tf_ui *ui)
{
	const struct tf_layout *l = &ui->layout;
	const char *sep = ui->cfg->borders == TF_BORDERS_UNICODE ?
		"\342\224\202" : "|";
	int xs[2] = { l->parent.x + l->parent.w,
	              l->current.x + l->current.w };
	for (int i = 0; i < 2; i++) {
		if (l->parent.w == 0 || xs[i] >= ui->tty->cols)
			continue;
		for (int y = l->parent.y; y < l->parent.y + l->parent.h; y++)
			draw_line(ui, xs[i], y, 1, sep, false);
	}
}

static void draw_status(struct tf_ui *ui)
{
	if (ui->tty->cols <= 0)
		return;
	const char *text = ui->message;
	char view_status[160];
	struct tf_browser *view = ui->active == 0 ? &ui->parent_browser :
	                         ui->active == 1 ? &ui->current_browser : NULL;
	if (ui->entering_path) {
		snprintf(view_status, sizeof view_status,
		         "Path: %.90s (Enter open, Esc cancel)",
		         ui->path_prompt);
		text = view_status;
	} else if (ui->finding) {
		snprintf(view_status, sizeof view_status,
		         "Find: %.90s (Enter accept, Esc cancel)",
		         ui->find);
		text = view_status;
	} else if (ui->filtering && view) {
		snprintf(view_status, sizeof view_status,
		         "Filter: %.90s (Enter accept, Esc cancel)",
		         view->filter);
		text = view_status;
	} else if (view) {
		if (*view->filter)
			snprintf(view_status, sizeof view_status,
			         "%.100s | sort %s | filter %.40s",
			         ui->message,
			         tf_browser_sort_name(view->sort_mode),
			         view->filter);
		else
			snprintf(view_status, sizeof view_status,
			         "%.100s | sort %s",
			         ui->message,
			         tf_browser_sort_name(view->sort_mode));
		text = view_status;
	}
	if (ui->guidance)
		text = "Keys: h/j/k/l or Up/Down, gg/G, ~, -, / find, "
		       "Ctrl+P path, Enter open, Ctrl+F filter, Ctrl+S sort";
	int width = ui->tty->cols;
	if (width >= 48) {
		int right_w = 18;
		char version[32];
		snprintf(version, sizeof version, "tam-file %s", TAM_FILE_VERSION);
		draw_line(ui, 0, ui->layout.status_y,
		          width - right_w, text, false);
		draw_line(ui, width - right_w,
		          ui->layout.status_y, right_w, version, false);
	} else {
		draw_line(ui, 0, ui->layout.status_y, width, text, false);
	}
}

void tf_ui_draw(struct tf_ui *ui, bool clear_screen)
{
	if (!ui || !ui->tty)
		return;
	if (tam_tty_frame_begin(ui->tty) == 0) {
		if (clear_screen)
			write_str(ui->tty, "\033[2J");
		draw_tabs(ui);
		draw_browser_box(ui, &ui->layout.parent, "..",
		                 &ui->parent_browser, ui->active == 0,
		                 ui->cursor[0]);
		draw_browser_box(ui, &ui->layout.current,
		                 ui->startup_dir ? ui->startup_dir : ".",
		                 &ui->current_browser, ui->active == 1,
		                 ui->cursor[1]);
		draw_preview_box(ui, &ui->layout.preview, ui->active == 2);
		draw_separators(ui);
		draw_status(ui);
		(void)tam_tty_frame_end(ui->tty);
	}
}

void tf_ui_message(struct tf_ui *ui, const char *text)
{
	if (!ui)
		return;
	if (!text)
		text = "";
	size_t len = strlen(text);
	if (len >= sizeof ui->message)
		len = sizeof ui->message - 1;
	memcpy(ui->message, text, len);
	ui->message[len] = '\0';
}

static bool resolve_dir(const char *path, char resolved[PATH_MAX]);

void tf_ui_init(struct tf_ui *ui, tam_tty_t *tty,
                const struct tf_config *cfg, const char *startup_dir)
{
	memset(ui, 0, sizeof *ui);
	ui->cfg = cfg;
	ui->tty = tty;
	ui->running = true;
	char resolved[PATH_MAX];
	const char *start = startup_dir;
	if (!resolve_dir(start, resolved))
		snprintf(resolved, sizeof resolved, "%s", start);
	char parent[PATH_MAX];
	snprintf(parent, sizeof parent, "%s", resolved);
	size_t len = strlen(parent);
	while (len > 1 && parent[len - 1] == '/') {
		parent[len - 1] = '\0';
		len--;
	}
	if (len > 1) {
		char *slash = strrchr(parent, '/');
		if (slash)
			*slash = '\0';
		if (parent[0] == '\0')
			snprintf(parent, sizeof parent, "/");
	} else {
		snprintf(parent, sizeof parent, "/");
	}
	if (tf_browser_start(&ui->current_browser, resolved,
	                     cfg->show_hidden) == 0)
		ui->startup_dir = ui->current_browser.path;
	else
		ui->startup_dir = resolved;
	(void)tf_browser_start(&ui->parent_browser, parent,
	                       cfg->show_hidden);
	snprintf(ui->history[0], sizeof ui->history[0], "%s", resolved);
	ui->history_count = 1;
	ui->history_index = 0;
	tf_ui_message(ui, "Directory browser");
	tf_ui_resize(ui);
}

void tf_ui_step(struct tf_ui *ui)
{
	if (!ui)
		return;
	if (!ui->parent_browser.complete)
		(void)tf_browser_step(&ui->parent_browser, 64);
	if (!ui->current_browser.complete)
		(void)tf_browser_step(&ui->current_browser, 64);
	size_t count = ui->active == 0 ? ui->parent_browser.visible_count :
	               ui->active == 1 ? ui->current_browser.visible_count : 0;
	if (count == 0)
		ui->cursor[ui->active] = 0;
	else if (ui->cursor[ui->active] >= (int)count)
		ui->cursor[ui->active] = (int)count - 1;
}

void tf_ui_resize(struct tf_ui *ui)
{
	if (!ui || !ui->tty)
		return;
	(void)tam_tty_size(ui->tty, &ui->tty->rows, &ui->tty->cols);
	tf_layout_compute(&ui->layout, ui->tty->rows, ui->tty->cols,
	                  ui->cfg->ratios);
}

static bool named(const char *name, const tam_key_event_t *ev)
{
	tam_key_event_t key;
	return tam_key_name_parse(name, &key) && tf_key_equal(&key, ev);
}

static bool bare(const tam_key_event_t *ev, tam_key_type_t type)
{
	return ev->type == type && ev->mods == 0;
}

static bool resolve_dir(const char *path, char resolved[PATH_MAX])
{
	if (!path || !resolved)
		return false;
	if (path[0] == '/') {
		snprintf(resolved, PATH_MAX, "%s", path);
		return true;
	}
	char cwd[PATH_MAX];
	if (!getcwd(cwd, sizeof cwd))
		return false;
	if (snprintf(resolved, PATH_MAX, "%s/%s", cwd, path) >= PATH_MAX)
		return false;
	return true;
}

static const char *browser_name(struct tf_browser *browser, int cursor)
{
	if (cursor < 0)
		return NULL;
	const struct tf_browser_entry *entry =
		tf_browser_get(browser, (size_t)cursor);
	return entry ? entry->name : NULL;
}

static size_t find_folder_state(struct tf_ui *ui, const char *path)
{
	if (!ui || !path)
		return ui ? ui->folder_count : 0;
	for (size_t i = 0; i < ui->folder_count; i++)
		if (strcmp(ui->folders[i].path, path) == 0)
			return i;
	return ui->folder_count;
}

static void save_browser_state(struct tf_ui *ui,
                               const struct tf_browser *browser)
{
	if (!ui || !browser || !browser->path)
		return;
	size_t i = find_folder_state(ui, browser->path);
	if (i == ui->folder_count) {
		if (i >= sizeof ui->folders / sizeof ui->folders[0])
			return;
		memset(&ui->folders[i], 0, sizeof ui->folders[i]);
		snprintf(ui->folders[i].path, sizeof ui->folders[i].path,
		         "%s", browser->path);
		ui->folder_count++;
	}
	ui->folders[i].sort_mode = browser->sort_mode;
	snprintf(ui->folders[i].filter, sizeof ui->folders[i].filter,
	         "%s", browser->filter);
}

static void restore_browser_state(struct tf_ui *ui,
                                  struct tf_browser *browser)
{
	if (!ui || !browser || !browser->path)
		return;
	size_t i = find_folder_state(ui, browser->path);
	if (i < ui->folder_count) {
		tf_browser_set_sort(browser, ui->folders[i].sort_mode);
		tf_browser_set_filter(browser, ui->folders[i].filter);
	}
}

static void refresh_browsers(struct tf_ui *ui)
{
	save_browser_state(ui, &ui->current_browser);
	save_browser_state(ui, &ui->parent_browser);
	char resolved[PATH_MAX];
	const char *current = ui->current_browser.path;
	if (!resolve_dir(current ? current : ".", resolved))
		snprintf(resolved, sizeof resolved, "%s",
		         current ? current : ".");
	char parent[PATH_MAX];
	snprintf(parent, sizeof parent, "%s", resolved);
	size_t len = strlen(parent);
	while (len > 1 && parent[len - 1] == '/') {
		parent[len - 1] = '\0';
		len--;
	}
	if (len > 1) {
		char *slash = strrchr(parent, '/');
		if (slash)
			*slash = '\0';
		if (parent[0] == '\0')
			snprintf(parent, sizeof parent, "/");
	} else {
		snprintf(parent, sizeof parent, "/");
	}
	tf_browser_cancel(&ui->current_browser);
	tf_browser_cancel(&ui->parent_browser);
	if (tf_browser_start(&ui->current_browser, resolved,
	                     ui->cfg->show_hidden) == 0)
		ui->startup_dir = ui->current_browser.path;
	(void)tf_browser_start(&ui->parent_browser, parent,
	                       ui->cfg->show_hidden);
	restore_browser_state(ui, &ui->current_browser);
	restore_browser_state(ui, &ui->parent_browser);
	ui->cursor[0] = 0;
	ui->cursor[1] = 0;
	ui->cursor[2] = 0;
}

static void navigate_impl(struct tf_ui *ui, const char *path, bool remember)
{
	save_browser_state(ui, &ui->current_browser);
	save_browser_state(ui, &ui->parent_browser);
	char resolved[PATH_MAX];
	if (!resolve_dir(path, resolved))
		return;
	tf_browser_cancel(&ui->current_browser);
	tf_browser_cancel(&ui->parent_browser);
	if (tf_browser_start(&ui->current_browser, resolved,
	                     ui->cfg->show_hidden) != 0) {
		tf_ui_message(ui, "cannot scan directory");
		return;
	}
	ui->startup_dir = ui->current_browser.path;
	char parent[PATH_MAX];
	snprintf(parent, sizeof parent, "%s", resolved);
	size_t len = strlen(parent);
	while (len > 1 && parent[len - 1] == '/') {
		parent[len - 1] = '\0';
		len--;
	}
	if (len > 1) {
		char *slash = strrchr(parent, '/');
		if (slash)
			*slash = '\0';
		if (parent[0] == '\0')
			snprintf(parent, sizeof parent, "/");
	} else {
		snprintf(parent, sizeof parent, "/");
	}
	(void)tf_browser_start(&ui->parent_browser, parent,
	                       ui->cfg->show_hidden);
	restore_browser_state(ui, &ui->current_browser);
	restore_browser_state(ui, &ui->parent_browser);
	ui->cursor[0] = 0;
	ui->cursor[1] = 0;
	ui->cursor[2] = 0;
	tf_ui_message(ui, resolved);
	if (remember) {
		if (ui->history_count > 0 &&
		    ui->history_index + 1 < ui->history_count)
			ui->history_count = ui->history_index + 1;
		if (ui->history_count == 0 ||
		    strcmp(ui->history[ui->history_count - 1], resolved) != 0) {
			if (ui->history_count < sizeof ui->history /
			    sizeof ui->history[0]) {
				snprintf(ui->history[ui->history_count],
				         sizeof ui->history[ui->history_count],
				         "%s", resolved);
				ui->history_count++;
			} else {
				memmove(ui->history, ui->history + 1,
				        (sizeof ui->history -
				         sizeof ui->history[0]));
				snprintf(ui->history[ui->history_count - 1],
				         sizeof ui->history[0], "%s", resolved);
			}
		}
		ui->history_index = ui->history_count - 1;
	}
}

static void navigate(struct tf_ui *ui, const char *path)
{
	navigate_impl(ui, path, true);
}

static void history_back(struct tf_ui *ui)
{
	if (!ui || ui->history_count == 0)
		return;
	if (ui->history_index == 0) {
		tf_ui_message(ui, "No earlier directory");
		return;
	}
	ui->history_index--;
	navigate_impl(ui, ui->history[ui->history_index], false);
}

static void move_cursor(struct tf_ui *ui, int delta)
{
	int i = ui->active;
	size_t count = i == 0 ? ui->parent_browser.visible_count :
	               i == 1 ? ui->current_browser.visible_count : 0;
	if (count == 0)
		return;
	int n = ui->cursor[i] + delta;
	if (n < 0)
		n = 0;
	if (n >= (int)count)
		n = (int)count - 1;
	ui->cursor[i] = n;
}

static bool ascii_find_match(const char *name, const char *find)
{
	if (!name || !find)
		return false;
	if (!*find)
		return true;
	size_t name_len = strlen(name);
	size_t find_len = strlen(find);
	if (find_len > name_len)
		return false;
	for (size_t i = 0; i + find_len <= name_len; i++) {
		size_t j;
		for (j = 0; j < find_len; j++) {
			unsigned char nc =
				(unsigned char)name[i + j];
			unsigned char fc =
				(unsigned char)find[j];
			if (nc >= 'A' && nc <= 'Z')
				nc += 32;
			if (fc >= 'A' && fc <= 'Z')
				fc += 32;
			if (nc != fc)
				break;
		}
		if (j == find_len)
			return true;
	}
	return false;
}

static void update_find(struct tf_ui *ui)
{
	struct tf_browser *browser = ui->active == 0 ?
		&ui->parent_browser : &ui->current_browser;
	for (size_t i = 0; i < browser->visible_count; i++) {
		const struct tf_browser_entry *entry =
			tf_browser_get(browser, i);
		if (entry && ascii_find_match(entry->name, ui->find)) {
			ui->cursor[ui->active] = (int)i;
			return;
		}
	}
}

void tf_ui_key(struct tf_ui *ui, const tam_key_event_t *ev)
{
	if (!ui || !ev)
		return;
	if (ui->entering_path) {
		if (ev->type == TAM_KEY_ENTER) {
			ui->entering_path = false;
			navigate(ui, ui->path_prompt);
			return;
		}
		if (ev->type == TAM_KEY_ESC) {
			ui->entering_path = false;
			tf_ui_message(ui, "Path cancelled");
			return;
		}
		if (ev->type == TAM_KEY_BACKSPACE) {
			size_t len = strlen(ui->path_prompt);
			if (len)
				ui->path_prompt[len - 1] = '\0';
			tf_ui_message(ui, ui->path_prompt);
			return;
		}
		if (ev->type == TAM_KEY_CHAR && ev->mods == 0 &&
		    ev->codepoint >= 32 && ev->codepoint < 127) {
			size_t len = strlen(ui->path_prompt);
			if (len + 1 < sizeof ui->path_prompt) {
				ui->path_prompt[len] = (char)ev->codepoint;
				ui->path_prompt[len + 1] = '\0';
				tf_ui_message(ui, ui->path_prompt);
			}
			return;
		}
		return;
	}
	if (ui->finding) {
		if (ev->type == TAM_KEY_ENTER) {
			ui->finding = false;
			tf_ui_message(ui, "Find accepted");
			return;
		}
		if (ev->type == TAM_KEY_ESC) {
			ui->finding = false;
			ui->find[0] = '\0';
			tf_ui_message(ui, "Find cancelled");
			return;
		}
		if (ev->type == TAM_KEY_BACKSPACE) {
			size_t len = strlen(ui->find);
			if (len)
				ui->find[len - 1] = '\0';
			update_find(ui);
			return;
		}
		if (ev->type == TAM_KEY_CHAR && ev->mods == 0 &&
		    ev->codepoint >= 32 && ev->codepoint < 127) {
			size_t len = strlen(ui->find);
			if (len + 1 < sizeof ui->find) {
				ui->find[len] = (char)ev->codepoint;
				ui->find[len + 1] = '\0';
				update_find(ui);
			}
			return;
		}
		return;
	}
	if (ui->filtering) {
		struct tf_browser *browser = ui->active == 0 ?
			&ui->parent_browser : &ui->current_browser;
		if (ev->type == TAM_KEY_ENTER) {
			ui->filtering = false;
			save_browser_state(ui, browser);
			tf_ui_message(ui, "Filter accepted");
			return;
		}
		if (ev->type == TAM_KEY_ESC) {
			ui->filtering = false;
			tf_browser_set_filter(browser, ui->filter_before);
			save_browser_state(ui, browser);
			tf_ui_message(ui, "Filter cancelled");
			return;
		}
		if (ev->type == TAM_KEY_BACKSPACE) {
			char filter[128];
			snprintf(filter, sizeof filter, "%s", browser->filter);
			size_t len = strlen(filter);
			if (len)
				filter[len - 1] = '\0';
			tf_browser_set_filter(browser, filter);
			ui->cursor[ui->active] = 0;
			save_browser_state(ui, browser);
			return;
		}
		if (ev->type == TAM_KEY_CHAR && ev->mods == 0 &&
		    ev->codepoint >= 32 && ev->codepoint < 127) {
			char filter[128];
			snprintf(filter, sizeof filter, "%s", browser->filter);
			size_t len = strlen(filter);
			if (len + 1 < sizeof filter) {
				filter[len] = (char)ev->codepoint;
				filter[len + 1] = '\0';
				tf_browser_set_filter(browser, filter);
				ui->cursor[ui->active] = 0;
				save_browser_state(ui, browser);
			}
			return;
		}
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_QUIT, ev)) {
		ui->running = false;
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_GUIDANCE, ev)) {
		ui->guidance = !ui->guidance;
		tf_ui_message(ui, ui->guidance ? "Guidance shown" : "Guidance hidden");
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_REFRESH, ev)) {
		refresh_browsers(ui);
		tf_ui_message(ui, "Directory view refreshed");
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_REDRAW, ev)) {
		tf_ui_draw(ui, true);
		tf_ui_message(ui, "Screen cleared and redrawn");
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_SORT, ev)) {
		struct tf_browser *browser = ui->active == 0 ?
			&ui->parent_browser : &ui->current_browser;
		enum tf_sort_mode mode =
			(enum tf_sort_mode)((browser->sort_mode + 1) % TF_SORT_COUNT);
		tf_browser_set_sort(browser, mode);
		save_browser_state(ui, browser);
		ui->cursor[ui->active] = 0;
		tf_ui_message(ui, tf_browser_sort_name(mode));
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_FILTER, ev)) {
		struct tf_browser *browser = ui->active == 0 ?
			&ui->parent_browser : &ui->current_browser;
		snprintf(ui->filter_before, sizeof ui->filter_before,
		         "%s", browser->filter);
		ui->filtering = true;
		tf_ui_message(ui, "Filter");
		return;
	}
	if (named("Ctrl+P", ev)) {
		ui->entering_path = true;
		ui->path_prompt[0] = '\0';
		tf_ui_message(ui, "Path");
		return;
	}
	if (named("/", ev)) {
		ui->finding = true;
		ui->find[0] = '\0';
		tf_ui_message(ui, "Find");
		return;
	}
	if (bare(ev, TAM_KEY_CHAR) && ev->codepoint == '~') {
		const char *home = getenv("HOME");
		navigate(ui, home && *home ? home : "/");
		return;
	}
	if (bare(ev, TAM_KEY_CHAR) && ev->codepoint == '-') {
		history_back(ui);
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_OPEN, ev) ||
	    named("Ctrl+O", ev)) {
		struct tf_browser *browser = ui->active == 0 ?
			&ui->parent_browser : &ui->current_browser;
		const char *name = browser_name(browser, ui->cursor[ui->active]);
		if (!name) {
			tf_ui_message(ui, "No entry selected");
			return;
		}
		const struct tf_browser_entry *entry =
			tf_browser_get(browser, (size_t)ui->cursor[ui->active]);
		if (entry && entry->kind == TF_ENTRY_DIRECTORY) {
			char path[PATH_MAX];
			if (snprintf(path, sizeof path, "%s/%s",
			             browser->path, name) < (int)sizeof path)
				navigate(ui, path);
		} else {
			tf_ui_message(ui, "File opening arrives in 0.2.3");
		}
		return;
	}
	if (bare(ev, TAM_KEY_CHAR)) {
		switch (ev->codepoint) {
		case 'j':
			move_cursor(ui, 1);
			ui->g_pending = false;
			return;
		case 'k':
			move_cursor(ui, -1);
			ui->g_pending = false;
			return;
		case 'h': {
			const char *path = ui->current_browser.path;
			if (path) {
				char parent[PATH_MAX];
				snprintf(parent, sizeof parent, "%s", path);
				size_t len = strlen(parent);
				while (len > 1 && parent[len - 1] == '/')
					parent[--len] = '\0';
				if (len > 1) {
					char *slash = strrchr(parent, '/');
					if (slash)
						*slash = '\0';
					if (*parent == '\0')
						snprintf(parent, sizeof parent, "/");
				} else
					snprintf(parent, sizeof parent, "/");
				navigate(ui, parent);
			}
			ui->g_pending = false;
			return;
		}
		case 'l': {
			struct tf_browser *browser =
				ui->active == 0 ? &ui->parent_browser :
				&ui->current_browser;
			const char *name =
				browser_name(browser, ui->cursor[ui->active]);
			if (name) {
				const struct tf_browser_entry *entry =
					tf_browser_get(browser,
					               (size_t)ui->cursor[ui->active]);
				if (entry &&
				    entry->kind == TF_ENTRY_DIRECTORY) {
					char path[PATH_MAX];
					if (snprintf(path, sizeof path, "%s/%s",
					             browser->path, name) <
					    (int)sizeof path)
						navigate(ui, path);
				}
			}
			ui->g_pending = false;
			return;
		}
		case 'g':
			if (ui->g_pending) {
				ui->cursor[ui->active] = 0;
				ui->g_pending = false;
			} else
				ui->g_pending = true;
			return;
		case 'G': {
			size_t count = ui->active == 0 ?
				ui->parent_browser.visible_count :
				ui->active == 1 ?
				ui->current_browser.visible_count : 0;
			ui->cursor[ui->active] =
				count ? (int)count - 1 : 0;
			ui->g_pending = false;
			return;
		}
		default:
			ui->g_pending = false;
			break;
		}
	}
	if (bare(ev, TAM_KEY_UP)) {
		move_cursor(ui, -1);
		return;
	}
	if (bare(ev, TAM_KEY_DOWN)) {
		move_cursor(ui, 1);
		return;
	}
	if (bare(ev, TAM_KEY_HOME)) {
		ui->cursor[ui->active] = 0;
		return;
	}
	if (bare(ev, TAM_KEY_END)) {
		size_t count = ui->active == 0 ? ui->parent_browser.visible_count :
		               ui->active == 1 ? ui->current_browser.visible_count : 0;
		ui->cursor[ui->active] = count ? (int)count - 1 : 0;
		return;
	}
	if (bare(ev, TAM_KEY_PAGE_UP)) {
		int step = ui->layout.parent.h > 4 ? ui->layout.parent.h - 3 : 1;
		move_cursor(ui, -step);
		return;
	}
	if (bare(ev, TAM_KEY_PAGE_DOWN)) {
		int step = ui->layout.parent.h > 4 ? ui->layout.parent.h - 3 : 1;
		move_cursor(ui, step);
		return;
	}
	if (bare(ev, TAM_KEY_LEFT) && ui->active > 0) {
		ui->active--;
		return;
	}
	if (bare(ev, TAM_KEY_RIGHT) && ui->active < 1) {
		ui->active++;
		return;
	}
	if (bare(ev, TAM_KEY_ESC)) {
		ui->guidance = false;
		tf_ui_message(ui, "Prompt cancelled (no prompt in PH01)");
		return;
	}
	if (bare(ev, TAM_KEY_CHAR) && ev->codepoint == 'q') {
		tf_ui_message(ui, "q is not bound; use Ctrl+Q to quit");
	}
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "window.h"
#include "opener.h"
#include "words.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam_render.h>
#include <tam_time.h>
#include <tam_ui.h>
#include <unistd.h>

#define APP_ID "org.tamlinux.File"
#define WIDTH 1160
#define HEIGHT 760
/* Narrower than this, in logical pixels, a column closes: the right one, then
 * the left. */
#define RIGHT_FROM 700
#define LEFT_FROM 420
/* How long one turn of the loop may read before keys get their turn. */
#define WORK_MS 8
/* Folders that keep changing are read again at most this often. */
#define LOOK_MS 1000
#define COMMANDS_MAX 64

/* How the event that led to a frame chose its row. */
enum way { BY_KEY, BY_POINTER };

static void update(struct tf_window *w, enum way way);

/* A name may hold anything but "/": control characters and bytes that are not
 * UTF-8 are shown as marks. */
static void clean(char *out, size_t cap, const char *text)
{
	tam_render_label(out, cap, NAME_MAX, text);
}

/* Each new style is a new layout, and each layout leads to a frame. */
static void restyle(atom_widget *widget, bool *is, bool on, const char *style)
{
	if (*is != on)
		atom_style(widget, on ? style : "");
	*is = on;
}

/* ---- The rows ------------------------------------------------------------- */

static size_t row_count(void *data)
{
	const struct tf_rows *r = data;
	return r->window->ui->browsers[r->column].visible_count;
}

static enum atom_rows_ink row_ink(const struct tf_browser_entry *entry)
{
	switch (entry->kind) {
	case TF_ENTRY_DIRECTORY:
		return ATOM_ROWS_STRONG;
	case TF_ENTRY_SYMLINK:
		return entry->broken_link ? ATOM_ROWS_ALERT : ATOM_ROWS_MUTED;
	case TF_ENTRY_FILE:
		return ATOM_ROWS_NORMAL;
	default:
		return ATOM_ROWS_MUTED;
	}
}

static void row_fill(void *data, size_t index, struct atom_rows_row *out)
{
	struct tf_rows *r = data;
	const struct tf_ui *ui = r->window->ui;
	const struct tf_browser *browser = &ui->browsers[r->column];
	const struct tf_browser_entry *entry = tf_browser_get(browser, index);
	if (!entry)
		return;
	/* The signs that the text has too: a folder also says so by its "/",
	 * and a leading "/" that nothing is above this list. */
	const char *top = !entry->up && tf_is_top(browser->path) ? "/" : "";
	const char *sign = entry->up ? "" :
	                   entry->kind == TF_ENTRY_DIRECTORY ? "/" :
	                   entry->kind == TF_ENTRY_SYMLINK ? "@" : "";
	char name[NAME_MAX * 4];
	clean(name, sizeof name, entry->name);
	snprintf(r->name, sizeof r->name, "%s%s%s", top, name, sign);
	out->cells[0] = r->name;
	if (r->column == TF_CENTER) {
		tf_words_size(entry, r->size, sizeof r->size);
		tf_words_date(ui, entry->mtime, entry->mtime != 0, true,
		              r->updated, sizeof r->updated);
		tf_words_date(ui, entry->btime, entry->has_btime, true,
		              r->created, sizeof r->created);
		out->cells[1] = r->size;
		out->cells[2] = r->created;
		out->cells[3] = r->updated;
		out->ink = row_ink(entry);
	}
	if (tf_ui_is_shown(ui, r->column, entry)) {
		out->ink = ATOM_ROWS_ACCENT;
		out->marked = ui->locked[r->column];
	}
}

/* The row whose contents the next column shows. */
static size_t shown_row(const struct tf_ui *ui, int column)
{
	const struct tf_browser *browser = &ui->browsers[column];
	if (column == TF_CENTER)
		return *ui->preview.path ?
			tf_browser_index(browser, ui->preview.name) : SIZE_MAX;
	const struct tf_browser_entry *first = tf_browser_get(browser, 0);
	if (first && tf_ui_is_shown(ui, column, first))
		return 0;
	return tf_browser_index(browser, tf_base_name(ui->folder));
}

static void show_titles(struct tf_window *w)
{
	const struct tf_browser *b = &w->ui->browsers[TF_CENTER];
	int way = b->sort_desc ? -1 : 1;
	const struct atom_rows_column columns[] = {
		{ "Name", "mmmmmmmmmmmm", 1, 0, false,
		  b->sort_mode == TF_SORT_NAME ||
		  b->sort_mode == TF_SORT_NATURAL ? way : 0 },
		{ "Size", "1023.9 MiB", 0, 1, true,
		  b->sort_mode == TF_SORT_SIZE ? way : 0 },
		{ "Created", "2026-12-30 20:58", 0, 3, true,
		  b->sort_mode == TF_SORT_CREATED ? way : 0 },
		{ "Updated", "2026-12-30 20:58", 0, 2, true,
		  b->sort_mode == TF_SORT_MTIME ? way : 0 },
	};
	atom_rows_columns_set(w->lists[TF_CENTER], columns, 4);
}

/* The pointer asks for a frame at each row it crosses, so then the lists are
 * drawn again only when something in them is different. */
static void show_list(struct tf_window *w, int column, enum way way)
{
	const struct tf_ui *ui = w->ui;
	const struct tf_browser *b = &ui->browsers[column];
	struct tf_rows *r = &w->rows[column];
	atom_widget *list = w->lists[column];
	const char *path = b->path ? b->path : "";
	size_t shown = shown_row(ui, column);
	bool moved = strcmp(r->path, path) != 0;
	if (way == BY_KEY || moved || r->count != b->visible_count ||
	    r->total != b->count || r->shown != shown ||
	    r->complete != b->complete || r->locked != ui->locked[column] ||
	    strcmp(r->filter, b->filter) != 0) {
		snprintf(r->path, sizeof r->path, "%s", path);
		snprintf(r->filter, sizeof r->filter, "%s", b->filter);
		r->count = b->visible_count;
		r->total = b->count;
		r->shown = shown;
		r->complete = b->complete;
		r->locked = ui->locked[column];
		atom_rows_fixed_set(list, tf_browser_up_rows(b));
		if (column == TF_CENTER)
			show_titles(w);
		atom_rows_refresh(list);
		const char *note = NULL;
		if (column == TF_CENTER && b->complete && b->visible_count == 0)
			note = b->failed ? b->error : b->count > 0 ? "No match" :
			       b->skipped_hidden ? "Only hidden files" :
			       "Empty folder";
		atom_rows_note_set(list, note, b->failed);
	}
	/* A row chosen by the pointer is under it already. */
	atom_rows_current_set(list, ui->lists[column].current < b->visible_count ?
	                      ui->lists[column].current : ATOM_ROWS_NONE,
	                      way == BY_KEY || moved);
	atom_rows_active_set(list, ui->active == column);
}

/* ---- The right column ----------------------------------------------------- */

static size_t text_read(void *data, off_t at, char *buf, size_t cap)
{
	const struct tf_preview *p = &((struct tf_window *)data)->ui->preview;
	if (at < 0 || (size_t)at >= p->len)
		return 0;
	size_t n = p->len - (size_t)at;
	n = n < cap ? n : cap;
	memcpy(buf, p->text + at, n);
	return n;
}

static off_t text_size(void *data)
{
	return (off_t)((struct tf_window *)data)->ui->preview.len;
}

/* The line that a byte is in. */
static size_t line_of(const struct tf_preview *p, off_t at)
{
	size_t low = 0, high = p->line_count;
	while (high - low > 1) {
		size_t middle = low + (high - low) / 2;
		if ((off_t)p->lines[middle] <= at)
			low = middle;
		else
			high = middle;
	}
	return low;
}

static void show_details(struct tf_window *w)
{
	const struct tf_ui *ui = w->ui;
	const struct tf_preview *p = &ui->preview;
	char name[NAME_MAX * 4], from[PATH_MAX + 32] = "", when[128] = "";
	const char *more = "";
	size_t len;
	clean(name, sizeof name, p->name);
	bool any = *p->path != '\0';
	if (any)
		(void)tf_words_compost(ui, from, sizeof from, when, sizeof when);
	if (any && p->more && !p->loading && p->line_count > 0)
		more = tf_preview_line(p, tf_preview_count(p) - 1, &len);
	const char *const texts[] = {
		name, p->about, p->access, from, when, p->note, p->place
	};
	for (int i = 0; i < 7; i++) {
		char text[PATH_MAX + 32];
		tam_render_label(text, sizeof text, PATH_MAX, any ? texts[i] : "");
		if (i == 2 && *more)
			snprintf(text + strlen(text), sizeof text - strlen(text),
			         "\n%s", more);
		if (strcmp(atom_label_text_get(w->details[i]), text) != 0)
			atom_label_text_set(w->details[i], text);
		atom_visible_set(w->details[i], *text != '\0');
	}
	restyle(w->details[5], &w->bad_note, p->error, "danger");
}

static void show_text(struct tf_window *w)
{
	struct tf_ui *ui = w->ui;
	const struct tf_preview *p = &ui->preview;
	if (strcmp(w->text_path, p->path) != 0 || p->len < w->text_len) {
		snprintf(w->text_path, sizeof w->text_path, "%s", p->path);
		atom_reader_tables_set(w->reader, NULL, NULL, NULL);
		atom_reader_refresh(w->reader);
		w->text_top = 0;
	} else if (p->len != w->text_len) {
		atom_reader_refresh(w->reader);
	}
	w->text_len = p->len;
	size_t top = ui->view.top;
	if (p->line_count > 0 && top >= p->line_count)
		top = p->line_count - 1;
	if (p->line_count > 0 && top != w->text_top)
		atom_reader_top_set(w->reader, (off_t)p->lines[top]);
	w->text_top = top;
}

/* ---- Everything ----------------------------------------------------------- */

static void show_status(struct tf_window *w)
{
	const struct tf_ui *ui = w->ui;
	char left[PATH_MAX + 128], state[256], text[PATH_MAX + 128];
	if (*ui->message) {
		snprintf(left, sizeof left, "%s", ui->message);
	} else if (ui->job.pid > 0) {
		char key[32], job[NAME_MAX + 64];
		tf_words_job(ui, job, sizeof job);
		bool bound = tam_tui_actions_key(w->actions, TF_VIEW, "cancel",
		                                 key, sizeof key);
		snprintf(left, sizeof left, "%s%s%s", job, bound ? "   Stop: " : "",
		         bound ? key : "");
	} else {
		snprintf(left, sizeof left, "%s", tam_tui_press_waiting(&w->press) ?
		         w->press.first : w->hints);
	}
	clean(text, sizeof text, left);
	tf_words_state(ui, state, sizeof state);
	restyle(w->status, &w->alert, ui->error, "alert");
	atom_status_set(w->status, text, state);
}

static void show(struct tf_window *w, enum way way)
{
	struct tf_ui *ui = w->ui;
	char folder[PATH_MAX], title[PATH_MAX + 16];
	show_list(w, TF_LEFT, way);
	show_list(w, TF_CENTER, way);
	show_details(w);
	show_text(w);
	if (ui->prompt == TF_PROMPT_FIND) {
		char note[64];
		const struct tf_browser *b = &ui->browsers[ui->active];
		size_t up = tf_browser_up_rows(b), count = b->visible_count - up;
		if (count)
			snprintf(note, sizeof note, "%zu of %zu",
			         ui->lists[ui->active].current + 1 - up, count);
		else
			snprintf(note, sizeof note, "no match");
		atom_find_bar_note_set(w->bar, note);
	}
	show_status(w);
	tam_render_label(folder, sizeof folder, PATH_MAX, ui->folder);
	snprintf(title, sizeof title, "%s - tam-file", folder);
	if (strcmp(title, w->title) != 0) {
		snprintf(w->title, sizeof w->title, "%s", title);
		atom_win_title_set(w->win, title);
		atom_win_header_subject_set(w->header, folder);
	}
	if (w->focus != ui->active && !atom_find_bar_is_open(w->bar)) {
		w->focus = ui->active;
		atom_focus(ui->active == TF_RIGHT ? w->reader : w->lists[ui->active]);
	}
}

static void finish(struct tf_window *w, int code)
{
	if (w->over)
		return;
	w->over = true;
	w->code = code;
	atom_quit(code);
}

/* ---- Changes from outside ------------------------------------------------- */

static void look_again(struct tf_window *w)
{
	w->looked = tam_monotonic_ms();
	tf_ui_refresh(w->ui);
	/* The rows stay where they are on the screen. */
	w->rows[TF_LEFT].count = w->rows[TF_CENTER].count = SIZE_MAX;
	w->text_len = SIZE_MAX;
	update(w, BY_POINTER);
}

static bool on_later(void *data)
{
	struct tf_window *w = data;
	w->later = 0;
	if (!w->over)
		look_again(w);
	return false;
}

static void on_folder(int id, unsigned events, void *data)
{
	(void)id;
	(void)events;
	struct tf_window *w = data;
	if (w->later != 0 || w->over)
		return;
	int64_t wait = w->looked + LOOK_MS - tam_monotonic_ms();
	if (wait > 0)
		w->later = atom_loop_timer(atom_main_loop(), (uint64_t)wait,
		                           on_later, w);
	if (w->later == 0)
		look_again(w);
}

/* Without a watch, the update action still reads the folders again. */
static void watch_folders(struct tf_window *w)
{
	for (int i = 0; i < 2; i++) {
		const char *path = w->ui->browsers[i].path;
		if (!path || strcmp(path, w->watched[i]) == 0)
			continue;
		snprintf(w->watched[i], sizeof w->watched[i], "%s", path);
		if (!w->watch)
			w->watch = tam_watch_new(atom_main_loop(), 0);
		if (!w->watch)
			return;
		tam_watch_remove(w->watch, w->watch_ids[i]);
		w->watch_ids[i] = tam_watch_add_dir(w->watch, path, on_folder, w);
	}
}

static void on_job(int fd, unsigned events, void *data)
{
	(void)events;
	struct tf_window *w = data;
	/* The core closes the descriptor when the job ends. */
	atom_loop_unwatch(atom_main_loop(), fd);
	w->job_fd = -1;
	tf_ui_job_step(w->ui);
	update(w, w->ui->job.pid > 0 ? BY_POINTER : BY_KEY);
}

static void watch_job(struct tf_window *w)
{
	int fd = tf_ui_job_fd(w->ui);
	if (fd == w->job_fd)
		return;
	if (w->job_fd >= 0)
		atom_loop_unwatch(atom_main_loop(), w->job_fd);
	w->job_fd = -1;
	if (fd >= 0 && atom_loop_watch(atom_main_loop(), fd, ATOM_FD_READ,
	                               on_job, w) == 0)
		w->job_fd = fd;
}

static void work_on(void *data)
{
	struct tf_window *w = data;
	int64_t until = tam_monotonic_ms() + WORK_MS;
	while (!w->over && tf_ui_loading(w->ui) && tam_monotonic_ms() < until)
		tf_ui_step(w->ui);
	/* A list still filling in has its row chosen when it is complete. */
	update(w, tf_ui_loading(w->ui) ? BY_POINTER : BY_KEY);
}

static void update(struct tf_window *w, enum way way)
{
	if (!w->ui->running)
		finish(w, 0);
	if (w->over)
		return;
	for (int i = 0; i < 2; i++)
		w->ui->lists[i].page = atom_rows_page_get(w->lists[i]);
	w->ui->view.page = (int)atom_reader_rows(w->reader, NULL, 0, NULL);
	show(w, way);
	watch_folders(w);
	watch_job(w);
	if (tf_ui_loading(w->ui))
		atom_loop_defer(atom_main_loop(), work_on, w);
}

/* ---- What the core asks for ----------------------------------------------- */

static int face_prompt(void *data, const char *label, const char *submit,
                       const char *initial)
{
	(void)submit;
	struct tf_window *w = data;
	atom_find_bar_open(w->bar, label, initial ? initial : "", false);
	return 0;
}

static void answered(atom_widget *owner, bool yes, void *data)
{
	(void)owner;
	struct tf_window *w = data;
	const tam_tui_event_t event = { .type = TAM_TUI_EVENT_ANSWER, .yes = yes };
	if (w->over)
		return;
	tf_ui_event(w->ui, &event);
	update(w, BY_KEY);
}

static int face_confirm(void *data, const char *question)
{
	struct tf_window *w = data;
	char text[NAME_MAX * 4 + 192];
	tam_render_label(text, sizeof text, 1000, question);
	return atom_confirm(w->win, "tam-file", text,
	                    w->ui->job.pid > 0 ? "Stop" : "Replace", answered, w);
}

/* Where the entry in use is: what a menu's command will be about. */
static void entry_path(const struct tf_ui *ui, char out[PATH_MAX])
{
	int column = ui->active == TF_LEFT ? TF_LEFT : TF_CENTER;
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, column);
	const char *base = ui->browsers[column].path;
	out[0] = '\0';
	if (entry && base && snprintf(out, PATH_MAX, "%s/%s", base,
	                              entry->name) >= PATH_MAX)
		out[0] = '\0';
}

static void act(struct tf_window *w, const char *id);

static void chosen(atom_widget *owner, const char *id, void *data)
{
	(void)owner;
	struct tf_window *w = data;
	char now[PATH_MAX];
	/* The folder may have been read again under the menu. */
	entry_path(w->ui, now);
	if (strcmp(now, w->menu_for) != 0) {
		w->ui->paste_into[0] = '\0';
		tf_ui_message(w->ui, "The folder changed; choose again", true);
		update(w, BY_KEY);
		return;
	}
	act(w, id);
}

static bool one_of(const char *id, const char *const *ids)
{
	while (*ids && strcmp(id, *ids) != 0)
		ids++;
	return *ids != NULL;
}

/* The commands with their keys: all of them are the guide too. */
static void open_commands(struct tf_window *w, bool all)
{
	static const char *const never[] = {
		"execute", "guidance", "clear-screen", NULL
	};
	static const char *const last[] = {
		"cancel", "update", "reload-keys", "quit", NULL
	};
	const tam_tui_action_t *list[COMMANDS_MAX];
	struct atom_command commands[COMMANDS_MAX];
	char keys[COMMANDS_MAX][32], name[NAME_MAX * 4];
	size_t count = 0;
	size_t n = tam_tui_actions_list(w->actions, TF_VIEW, list, COMMANDS_MAX);
	for (int turn = 0; turn < 2; turn++)
		for (size_t i = 0; i < n; i++) {
			const char *id = list[i]->id;
			if (one_of(id, never) || one_of(id, last) != (turn == 1) ||
			    (!all && !(list[i]->flags & TAM_TUI_MENU)))
				continue;
			bool bound = tam_tui_actions_key(w->actions, TF_VIEW, id,
				keys[count], sizeof keys[count]);
			commands[count] = (struct atom_command){
				id, list[i]->title, bound ? keys[count] : NULL
			};
			count++;
		}
	const struct tf_browser_entry *entry = tf_ui_chosen(w->ui,
		w->ui->active == TF_LEFT ? TF_LEFT : TF_CENTER);
	clean(name, sizeof name, !all && entry ? entry->name : "Commands");
	entry_path(w->ui, w->menu_for);
	if (atom_commands_open_for(w->win, name, commands, count, chosen, w) < 0)
		tf_ui_message(w->ui, "Cannot open the commands", true);
}

static void face_help(void *data)
{
	open_commands(data, true);
}

static void open_wanted(void *data)
{
	struct tf_window *w = data;
	if (!w->menu_wanted || w->over)
		return;
	w->menu_wanted = false;
	open_commands(w, false);
	update(w, BY_POINTER);
}

static void face_menu(void *data, bool all)
{
	struct tf_window *w = data;
	if (all) {
		open_commands(w, true);
		return;
	}
	/* After the press, which still belongs to the list. */
	w->menu_wanted = true;
	atom_loop_defer(atom_main_loop(), open_wanted, w);
}

static bool face_menu_open(void *data)
{
	return ((struct tf_window *)data)->menu_press;
}

static void face_redraw(void *data)
{
	(void)data; /* nothing else draws in a window */
}

static bool face_open(void *data, const char *path, char *why, size_t cap)
{
	(void)data;
	return tf_open_beside(path, why, cap);
}

/* ---- What the user does --------------------------------------------------- */

static void make_hints(struct tf_window *w)
{
	static const char *const ids[] = { "execute", "find", "guidance", "quit" };
	static const char *const names[] = { "Commands", "Find", "Guide", "Quit" };
	w->hints[0] = '\0';
	for (int i = 0; i < 4; i++) {
		char key[32];
		size_t used = strlen(w->hints);
		if (tam_tui_actions_key(w->actions, TF_VIEW, ids[i], key, sizeof key))
			snprintf(w->hints + used, sizeof w->hints - used, "%s%s %s",
			         used ? "   " : "", key, names[i]);
	}
}

static void reload_keys(struct tf_window *w)
{
	char err[256];
	if (tam_tui_actions_reload(w->actions, err, sizeof err) < 0)
		tf_ui_message(w->ui, err, true);
	else
		tf_ui_message(w->ui, "Keys reloaded", false);
	make_hints(w);
}

static void act(struct tf_window *w, const char *id)
{
	struct tf_ui *ui = w->ui;
	off_t from, to;
	if (strcmp(id, "reload-keys") == 0) {
		reload_keys(w);
	} else if (strcmp(id, "copy") == 0 && ui->active == TF_RIGHT &&
	           atom_reader_selection_get(w->reader, &from, &to)) {
		bool copied = atom_reader_copy(w->reader) == 0;
		tf_ui_message(ui, copied ? "Copied the selected text" :
		              "Cannot copy the selected text", !copied);
	} else {
		const tam_tui_event_t event = {
			.type = TAM_TUI_EVENT_ACTION, .action = id
		};
		tf_ui_event(ui, &event);
	}
	update(w, BY_KEY);
}

void tf_window_action(struct tf_window *w, const char *id)
{
	/* The folder a right click named was for that menu only. */
	w->ui->paste_into[0] = '\0';
	act(w, id);
}

bool tf_window_key(void *data, const tam_key_event_t *key)
{
	struct tf_window *w = data;
	if (w->over)
		return true;
	bool second = tam_tui_press_waiting(&w->press);
	const char *id = tam_tui_actions_press(w->actions, TF_VIEW, &w->press, key);
	if (id) {
		tf_window_action(w, id);
		return true;
	}
	if (!second && !tam_tui_press_waiting(&w->press))
		return false;
	show_status(w);
	return true;
}

/* The pointer chose a row, as it does in a terminal. */
static void hover(struct tf_window *w, int column, size_t row)
{
	struct tf_ui *ui = w->ui;
	const tam_tui_event_t event = {
		.type = TAM_TUI_EVENT_HOVER, .index = row,
		.target = column == TF_RIGHT ? (void *)&ui->view :
		          (void *)&ui->lists[column]
	};
	if (column != TF_RIGHT)
		ui->lists[column].current = row;
	tf_ui_event(ui, &event);
}

static void row_hover(void *data, size_t row)
{
	struct tf_rows *r = data;
	struct tf_window *w = r->window;
	/* A line being typed is about the row that was chosen for it. */
	if (w->over || atom_find_bar_is_open(w->bar))
		return;
	hover(w, r->column, row);
	update(w, BY_POINTER);
}

/* A press elsewhere ends the line being typed: a list that was narrowed stays
 * so, and the press is for what it shows. */
static void leave_bar(struct tf_window *w)
{
	if (!atom_find_bar_is_open(w->bar))
		return;
	char text[256];
	snprintf(text, sizeof text, "%s", atom_find_bar_text_get(w->bar));
	bool find = w->ui->prompt == TF_PROMPT_FIND;
	atom_find_bar_close(w->bar);
	w->focus = -1;
	tf_window_answer(w, find ? text : NULL);
}

void tf_window_press(struct tf_window *w, int column, size_t row, bool again)
{
	struct tf_ui *ui = w->ui;
	struct stat st;
	char path[PATH_MAX];
	if (w->over)
		return;
	leave_bar(w);
	const struct tf_browser_entry *entry =
		tf_browser_get(&ui->browsers[column], row);
	if (!entry) {
		/* Beside the rows: only the column is chosen. */
		const tam_tui_event_t event = {
			.type = TAM_TUI_EVENT_FOCUS, .index = SIZE_MAX,
			.target = &ui->lists[column], .clicked = true
		};
		tf_ui_event(ui, &event);
		update(w, BY_POINTER);
		return;
	}
	if (ui->active != column || ui->lists[column].current != row)
		hover(w, column, row);
	/* The first press of a double click may have opened a folder, with
	 * another entry under the pointer: the second is not for that one. */
	entry_path(ui, path);
	if (again && !entry->up) {
		if (*path && strcmp(path, w->pressed) == 0) {
			ui->locked[TF_CENTER] = w->locked_before;
			tf_window_action(w, "open");
		}
		return;
	}
	bool file = column == TF_CENTER && entry->kind != TF_ENTRY_DIRECTORY &&
	            *path && stat(path, &st) == 0 && !S_ISDIR(st.st_mode);
	snprintf(w->pressed, sizeof w->pressed, "%s", file ? path : "");
	w->locked_before = ui->locked[TF_CENTER];
	const tam_tui_event_t event = {
		.type = TAM_TUI_EVENT_ACTION, .action = "open", .index = row,
		.target = &ui->lists[column], .clicked = true
	};
	ui->paste_into[0] = '\0';
	tf_ui_event(ui, &event);
	update(w, BY_POINTER);
}

static void row_press(void *data, size_t row, bool again)
{
	struct tf_rows *r = data;
	tf_window_press(r->window, r->column, row, again);
}

void tf_window_menu(struct tf_window *w, int column, size_t row)
{
	struct tf_ui *ui = w->ui;
	if (w->over || !tf_browser_get(&ui->browsers[column], row))
		return;
	leave_bar(w);
	const tam_tui_event_t event = {
		.type = TAM_TUI_EVENT_FOCUS, .index = row,
		.target = &ui->lists[column], .clicked = true
	};
	ui->lists[column].current = row;
	w->menu_press = true;
	tf_ui_event(ui, &event);
	w->menu_press = false;
	update(w, BY_POINTER);
}

static void row_title(void *data, int column)
{
	static const char *const sorts[] = {
		"sort-name", "sort-size", "sort-created", "sort-updated"
	};
	struct tf_rows *r = data;
	if (r->window->over || r->column != TF_CENTER)
		return;
	leave_bar(r->window);
	tf_window_action(r->window, sorts[column]);
}

static bool row_key(void *data, const tam_key_event_t *key)
{
	return tf_window_key(((struct tf_rows *)data)->window, key);
}

static bool on_button(atom_widget *hit, int x, int y,
                      enum atom_pointer_button button, void *data)
{
	struct tf_window *w = data;
	if (button != ATOM_POINTER_RIGHT)
		return false;
	for (int i = 0; i < 2; i++)
		if (hit == w->lists[i])
			tf_window_menu(w, i, atom_rows_at(hit, x, y));
	return true;
}

static void on_widget(atom_widget *win, atom_widget *over, void *data)
{
	(void)win;
	struct tf_window *w = data;
	if (w->over || over != w->reader || w->ui->active == TF_RIGHT ||
	    atom_find_bar_is_open(w->bar))
		return;
	hover(w, TF_RIGHT, SIZE_MAX);
	update(w, BY_POINTER);
}

static void text_click(void *data, off_t row, ssize_t link)
{
	(void)row;
	(void)link;
	struct tf_window *w = data;
	if (w->over)
		return;
	leave_bar(w);
	hover(w, TF_RIGHT, SIZE_MAX);
	tf_ui_message(w->ui, "", false);
	update(w, BY_POINTER);
}

/* The reader scrolled by itself: the core learns which line is at the top. */
static void on_scroll(atom_widget *reader, void *data)
{
	struct tf_window *w = data;
	const struct tf_preview *p = &w->ui->preview;
	if (w->over || p->line_count == 0)
		return;
	w->text_top = line_of(p, atom_reader_top_get(reader));
	w->ui->view.top = w->text_top;
	show_status(w);
}

static void send_text(struct tf_window *w, tam_tui_event_type_t type,
                      const char *text)
{
	const tam_tui_event_t event = {
		.type = type, .text = text, .len = text ? strlen(text) : 0
	};
	tf_ui_event(w->ui, &event);
	update(w, BY_KEY);
}

static void bar_changed(atom_widget *bar, const char *text, void *data)
{
	(void)bar;
	struct tf_window *w = data;
	if (!w->over && w->ui->prompt != TF_PROMPT_NONE)
		send_text(w, TAM_TUI_EVENT_CHANGE, text);
}

void tf_window_answer(struct tf_window *w, const char *text)
{
	if (w->over)
		return;
	send_text(w, text ? TAM_TUI_EVENT_SUBMIT : TAM_TUI_EVENT_CANCEL, text);
}

static void bar_done(atom_widget *bar, const char *text, void *data)
{
	struct tf_window *w = data;
	char line[PATH_MAX];
	if (w->over)
		return;
	/* Closing the bar may free the text. */
	snprintf(line, sizeof line, "%s", text ? text : "");
	atom_find_bar_close(bar);
	w->focus = -1; /* wherever the bar gave it */
	tf_window_answer(w, text ? line : NULL);
}

static void on_keys_file(int fd, unsigned events, void *data)
{
	(void)events;
	struct tf_window *w = data;
	if (tam_tui_keys_signaled(w->actions, fd))
		reload_keys(w);
	update(w, BY_POINTER);
}

/* A copy or move is not left half done without a word. */
static void on_close(atom_widget *win, void *data)
{
	(void)win;
	struct tf_window *w = data;
	if (!w->over)
		tf_window_action(w, "quit");
}

/* ---- Layout --------------------------------------------------------------- */

static void after_layout(void *data)
{
	struct tf_window *w = data;
	if (!w->over)
		update(w, BY_POINTER);
}

/* Close or open one side of a pair. */
static void open_side(atom_widget *panes, atom_widget *side, bool first,
                      bool open, double *share)
{
	if (!open)
		*share = atom_panes_ratio_get(panes);
	atom_visible_set(side, open);
	atom_panes_ratio_set(panes, open ? *share : first ? 0.0 : 1.0);
}

static void on_layout(atom_widget *win, int width, void *data)
{
	struct tf_window *w = data;
	struct tf_ui *ui = w->ui;
	bool right = width >= atom_widget_px(win, RIGHT_FROM);
	bool left = width >= atom_widget_px(win, LEFT_FROM);
	if (right != ui->open[TF_RIGHT])
		open_side(w->inner, atom_panes_second(w->inner), false, right,
		          &w->shares[1]);
	if (left != ui->open[TF_LEFT])
		open_side(w->outer, atom_panes_first(w->outer), true, left,
		          &w->shares[0]);
	ui->open[TF_RIGHT] = right;
	ui->open[TF_LEFT] = left;
	if (!ui->open[ui->active])
		ui->active = TF_CENTER;
	/* How many rows a page has is known after this. */
	atom_loop_defer(atom_main_loop(), after_layout, w);
}

static atom_widget *column_box(atom_widget *parent, enum atom_orient way)
{
	atom_widget *box = atom_box_add(parent, way);
	atom_box_padding_set(box, 0);
	atom_box_spacing_set(box, 0);
	atom_expand(box, 1, 1);
	return box;
}

static bool build(struct tf_window *w)
{
	static const char *const styles[7] = {
		"heading", "small", "small", "accent", "small", "", ""
	};
	const int *ratios = w->ui->cfg->ratios;
	const struct atom_find_bar_model bar = {
		.changed = bar_changed, .done = bar_done, .data = w
	};
	const struct atom_reader_model reader = {
		.read = text_read, .size = text_size, .click = text_click,
		.key = tf_window_key, .data = w
	};
	atom_style(w->win, "flush");
	atom_widget *all = column_box(w->win, ATOM_VERTICAL);
	w->header = atom_win_header_add(all, "tam-file", TAM_FILE_VERSION);
	w->outer = atom_panes_add(all, ATOM_HORIZONTAL);
	atom_expand(w->outer, 1, 1);
	w->inner = atom_panes_add(atom_panes_second(w->outer), ATOM_HORIZONTAL);
	atom_expand(w->inner, 1, 1);
	atom_widget *places[2] = {
		atom_panes_first(w->outer), atom_panes_first(w->inner)
	};
	for (int i = 0; i < 2; i++) {
		w->rows[i].window = w;
		w->rows[i].column = i;
		w->rows[i].count = SIZE_MAX;
		const struct atom_rows_model model = {
			row_count, row_fill, row_hover, row_press, row_title,
			row_key, &w->rows[i]
		};
		w->lists[i] = atom_rows_add(places[i], &model);
	}
	atom_widget *right = atom_panes_second(w->inner);
	atom_widget *about = atom_box_add(right, ATOM_VERTICAL);
	atom_box_spacing_set(about, 2);
	atom_box_padding_set(about, 8);
	bool labels = true;
	for (int i = 0; i < 7; i++) {
		w->details[i] = atom_label_add(about, "");
		atom_label_wrap_set(w->details[i], true);
		atom_style(w->details[i], styles[i]);
		labels = labels && w->details[i];
	}
	w->reader = atom_reader_add(right, &reader);
	atom_reader_wrap_set(w->reader, false);
	w->bar = atom_find_bar_add(all, &bar);
	w->status = atom_status_add(all);
	if (!labels || !w->header || !w->lists[0] || !w->lists[1] || !w->reader || !w->bar ||
	    !w->status)
		return false;
	double total = ratios[0] + ratios[1] + ratios[2];
	atom_panes_ratio_set(w->outer, ratios[0] / total);
	atom_panes_ratio_set(w->inner,
	                     (double)ratios[1] / (ratios[1] + ratios[2]));
	return atom_on(w->reader, ATOM_CHANGED, on_scroll, w) == 0 &&
	       atom_on(w->win, ATOM_CLOSE, on_close, w) == 0;
}

int tf_window_open(struct tf_window *w, atom_widget *win, struct tf_ui *ui,
                   tam_tui_actions_t *actions)
{
	*w = (struct tf_window){ .ui = ui, .win = win, .actions = actions,
	                         .focus = -1, .job_fd = -1, .keys_fd = -1 };
	ui->face = (struct tf_face){
		.prompt = face_prompt, .confirm = face_confirm, .help = face_help,
		.menu = face_menu, .menu_open = face_menu_open,
		.redraw = face_redraw, .open = face_open, .data = w
	};
	ui->open[TF_LEFT] = ui->open[TF_CENTER] = ui->open[TF_RIGHT] = true;
	if (!build(w))
		return -1;
	make_hints(w);
	atom_win_prepare_layout_set(win, on_layout, w);
	atom_win_button_press_set(win, on_button, w);
	atom_win_widget_hover_set(win, on_widget, w);
	w->keys_fd = tam_tui_keys_watch(actions);
	if (w->keys_fd >= 0)
		(void)atom_loop_watch(atom_main_loop(), w->keys_fd, ATOM_FD_READ,
		                      on_keys_file, w);
	/* An ordinary folder and file are whole in the first frame. */
	tf_ui_step(ui);
	w->looked = tam_monotonic_ms();
	update(w, BY_KEY);
	return 0;
}

void tf_window_close(struct tf_window *w)
{
	struct atom_loop *loop = atom_main_loop();
	w->over = true;
	if (w->job_fd >= 0)
		atom_loop_unwatch(loop, w->job_fd);
	if (w->keys_fd >= 0) {
		atom_loop_unwatch(loop, w->keys_fd);
		close(w->keys_fd);
	}
	atom_loop_timer_cancel(loop, w->later);
	tam_loop_defer_cancel(loop, work_on, w);
	tam_loop_defer_cancel(loop, after_layout, w);
	tam_loop_defer_cancel(loop, open_wanted, w);
	tam_watch_free(w->watch);
	atom_del(w->win);
	tam_tui_actions_free(w->actions);
}

int tf_window_run(const struct tf_config *cfg, tam_tui_actions_t *actions,
                  const char *startup_dir, const char *note, char *why,
                  size_t cap)
{
	static struct tf_ui ui;
	static struct tf_window w;
	atom_widget *win = atom_init() == 0 ?
		atom_win_add("tam-file", APP_ID, WIDTH, HEIGHT) : NULL;
	if (!win) {
		snprintf(why, cap, "%s", atom_error());
		atom_shutdown();
		return TF_NO_WINDOW;
	}
	/* What it opens is in windows too. */
	(void)tam_ui_pass_on(TAM_UI_GUI);
	tf_ui_init(&ui, cfg, startup_dir);
	if (*note)
		tf_ui_message(&ui, note, true);
	int code = 1;
	if (tf_window_open(&w, win, &ui, actions) == 0) {
		code = atom_run();
		if (w.over)
			code = w.code;
		else if (code != 0 && atom_display_closed())
			code = 0; /* logging out */
		else if (code != 0)
			fprintf(stderr, "tam-file: %s\n", atom_error());
	} else {
		fprintf(stderr, "tam-file: out of memory\n");
	}
	tf_window_close(&w);
	tf_ui_close(&ui);
	atom_shutdown();
	return code;
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "ui.h"
#include "trash.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Entries read at once before drawing, so that an ordinary folder appears
 * whole and only a large one fills in. */
#define FIRST_READ 1024

/* ---- Paths ---------------------------------------------------------- */

bool tf_is_top(const char *path)
{
	return strcmp(path, "/") == 0;
}

const char *tf_base_name(const char *path)
{
	const char *slash = strrchr(path, '/');
	return slash ? slash + 1 : path;
}

static void parent_of(const char *path, char parent[PATH_MAX])
{
	snprintf(parent, PATH_MAX, "%s", path);
	char *slash = strrchr(parent, '/');
	if (slash && slash != parent)
		*slash = '\0';
	else
		snprintf(parent, PATH_MAX, "/");
}

static bool join(char out[PATH_MAX], const char *dir, const char *name)
{
	return snprintf(out, PATH_MAX, "%s%s%s", dir, tf_is_top(dir) ? "" : "/",
	                name) < PATH_MAX;
}

/* ---- The two lists -------------------------------------------------- */

const struct tf_browser_entry *tf_ui_chosen(const struct tf_ui *ui, int column)
{
	return tf_browser_get(&ui->browsers[column],
	                      ui->lists[column].current);
}

/* The folder a row on the left stands for. */
static bool folder_of(const struct tf_ui *ui,
                      const struct tf_browser_entry *entry,
                      char out[PATH_MAX])
{
	const char *base = ui->browsers[TF_LEFT].path;
	if (!entry || !base)
		return false;
	if (entry->up)
		return snprintf(out, PATH_MAX, "%s", base) < PATH_MAX;
	return join(out, base, entry->name);
}

/* Is this the row whose contents the next column shows? */
bool tf_ui_is_shown(const struct tf_ui *ui, int column,
                    const struct tf_browser_entry *entry)
{
	if (column == TF_CENTER)
		return *ui->preview.path &&
		       strcmp(entry->name, ui->preview.name) == 0;
	char path[PATH_MAX];
	return folder_of(ui, entry, path) && strcmp(path, ui->folder) == 0;
}

/* The first entry, or the row for the folder itself when it is alone. */
static size_t first_row(const struct tf_browser *browser)
{
	size_t up = tf_browser_up_rows(browser);
	return browser->visible_count > up ? up : 0;
}

static void choose(struct tf_ui *ui, int column, const char *name)
{
	size_t row = tf_browser_index(&ui->browsers[column], name);
	ui->lists[column].current = row != SIZE_MAX ? row :
		first_row(&ui->browsers[column]);
}

/* ---- Sorting and narrowing kept for each folder ---------------------- */

static size_t find_saved(const struct tf_ui *ui, const char *path)
{
	size_t i = 0;
	while (i < ui->saved_count && strcmp(ui->saved[i].path, path) != 0)
		i++;
	return i;
}

/* The left column is never narrowed for long, so only its order is kept. */
static void save_state(struct tf_ui *ui, int column)
{
	const struct tf_browser *browser = &ui->browsers[column];
	if (!browser->path)
		return;
	size_t i = find_saved(ui, browser->path);
	if (i == ui->saved_count) {
		if (i >= sizeof ui->saved / sizeof ui->saved[0])
			return;
		snprintf(ui->saved[i].path, sizeof ui->saved[i].path, "%s",
		         browser->path);
		ui->saved[i].filter[0] = '\0';
		ui->saved_count++;
	}
	ui->saved[i].sort_mode = browser->sort_mode;
	ui->saved[i].sort_desc = browser->sort_desc;
	if (column == TF_CENTER)
		snprintf(ui->saved[i].filter, sizeof ui->saved[i].filter,
		         "%s", browser->filter);
}

static void restore_state(struct tf_ui *ui, int column)
{
	struct tf_browser *browser = &ui->browsers[column];
	size_t i = browser->path ? find_saved(ui, browser->path) :
		ui->saved_count;
	if (i == ui->saved_count)
		return;
	tf_browser_set_sort_dir(browser, ui->saved[i].sort_mode,
	                        ui->saved[i].sort_desc);
	if (column == TF_CENTER)
		tf_browser_set_filter(browser, ui->saved[i].filter);
}

/* ---- Showing folders and files -------------------------------------- */

static void read_list(struct tf_ui *ui, int column, const char *path)
{
	struct tf_browser *browser = &ui->browsers[column];
	save_state(ui, column);
	(void)tf_browser_start(browser, path, ui->cfg->show_hidden);
	if (column == TF_LEFT) {
		browser->dirs_only = true;
		tf_browser_add_up(browser, tf_is_top(path) ? "/" : "..");
	}
	restore_state(ui, column);
	memset(&ui->lists[column], 0, sizeof ui->lists[column]);
	(void)tf_browser_step(browser, FIRST_READ);
	ui->seeking[column] = true;
}

/* Show a folder in the center, standing on `seek`. */
static void show_folder(struct tf_ui *ui, const char *path, const char *seek)
{
	bool same = ui->browsers[TF_CENTER].path &&
	            strcmp(ui->browsers[TF_CENTER].path, path) == 0;
	if (same && !*seek)
		return;
	snprintf(ui->seek, sizeof ui->seek, "%s", seek);
	if (same) {
		ui->seeking[TF_CENTER] = true;
		return;
	}
	char copy[PATH_MAX];
	snprintf(copy, sizeof copy, "%s", path);
	snprintf(ui->folder, sizeof ui->folder, "%s", copy);
	ui->locked[TF_CENTER] = false;
	tf_preview_close(&ui->preview);
	read_list(ui, TF_CENTER, copy);
}

static void show_entry(struct tf_ui *ui)
{
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, TF_CENTER);
	if (!entry) {
		tf_preview_close(&ui->preview);
		return;
	}
	if (tf_ui_is_shown(ui, TF_CENTER, entry))
		return;
	memset(&ui->view, 0, sizeof ui->view);
	tf_preview_show(&ui->preview, ui->folder, entry->name);
	tf_preview_step(&ui->preview);
}

/* Choose the rows that waited for a list to load, then show the entry. */
static void catch_up(struct tf_ui *ui)
{
	struct tf_browser *left = &ui->browsers[TF_LEFT];
	struct tf_browser *center = &ui->browsers[TF_CENTER];
	if (ui->seeking[TF_LEFT] && left->complete) {
		ui->seeking[TF_LEFT] = false;
		if (strcmp(ui->folder, left->path) == 0) {
			ui->lists[TF_LEFT].current = 0;
		} else {
			/* The folder shown always has a row, hidden or not. */
			const char *name = tf_base_name(ui->folder);
			(void)tf_browser_include(left, name);
			choose(ui, TF_LEFT, name);
		}
	}
	if (ui->seeking[TF_CENTER] && center->complete) {
		ui->seeking[TF_CENTER] = false;
		if (tf_browser_include(center, ui->seek) &&
		    tf_browser_index(center, ui->seek) == SIZE_MAX)
			tf_browser_set_filter(center, "");
		choose(ui, TF_CENTER, ui->seek);
		if (ui->locked[TF_CENTER] &&
		    tf_browser_index(center, ui->seek) == SIZE_MAX)
			ui->locked[TF_CENTER] = false;
	}
	if (!ui->seeking[TF_CENTER] &&
	    (!ui->locked[TF_CENTER] || !*ui->preview.path))
		show_entry(ui);
}

/* Show what is chosen, unless a lock holds it. A locked file holds its
 * folder too. Only the column in use changes the one beside it. */
static void follow(struct tf_ui *ui)
{
	char path[PATH_MAX];
	if (ui->active == TF_LEFT && !ui->locked[TF_LEFT] &&
	    !ui->locked[TF_CENTER] && !ui->seeking[TF_LEFT] &&
	    folder_of(ui, tf_ui_chosen(ui, TF_LEFT), path))
		show_folder(ui, path, "");
	catch_up(ui);
}

/* In a column that is not in use, the choice stands on what is shown: a lock
 * lets it wander only while the pointer or the keys are there. */
static void settle(struct tf_ui *ui)
{
	const struct tf_browser *left = &ui->browsers[TF_LEFT];
	size_t row;
	if (ui->active != TF_LEFT && !ui->seeking[TF_LEFT] && left->path) {
		if (strcmp(ui->folder, left->path) == 0)
			ui->lists[TF_LEFT].current = 0;
		else if ((row = tf_browser_index(left,
		                                 tf_base_name(ui->folder))) != SIZE_MAX)
			ui->lists[TF_LEFT].current = row;
	}
	if (ui->active != TF_CENTER && !ui->seeking[TF_CENTER] &&
	    *ui->preview.path &&
	    (row = tf_browser_index(&ui->browsers[TF_CENTER],
	                            ui->preview.name)) != SIZE_MAX)
		ui->lists[TF_CENTER].current = row;
}

/* Make `path` the current folder: on the left among its siblings, with its
 * contents in the center. */
static void go(struct tf_ui *ui, const char *path, const char *seek)
{
	char folder[PATH_MAX], base[PATH_MAX];
	snprintf(folder, sizeof folder, "%s", path);
	parent_of(folder, base);
	struct tf_browser *left = &ui->browsers[TF_LEFT];
	if (!left->path || strcmp(left->path, base) != 0)
		read_list(ui, TF_LEFT, base);
	else
		tf_browser_set_filter(left, "");
	ui->seeking[TF_LEFT] = true;
	ui->locked[TF_CENTER] = false;
	show_folder(ui, folder, seek);
	catch_up(ui);
}

static void navigate(struct tf_ui *ui, const char *path, const char *seek)
{
	char folder[PATH_MAX];
	snprintf(folder, sizeof folder, "%s", path);
	/* Going back returns to the folder that was on show. When that is this
	 * one already, only looked at so far, the one before it stands. */
	const char *from = *ui->folder ? ui->folder : folder;
	if (strcmp(ui->folder, folder) != 0)
		snprintf(ui->history[ui->history_index],
		         sizeof ui->history[0], "%s", from);
	go(ui, folder, seek);
	if (strcmp(ui->history[ui->history_index], folder) == 0)
		return;
	size_t max = sizeof ui->history / sizeof ui->history[0];
	ui->history_count = ui->history_index + 1;
	if (ui->history_count == max) {
		memmove(ui->history, ui->history + 1,
		        sizeof ui->history - sizeof ui->history[0]);
		ui->history_count--;
	}
	snprintf(ui->history[ui->history_count], sizeof ui->history[0],
	         "%s", folder);
	ui->history_index = ui->history_count++;
}

static void history_back(struct tf_ui *ui)
{
	if (ui->history_index == 0) {
		tf_ui_message(ui, "No earlier folder", false);
		return;
	}
	go(ui, ui->history[--ui->history_index], "");
}

/* Go to a folder, or to a file in its folder, by its real place. */
static bool open_path(struct tf_ui *ui, const char *path)
{
	char real[PATH_MAX], dir[PATH_MAX];
	struct stat st;
	if (!realpath(path, real) || stat(real, &st) != 0) {
		int error = errno;
		char text[PATH_MAX + 64];
		snprintf(text, sizeof text, "%s: %s", path, strerror(error));
		tf_ui_message(ui, text, true);
		return false;
	}
	if (S_ISDIR(st.st_mode)) {
		navigate(ui, real, "");
	} else {
		parent_of(real, dir);
		navigate(ui, dir, tf_base_name(real));
		ui->active = TF_CENTER;
	}
	return true;
}

/* Up a level, standing on the folder left behind. In the left column that
 * is its first row, which may be on show already without being gone to. */
static void go_up(struct tf_ui *ui)
{
	char parent[PATH_MAX], from[PATH_MAX];
	if (tf_is_top(ui->folder))
		return;
	snprintf(from, sizeof from, "%s", ui->folder);
	if (ui->active == TF_LEFT)
		snprintf(parent, sizeof parent, "%s",
		         ui->browsers[TF_LEFT].path);
	else
		parent_of(from, parent);
	navigate(ui, parent, strcmp(from, parent) != 0 ? tf_base_name(from) : "");
}

/* The text shown stays where it was scrolled to, if it is still there. */
static void refresh(struct tf_ui *ui)
{
	char shown[PATH_MAX];
	const tam_tui_view_t view = ui->view;
	snprintf(shown, sizeof shown, "%s", ui->preview.path);
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, TF_CENTER);
	bool locked = ui->locked[TF_CENTER];
	char folder[PATH_MAX], base[PATH_MAX], name[NAME_MAX + 1];
	snprintf(name, sizeof name, "%s", locked ? ui->preview.name :
	         entry ? entry->name : "");
	snprintf(folder, sizeof folder, "%s", ui->folder);
	struct stat st;
	/* A folder moved or renamed away: go to what is left of its path. */
	while (!tf_is_top(folder) &&
	       (stat(folder, &st) != 0 || !S_ISDIR(st.st_mode))) {
		parent_of(folder, base);
		snprintf(folder, sizeof folder, "%s", base);
		name[0] = '\0';
		locked = false;
	}
	snprintf(ui->folder, sizeof ui->folder, "%s", folder);
	parent_of(folder, base);
	read_list(ui, TF_LEFT, base);
	tf_preview_close(&ui->preview);
	snprintf(ui->seek, sizeof ui->seek, "%s", name);
	read_list(ui, TF_CENTER, folder);
	ui->locked[TF_CENTER] = locked;
	catch_up(ui);
	if (*shown && strcmp(ui->preview.path, shown) == 0)
		ui->view = view;
}

void tf_ui_refresh(struct tf_ui *ui)
{
	refresh(ui);
	settle(ui);
}

bool tf_ui_loading(const struct tf_ui *ui)
{
	return !ui->browsers[TF_LEFT].complete ||
	       !ui->browsers[TF_CENTER].complete || ui->preview.loading;
}

void tf_ui_step(struct tf_ui *ui)
{
	for (int i = 0; i < 2; i++)
		if (!ui->browsers[i].complete)
			(void)tf_browser_step(&ui->browsers[i], 256);
	tf_preview_step(&ui->preview);
	catch_up(ui);
}

void tf_ui_message(struct tf_ui *ui, const char *text, bool error)
{
	snprintf(ui->message, sizeof ui->message, "%s", text ? text : "");
	ui->error = error;
}

/* ---- Start and stop ------------------------------------------------- */

void tf_ui_init(struct tf_ui *ui, const struct tf_config *cfg,
                const char *startup_dir)
{
	memset(ui, 0, sizeof *ui);
	ui->cfg = cfg;
	ui->running = true;
	ui->active = TF_CENTER;
	ui->history_count = 1;
	if (!open_path(ui, startup_dir)) {
		/* Start somewhere, and keep the reason on the screen. */
		char cwd[PATH_MAX];
		navigate(ui, getcwd(cwd, sizeof cwd) && *cwd == '/' ? cwd : "/",
		         "");
	}
}

void tf_ui_close(struct tf_ui *ui)
{
	struct tf_result result;
	tf_job_stop(&ui->job, &result);
	tf_browser_cancel(&ui->browsers[TF_LEFT]);
	tf_browser_cancel(&ui->browsers[TF_CENTER]);
	tf_preview_close(&ui->preview);
}

/* ---- Actions -------------------------------------------------------- */

/* A folder on the left. A click locks it, or unlocks the locked one; Enter
 * moves on to its contents. Either one on ".." goes up. */
static void open_left(struct tf_ui *ui, bool click)
{
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, TF_LEFT);
	char path[PATH_MAX];
	if (!folder_of(ui, entry, path))
		return;
	if (entry->up && !tf_is_top(path)) {
		go_up(ui);
		return;
	}
	bool shown = strcmp(path, ui->folder) == 0;
	if (click && shown && ui->locked[TF_LEFT]) {
		ui->locked[TF_LEFT] = false;
		return;
	}
	if (click)
		ui->locked[TF_LEFT] = true;
	else
		ui->active = TF_CENTER;
	show_folder(ui, path, "");
	catch_up(ui);
}

/* Open the chosen file and come back to the same row. The folder is read
 * again, since the file may have changed or gone. */
static void open_file(struct tf_ui *ui, const char *path)
{
	char why[256] = "";
	bool opened = ui->face.open(ui->face.data, path, why, sizeof why);
	refresh(ui);
	tf_ui_message(ui, why, !opened);
}

/* An entry in the center. Folders open, and so do files, or a link to one.
 * Links to folders are followed. A click never opens a file: it locks it, or
 * unlocks the locked one, and it goes where a link goes. */
static void open_center(struct tf_ui *ui, bool click, bool say)
{
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, TF_CENTER);
	char path[PATH_MAX];
	struct stat st;
	if (!entry || !join(path, ui->folder, entry->name)) {
		if (say)
			tf_ui_message(ui, "No entry selected", false);
		return;
	}
	if (entry->kind == TF_ENTRY_DIRECTORY) {
		navigate(ui, path, "");
	} else if (entry->kind == TF_ENTRY_SYMLINK &&
	           (click || stat(path, &st) != 0 || S_ISDIR(st.st_mode))) {
		(void)open_path(ui, path);
	} else if (click) {
		bool shown = tf_ui_is_shown(ui, TF_CENTER, entry);
		ui->locked[TF_CENTER] = !(shown && ui->locked[TF_CENTER]);
		show_entry(ui);
	} else {
		open_file(ui, path);
	}
}

static void open_entry(struct tf_ui *ui, bool click, bool say)
{
	if (ui->active == TF_LEFT)
		open_left(ui, click);
	else
		open_center(ui, click, say);
}

/* A click on a row that was not the chosen one, as in a terminal that does
 * not report the pointer: a folder or link is only chosen. */
static void click_row(struct tf_ui *ui)
{
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, ui->active);
	if (!entry)
		return;
	if (ui->active == TF_CENTER && (entry->kind == TF_ENTRY_DIRECTORY ||
	                                entry->kind == TF_ENTRY_SYMLINK))
		follow(ui);
	else
		open_entry(ui, true, false);
}

static void move_column(struct tf_ui *ui, int step, bool round)
{
	int to = ui->active;
	do {
		to += step;
		if (round)
			to = (to + 3) % 3;
		if (to < 0 || to > 2)
			return;
	} while (!ui->open[to]);
	ui->active = to;
}

/* The right arrow in the center. The column on the right has text to scroll
 * for a file only, so a folder, or a link to one, opens instead. */
static void right_from_center(struct tf_ui *ui)
{
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, TF_CENTER);
	char path[PATH_MAX];
	struct stat st;
	if (!entry)
		return;
	if (entry->kind == TF_ENTRY_DIRECTORY ||
	    (entry->kind == TF_ENTRY_SYMLINK &&
	     join(path, ui->folder, entry->name) &&
	     stat(path, &st) == 0 && S_ISDIR(st.st_mode)))
		open_center(ui, false, false);
	else
		move_column(ui, 1, false);
}

/* ---- Copy, move and rename ------------------------------------------- */

/* The entry that file actions are about, and where it is. */
static bool subject(struct tf_ui *ui, char path[PATH_MAX])
{
	int column = ui->active == TF_LEFT ? TF_LEFT : TF_CENTER;
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, column);
	if (!entry || entry->up) {
		tf_ui_message(ui, "No entry selected", false);
		return false;
	}
	return join(path, column == TF_LEFT ? ui->browsers[TF_LEFT].path :
	            ui->folder, entry->name);
}

static bool busy(struct tf_ui *ui)
{
	if (ui->job.pid <= 0)
		return false;
	tf_ui_message(ui, "Wait for the copy or move to finish, or stop it",
	              false);
	return true;
}

static void hold(struct tf_ui *ui, bool cut)
{
	char path[PATH_MAX], text[NAME_MAX + 64];
	if (!subject(ui, path))
		return;
	snprintf(ui->held, sizeof ui->held, "%s", path);
	ui->held_cut = cut;
	snprintf(text, sizeof text, "%s %.255s; Ctrl+V pastes it",
	         cut ? "Cut" : "Copied", tf_base_name(path));
	tf_ui_message(ui, text, false);
}

/* Read the folders again and stand on `path` when it is in the center. */
static void show_result(struct tf_ui *ui, const char *path)
{
	char parent[PATH_MAX];
	refresh(ui);
	parent_of(path, parent);
	if (strcmp(parent, ui->folder) == 0) {
		ui->locked[TF_CENTER] = false;
		snprintf(ui->seek, sizeof ui->seek, "%s", tf_base_name(path));
		ui->seeking[TF_CENTER] = true;
		catch_up(ui);
	}
}

/* A rename is one step: it needs no other process. */
static void rename_now(struct tf_ui *ui, const struct tf_op *op)
{
	struct tf_result result;
	char folder[PATH_MAX], text[NAME_MAX + 128];
	/* The folder on show may be the one renamed, or be inside it. */
	size_t len = strlen(op->from);
	bool shown = strncmp(ui->folder, op->from, len) == 0 &&
	             (ui->folder[len] == '\0' || ui->folder[len] == '/');
	if (shown && snprintf(folder, sizeof folder, "%s%s", op->to,
	                      ui->folder + len) >= (int)sizeof folder)
		shown = false;
	tf_op_run(op, NULL, &result);
	if (result.status != TF_DONE) {
		snprintf(text, sizeof text, "Not renamed: %s: %s",
		         tf_base_name(op->from), strerror(result.error));
		refresh(ui);
		tf_ui_message(ui, text, true);
		return;
	}
	if (strcmp(ui->held, op->from) == 0)
		snprintf(ui->held, sizeof ui->held, "%s", op->to);
	if (shown)
		snprintf(ui->folder, sizeof ui->folder, "%s", folder);
	show_result(ui, op->to);
	snprintf(text, sizeof text, "Renamed to %.255s", tf_base_name(op->to));
	tf_ui_message(ui, text, false);
}

static void finish_op(struct tf_ui *ui, const struct tf_op *op,
                      const struct tf_result *result);

static bool same_device(const char *a, const char *b)
{
	struct stat sa, sb;
	char probe[PATH_MAX];
	if (stat(a, &sa) != 0)
		return false;
	snprintf(probe, sizeof probe, "%s", b);
	while (stat(probe, &sb) != 0) {
		if (errno != ENOENT || tf_is_top(probe))
			return false;
		parent_of(probe, probe);
	}
	return sa.st_dev == sb.st_dev;
}

static void start_job(struct tf_ui *ui, const struct tf_op *op)
{
	char a[PATH_MAX], b[PATH_MAX];
	parent_of(op->from, a);
	parent_of(op->to, b);
	if (op->kind == TF_OP_TRASH || op->kind == TF_OP_RESTORE) {
		if (same_device(a, b)) {
			struct tf_result result;
			tf_op_run(op, NULL, &result);
			finish_op(ui, op, &result);
			return;
		}
	} else if (op->move && strcmp(a, b) == 0) {
		rename_now(ui, op);
		return;
	}
	if (tf_job_start(&ui->job, op) != 0) {
		char text[128];
		snprintf(text, sizeof text, "Cannot start: %s", strerror(errno));
		if (op->kind == TF_OP_TRASH && op->info[0])
			(void)unlink(op->info);
		tf_ui_message(ui, text, true);
	}
}

/* Start, or first ask before a file is replaced. */
static void begin(struct tf_ui *ui, const struct tf_op *op)
{
	char why[NAME_MAX + 128], question[NAME_MAX + 192];
	switch (tf_op_check(op, why, sizeof why)) {
	case TF_CHECK_OK:
		start_job(ui, op);
		break;
	case TF_CHECK_EXISTS:
		snprintf(question, sizeof question, "Replace %s?", why);
		ui->pending = *op;
		if (ui->face.confirm(ui->face.data, question) == 0)
			ui->ask = TF_ASK_REPLACE;
		break;
	case TF_CHECK_REFUSED:
		if (op->kind == TF_OP_TRASH && op->info[0])
			(void)unlink(op->info);
		tf_ui_message(ui, why, true);
		break;
	}
}

/* The folder that the row under a right click stands for, or "". */
static void note_menu_row(struct tf_ui *ui, int column)
{
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, column);
	char path[PATH_MAX];
	struct stat st;
	ui->paste_into[0] = '\0';
	if (!entry)
		return;
	if (column == TF_LEFT) {
		if (!folder_of(ui, entry, path))
			return;
	} else if (!join(path, ui->folder, entry->name) ||
	           stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) {
		return; /* not a folder, nor a link to one */
	}
	snprintf(ui->paste_into, sizeof ui->paste_into, "%s", path);
}

static void paste(struct tf_ui *ui, const char *into)
{
	if (busy(ui))
		return;
	if (!*ui->held) {
		tf_ui_message(ui, "Nothing to paste; copy or cut first", false);
		return;
	}
	struct tf_op op = { .move = ui->held_cut };
	snprintf(op.from, sizeof op.from, "%s", ui->held);
	if (!join(op.to, *into ? into : ui->folder, tf_base_name(ui->held))) {
		tf_ui_message(ui, "That path is too long", true);
		return;
	}
	if (strcmp(op.from, op.to) == 0) {
		tf_ui_message(ui, "It is already in that folder", false);
		return;
	}
	begin(ui, &op);
}

static void start_rename(struct tf_ui *ui)
{
	if (busy(ui) || !subject(ui, ui->renaming))
		return;
	if (ui->face.prompt(ui->face.data, "Rename", "Rename",
	                    tf_base_name(ui->renaming)) == 0)
		ui->prompt = TF_PROMPT_RENAME;
}

static void finish_rename(struct tf_ui *ui, const char *name)
{
	struct tf_op op = { .move = true };
	char parent[PATH_MAX];
	if (strcmp(name, tf_base_name(ui->renaming)) == 0)
		return;
	if (!*name || strchr(name, '/') || strcmp(name, ".") == 0 ||
	    strcmp(name, "..") == 0) {
		tf_ui_message(ui, "A name cannot be empty, . or .., or hold /",
		              true);
		return;
	}
	parent_of(ui->renaming, parent);
	snprintf(op.from, sizeof op.from, "%s", ui->renaming);
	if (!join(op.to, parent, name)) {
		tf_ui_message(ui, "That path is too long", true);
		return;
	}
	begin(ui, &op);
}

/* Say how the job ended. */
static void finish_op(struct tf_ui *ui, const struct tf_op *op,
                      const struct tf_result *result)
{
	const char *name = tf_base_name(op->kind == TF_OP_RESTORE ?
	                             op->to : op->from);
	const char *why = result->error ? strerror(result->error) :
	                  "it changed, or is new";
	char text[PATH_MAX + 64];
	bool error = false;
	if (op->kind == TF_OP_TRASH) {
		switch (result->status) {
		case TF_DONE:
			snprintf(ui->last_trashed, sizeof ui->last_trashed, "%.*s",
			         (int)sizeof ui->last_trashed - 1, tf_base_name(op->to));
			snprintf(text, sizeof text, "Moved %.255s to Compost", name);
			break;
		case TF_CANCELLED:
			snprintf(text, sizeof text, "Stopped; %s is as it was", name);
			break;
		case TF_FAILED:
			error = true;
			if (result->error)
				snprintf(text, sizeof text,
				         "Not moved to Compost: %s: %s",
				         result->what, why);
			else
				snprintf(text, sizeof text, "%s", result->what);
			break;
		case TF_INCOMPLETE:
		default:
			error = true;
			snprintf(ui->last_trashed, sizeof ui->last_trashed, "%.*s",
			         (int)sizeof ui->last_trashed - 1, tf_base_name(op->to));
			snprintf(text, sizeof text,
			         "Copied to Compost, but the original %s is kept: %s",
			         result->what, why);
			break;
		}
		if (result->status == TF_DONE &&
		    strcmp(ui->held, op->from) == 0)
			ui->held[0] = '\0';
		refresh(ui);
		tf_ui_message(ui, text, error);
		return;
	}
	if (op->kind == TF_OP_RESTORE) {
		switch (result->status) {
		case TF_DONE:
			{
				char into[PATH_MAX];
				parent_of(op->to, into);
				bool away = strcmp(into, ui->folder) != 0;
				snprintf(text, sizeof text, "Restored %.255s%s%.255s",
				         name, away ? " to " : "",
				         away ? into : "");
			}
			if (strcmp(ui->last_trashed, tf_base_name(op->from)) == 0)
				ui->last_trashed[0] = '\0';
			break;
		case TF_CANCELLED:
			snprintf(text, sizeof text, "Stopped; %s stays in Compost",
			         name);
			break;
		case TF_FAILED:
			error = true;
			if (result->error)
				snprintf(text, sizeof text, "Not restored: %s: %s",
				         result->what, why);
			else
				snprintf(text, sizeof text, "%s", result->what);
			break;
		case TF_INCOMPLETE:
		default:
			error = true;
			snprintf(text, sizeof text,
			         "Restored, but the Compost copy %s is kept: %s",
			         result->what, why);
			break;
		}
		if (result->status == TF_DONE)
			show_result(ui, op->to);
		else
			refresh(ui);
		tf_ui_message(ui, text, error);
		return;
	}
	switch (result->status) {
	case TF_DONE:
		{
			char into[PATH_MAX];
			parent_of(op->to, into);
			bool away = strcmp(into, ui->folder) != 0;
			snprintf(text, sizeof text, "%s %.255s%s%.255s",
			         op->move ? "Moved" : "Copied", name,
			         away ? " into " : "",
			         away ? tf_base_name(into) : "");
		}
		break;
	case TF_CANCELLED:
		snprintf(text, sizeof text, "Stopped; %s is as it was", name);
		break;
	case TF_FAILED:
		error = true;
		if (result->error)
			snprintf(text, sizeof text, "Not %s: %s: %s",
			         op->move ? "moved" : "copied", result->what, why);
		else
			snprintf(text, sizeof text, "%s", result->what);
		break;
	case TF_INCOMPLETE:
	default:
		error = true;
		snprintf(text, sizeof text,
		         "Copied, but the original %s is kept: %s", result->what,
		         why);
		break;
	}
	if (op->move && result->status == TF_DONE &&
	    strcmp(ui->held, op->from) == 0)
		ui->held[0] = '\0';
	/* A question or a line being typed stays as it is. */
	if (result->status == TF_DONE)
		show_result(ui, op->to);
	else
		refresh(ui);
	tf_ui_message(ui, text, error);
}

static void job_ended(struct tf_ui *ui, const struct tf_result *result)
{
	const struct tf_op op = ui->job.op;
	finish_op(ui, &op, result);
}

static void trash_selected(struct tf_ui *ui)
{
	if (busy(ui))
		return;
	char path[PATH_MAX], why[NAME_MAX + 128];
	if (!subject(ui, path))
		return;
	struct tf_op op;
	if (!tf_trash_prepare(path, &op, why, sizeof why)) {
		tf_ui_message(ui, why, true);
		return;
	}
	begin(ui, &op);
}

static void restore_compost(struct tf_ui *ui)
{
	if (busy(ui))
		return;
	char trash_root[PATH_MAX], why[NAME_MAX + 128];
	if (!tf_trash_dir(trash_root, why, sizeof why)) {
		tf_ui_message(ui, why, true);
		return;
	}
	const char *trash_name = NULL;
	if (tf_trash_is_files_dir(ui->folder) && ui->active != TF_LEFT) {
		const struct tf_browser_entry *entry = tf_ui_chosen(ui, TF_CENTER);
		if (!entry) {
			tf_ui_message(ui, "No entry selected", false);
			return;
		}
		trash_name = entry->name;
	} else if (*ui->last_trashed) {
		trash_name = ui->last_trashed;
	} else {
		tf_ui_message(ui, "Open Compost to choose a file to restore",
		              false);
		return;
	}
	struct tf_op op;
	if (!tf_trash_restore_prepare(trash_root, trash_name, &op, why,
	                              sizeof why)) {
		tf_ui_message(ui, why, true);
		return;
	}
	begin(ui, &op);
}

static void open_compost(struct tf_ui *ui)
{
	char trash[PATH_MAX], files[PATH_MAX], why[NAME_MAX + 128];
	if (!tf_trash_ensure(trash, why, sizeof why) ||
	    !tf_trash_files_dir(files, why, sizeof why)) {
		tf_ui_message(ui, why, true);
		return;
	}
	if (open_path(ui, files))
		ui->active = TF_CENTER;
}

int tf_ui_job_fd(const struct tf_ui *ui)
{
	return ui->job.pid > 0 ? ui->job.fd : -1;
}

void tf_ui_job_step(struct tf_ui *ui)
{
	struct tf_result result;
	if (ui->job.pid > 0 && tf_job_read(&ui->job, &result)) {
		job_ended(ui, &result);
		settle(ui);
	}
}

static void ask_to(struct tf_ui *ui, enum tf_ask ask, const char *question)
{
	if (ui->face.confirm(ui->face.data, question) == 0)
		ui->ask = ask;
}

static void answer(struct tf_ui *ui, bool yes)
{
	enum tf_ask ask = ui->ask;
	ui->ask = TF_ASK_NOTHING;
	if (!yes)
		return;
	if (ask == TF_ASK_REPLACE) {
		ui->pending.replace = true;
		begin(ui, &ui->pending);
	} else if (ask == TF_ASK_STOP) {
		tf_job_cancel(&ui->job);
	} else if (ask == TF_ASK_QUIT) {
		ui->running = false; /* tf_ui_close stops the job */
	}
}

static void start_prompt(struct tf_ui *ui, enum tf_prompt prompt)
{
	const char *label = "Path", *submit = "Open", *initial = NULL;
	if (prompt == TF_PROMPT_FIND) {
		if (ui->active == TF_RIGHT)
			ui->active = TF_CENTER;
		const struct tf_browser_entry *entry = tf_ui_chosen(ui, ui->active);
		snprintf(ui->find_before, sizeof ui->find_before, "%s",
		         ui->browsers[ui->active].filter);
		snprintf(ui->chosen_before, sizeof ui->chosen_before, "%s",
		         entry && !entry->up ? entry->name : "");
		label = "Find";
		submit = "Keep";
		initial = ui->find_before;
	}
	if (ui->face.prompt(ui->face.data, label, submit, initial) == 0)
		ui->prompt = prompt;
}

/* The next or previous row of a narrowed list, going round. */
static void find_step(struct tf_ui *ui, int direction)
{
	int column = ui->active == TF_LEFT ? TF_LEFT : TF_CENTER;
	const struct tf_browser *browser = &ui->browsers[column];
	size_t count = browser->visible_count;
	if (!*browser->filter || !count) {
		tf_ui_message(ui, "Nothing to find; press / first", false);
		return;
	}
	tam_tui_list_t *list = &ui->lists[column];
	list->current = (list->current + count + (size_t)direction) % count;
	follow(ui);
}

static void apply_sort(struct tf_ui *ui, int column, enum tf_sort_mode mode,
                       bool toggle, bool reverse_only)
{
	struct tf_browser *browser = &ui->browsers[column];
	const struct tf_browser_entry *entry = tf_ui_chosen(ui, column);
	char name[NAME_MAX + 1] = "";
	bool up = entry && entry->up;
	if (entry && !up)
		snprintf(name, sizeof name, "%s", entry->name);
	if (reverse_only)
		tf_browser_set_sort_dir(browser, browser->sort_mode,
		                        !browser->sort_desc);
	else if (toggle)
		tf_browser_toggle_sort(browser, mode);
	else
		tf_browser_set_sort(browser, mode);
	save_state(ui, column);
	if (!up)
		choose(ui, column, name);
	follow(ui);
}

static void change_sort(struct tf_ui *ui)
{
	int column = ui->active == TF_LEFT ? TF_LEFT : TF_CENTER;
	enum tf_sort_mode next = (enum tf_sort_mode)
		((ui->browsers[column].sort_mode + 1) % TF_SORT_COUNT);
	apply_sort(ui, column, next, false, false);
}

/* Escape with nothing in front: the file's lock goes first, then the
 * folder's. */
static void unlock(struct tf_ui *ui)
{
	if (ui->locked[TF_CENTER])
		ui->locked[TF_CENTER] = false;
	else
		ui->locked[TF_LEFT] = false;
	follow(ui);
}

static bool move(struct tf_ui *ui, const char *id)
{
	if (ui->active == TF_RIGHT)
		return tam_tui_view_action(&ui->view,
		                           tf_preview_count(&ui->preview), id);
	if (!tam_tui_list_action(&ui->lists[ui->active],
	                         ui->browsers[ui->active].visible_count, id))
		return false;
	follow(ui);
	return true;
}

static void act(struct tf_ui *ui, const tam_tui_event_t *ev)
{
	const char *id = ev->action;
	bool error = ui->error;
	/* Only an action from the right click's own menu has its folder. */
	char into[PATH_MAX];
	snprintf(into, sizeof into, "%s", ui->paste_into);
	ui->paste_into[0] = '\0';
	tf_ui_message(ui, "", false);
	if (strcmp(id, "guidance") == 0) {
		ui->face.help(ui->face.data);
	} else if (strcmp(id, "execute") == 0) {
		ui->face.menu(ui->face.data, true);
	} else if (strcmp(id, "quit") == 0) {
		if (ui->job.pid > 0)
			ask_to(ui, TF_ASK_QUIT,
			       "Stop the copy or move, and quit?");
		else
			ui->running = false;
	} else if (strcmp(id, "copy") == 0) {
		hold(ui, false);
	} else if (strcmp(id, "cut") == 0) {
		hold(ui, true);
	} else if (strcmp(id, "paste") == 0) {
		paste(ui, into);
	} else if (strcmp(id, "rename") == 0) {
		start_rename(ui);
	} else if (strcmp(id, "delete") == 0) {
		trash_selected(ui);
	} else if (strcmp(id, "undo") == 0) {
		restore_compost(ui);
	} else if (strcmp(id, "open-compost") == 0) {
		open_compost(ui);
	} else if (strcmp(id, "stop-job") == 0) {
		if (ui->job.pid > 0)
			ask_to(ui, TF_ASK_STOP, "Stop the copy or move?");
		else
			tf_ui_message(ui, "Nothing is being copied or moved",
			              false);
	} else if (strcmp(id, "open") == 0) {
		/* A click on a row has a target; the menu's Open has none. */
		open_entry(ui, ev->clicked && ev->target, true);
	} else if (strcmp(id, "parent") == 0) {
		go_up(ui);
	} else if (strcmp(id, "left") == 0) {
		if (ui->active == TF_LEFT)
			go_up(ui);
		else
			move_column(ui, -1, false);
	} else if (strcmp(id, "right") == 0) {
		if (ui->active == TF_CENTER)
			right_from_center(ui);
		else
			move_column(ui, 1, false);
	} else if (strcmp(id, "next-pane") == 0) {
		move_column(ui, 1, true);
	} else if (strcmp(id, "previous-pane") == 0) {
		move_column(ui, -1, true);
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
		(void)open_path(ui, home && *home ? home : "/");
	} else if (strcmp(id, "back") == 0) {
		history_back(ui);
	} else if (strcmp(id, "sort") == 0) {
		change_sort(ui);
	} else if (strcmp(id, "sort-name") == 0) {
		apply_sort(ui, TF_CENTER, TF_SORT_NAME, true, false);
	} else if (strcmp(id, "sort-size") == 0) {
		apply_sort(ui, TF_CENTER, TF_SORT_SIZE, true, false);
	} else if (strcmp(id, "sort-created") == 0) {
		apply_sort(ui, TF_CENTER, TF_SORT_CREATED, true, false);
	} else if (strcmp(id, "sort-updated") == 0) {
		apply_sort(ui, TF_CENTER, TF_SORT_MTIME, true, false);
	} else if (strcmp(id, "sort-reverse") == 0) {
		int col = ui->active == TF_LEFT ? TF_LEFT : TF_CENTER;
		apply_sort(ui, col, ui->browsers[col].sort_mode, false, true);
	} else if (strcmp(id, "update") == 0) {
		refresh(ui);
		tf_ui_message(ui, "Folder refreshed", false);
	} else if (strcmp(id, "clear-screen") == 0) {
		ui->face.redraw(ui->face.data);
	} else if (strcmp(id, "cancel") == 0) {
		if (error)
			return;
		if (ui->job.pid > 0)
			ask_to(ui, TF_ASK_STOP, "Stop the copy or move?");
		else
			unlock(ui);
	} else {
		(void)move(ui, id);
	}
}

/* The pointer or the wheel reached a column. */
static int column_of(const struct tf_ui *ui, const void *target)
{
	return target == &ui->lists[TF_LEFT] ? TF_LEFT :
	       target == &ui->lists[TF_CENTER] ? TF_CENTER :
	       target == &ui->view ? TF_RIGHT : -1;
}

static void point(struct tf_ui *ui, const tam_tui_event_t *ev)
{
	int column = column_of(ui, ev->target);
	if (column < 0)
		return;
	ui->active = column;
	if (ev->type != TAM_TUI_EVENT_HOVER)
		tf_ui_message(ui, "", false);
	/* A right click opened the menu before the row's name was known to it:
	 * open it again under that name. */
	if (ui->face.menu_open(ui->face.data)) {
		if (column != TF_RIGHT && ev->type == TAM_TUI_EVENT_FOCUS &&
		    ev->index != SIZE_MAX)
			note_menu_row(ui, column);
		ui->face.menu(ui->face.data, false);
		follow(ui);
	} else if (column == TF_RIGHT) {
		return;
	} else if (ev->type == TAM_TUI_EVENT_FOCUS && ev->index != SIZE_MAX) {
		click_row(ui);
	} else {
		follow(ui);
	}
}

static void set_find(struct tf_ui *ui, const char *text, const char *name)
{
	tf_browser_set_filter(&ui->browsers[ui->active], text);
	choose(ui, ui->active, name);
	follow(ui);
}

void tf_ui_event(struct tf_ui *ui, const tam_tui_event_t *ev)
{
	switch (ev->type) {
	case TAM_TUI_EVENT_ACTION:
		act(ui, ev);
		break;
	case TAM_TUI_EVENT_FOCUS:
	case TAM_TUI_EVENT_SCROLL:
	case TAM_TUI_EVENT_HOVER:
		point(ui, ev);
		break;
	case TAM_TUI_EVENT_CHANGE:
		if (ui->prompt == TF_PROMPT_FIND)
			set_find(ui, ev->text, "");
		break;
	case TAM_TUI_EVENT_SUBMIT:
		if (ui->prompt == TF_PROMPT_FIND)
			save_state(ui, ui->active);
		else if (ui->prompt == TF_PROMPT_PATH && ev->len > 0)
			(void)open_path(ui, ev->text);
		else if (ui->prompt == TF_PROMPT_RENAME)
			finish_rename(ui, ev->text);
		ui->prompt = TF_PROMPT_NONE;
		break;
	case TAM_TUI_EVENT_ANSWER:
		answer(ui, ev->yes);
		break;
	case TAM_TUI_EVENT_CANCEL:
		if (ui->prompt == TF_PROMPT_FIND) {
			set_find(ui, ui->find_before, ui->chosen_before);
			save_state(ui, ui->active);
		}
		ui->prompt = TF_PROMPT_NONE;
		ui->ask = TF_ASK_NOTHING;
		ui->paste_into[0] = '\0';
		break;
	default:
		break;
	}
	settle(ui);
}

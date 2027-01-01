/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _DEFAULT_SOURCE
#include "ui.h"
#include "clip.h"
#include "trash.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#ifdef __linux__
#include <linux/stat.h>
#endif

#define FIRST_READ 1024

/* ---- Paths ---------------------------------------------------------- */

bool tf_is_top(const char *path)
{
	return path && strcmp(path, "/") == 0;
}

const char *tf_base_name(const char *path)
{
	if (!path)
		return "";
	if (tf_is_top(path))
		return "/";
	const char *slash = strrchr(path, '/');
	return slash && slash[1] ? slash + 1 : path;
}

void tf_parent_of(const char *path, char out[PATH_MAX])
{
	if (!path || !*path || tf_is_top(path)) {
		snprintf(out, PATH_MAX, "/");
		return;
	}
	snprintf(out, PATH_MAX, "%s", path);
	size_t len = strlen(out);
	while (len > 1 && out[len - 1] == '/')
		out[--len] = '\0';
	char *slash = strrchr(out, '/');
	if (slash && slash != out)
		*slash = '\0';
	else
		snprintf(out, PATH_MAX, "/");
}

static bool join(char out[PATH_MAX], const char *dir, const char *name)
{
	int n = snprintf(out, PATH_MAX, "%s%s%s", dir, tf_is_top(dir) ? "" : "/",
	                 name);
	return n >= 0 && n < PATH_MAX;
}

static enum tf_entry_kind kind_from_mode(mode_t mode)
{
	if (S_ISLNK(mode))
		return TF_ENTRY_SYMLINK;
	if (S_ISDIR(mode))
		return TF_ENTRY_DIRECTORY;
	if (S_ISREG(mode))
		return TF_ENTRY_FILE;
	if (S_ISFIFO(mode))
		return TF_ENTRY_FIFO;
	if (S_ISSOCK(mode))
		return TF_ENTRY_SOCKET;
	if (S_ISCHR(mode) || S_ISBLK(mode))
		return TF_ENTRY_DEVICE;
	return TF_ENTRY_OTHER;
}

static bool stat_path(const char *path, enum tf_entry_kind *kind, bool *broken,
                      off_t *size, time_t *btime, time_t *mtime,
                      bool *has_btime)
{
	struct stat st;
	if (kind)
		*kind = TF_ENTRY_OTHER;
	if (broken)
		*broken = false;
	if (size)
		*size = 0;
	if (btime)
		*btime = 0;
	if (mtime)
		*mtime = 0;
	if (has_btime)
		*has_btime = false;
#if defined(__linux__) && defined(SYS_statx) && defined(STATX_BTIME)
	struct statx stx;
	memset(&stx, 0, sizeof stx);
	if (syscall(SYS_statx, AT_FDCWD, path, AT_SYMLINK_NOFOLLOW,
	            STATX_BASIC_STATS | STATX_BTIME, &stx) == 0) {
		if (kind)
			*kind = kind_from_mode(stx.stx_mode);
		if (size)
			*size = (off_t)stx.stx_size;
		if (mtime)
			*mtime = (time_t)stx.stx_mtime.tv_sec;
		if (btime && (stx.stx_mask & STATX_BTIME)) {
			*btime = (time_t)stx.stx_btime.tv_sec;
			if (has_btime)
				*has_btime = true;
		}
		if (broken && kind && *kind == TF_ENTRY_SYMLINK) {
			struct stat target;
			*broken = stat(path, &target) != 0;
		}
		return true;
	}
#endif
	if (lstat(path, &st) != 0)
		return false;
	if (kind)
		*kind = kind_from_mode(st.st_mode);
	if (size)
		*size = st.st_size;
	if (mtime)
		*mtime = st.st_mtime;
	if (broken && kind && *kind == TF_ENTRY_SYMLINK) {
		struct stat target;
		*broken = stat(path, &target) != 0;
	}
	return true;
}

static bool valid_entry_name(const char *name)
{
	return name && *name && !strchr(name, '/') &&
	       strcmp(name, ".") != 0 && strcmp(name, "..") != 0;
}

/* ---- Sort memory ---------------------------------------------------- */

static size_t find_saved(const struct tf_ui *ui, const char *path)
{
	size_t i = 0;
	while (i < ui->saved_count && strcmp(ui->saved[i].path, path) != 0)
		i++;
	return i;
}

static void save_sort(struct tf_ui *ui)
{
	const struct tf_browser *b = &ui->center;
	if (!b->path)
		return;
	size_t i = find_saved(ui, b->path);
	if (i == ui->saved_count) {
		if (i >= sizeof ui->saved / sizeof ui->saved[0])
			return;
		snprintf(ui->saved[i].path, sizeof ui->saved[i].path, "%s",
		         b->path);
		ui->saved_count++;
	}
	ui->saved[i].sort_mode = b->sort_mode;
	ui->saved[i].sort_desc = b->sort_desc;
}

static void restore_sort(struct tf_ui *ui)
{
	struct tf_browser *b = &ui->center;
	size_t i = b->path ? find_saved(ui, b->path) : ui->saved_count;
	if (i == ui->saved_count)
		return;
	tf_browser_set_sort_dir(b, ui->saved[i].sort_mode,
	                        ui->saved[i].sort_desc);
}

/* ---- Actions list --------------------------------------------------- */

static void push_action(struct tf_ui *ui, const char *id, const char *label,
                        bool enabled, bool danger)
{
	if (ui->action_count >= TF_ACTIONS_MAX)
		return;
	ui->actions[ui->action_count++] = (struct tf_ui_action_item){
		.id = id, .label = label, .enabled = enabled, .danger = danger
	};
}

static void rebuild_actions(struct tf_ui *ui)
{
	ui->action_count = 0;
	bool has_held = ui->held[0] != '\0' || tf_clip_available();
	bool is_root = tf_is_top(ui->selected_path);
	bool in_compost = tf_trash_is_files_dir(ui->selected_dir);
	bool is_dir = ui->selected_kind == TF_ENTRY_DIRECTORY;
	bool is_file = ui->selected_kind == TF_ENTRY_FILE;
	bool is_link = ui->selected_kind == TF_ENTRY_SYMLINK;

	if (is_dir) {
		if (ui->selected_section == TF_SEC_EXPLORER) {
			struct tf_tree_node *n =
				tf_tree_at(&ui->tree,
				           ui->sec_lists[TF_SEC_EXPLORER].current);
			if (n && strcmp(n->path, ui->selected_path) == 0) {
				if (n->expanded)
					push_action(ui, "collapse-folder",
					            "Collapse", true, false);
				else
					push_action(ui, "expand-folder",
					            "Expand", true, false);
			}
		} else {
			push_action(ui, "open", "Reveal in Explorer", true,
			            false);
		}
	} else if (is_file) {
		push_action(ui, "open", "Open", true, false);
	} else if (is_link && !ui->selected_broken) {
		push_action(ui, "open", "Follow Link", true, false);
	}
	push_action(ui, "new-folder", "New Folder", true, false);
	push_action(ui, "new-file", "New File", true, false);
	if (!is_root) {
		push_action(ui, "copy", "Copy", true, false);
		push_action(ui, "cut", "Cut", true, false);
	}
	push_action(ui, "paste", "Paste", has_held, false);
	push_action(ui, "copy-path", "Copy Path", true, false);
	if (!is_root)
		push_action(ui, "rename", "Rename", true, false);
	if (is_dir)
		push_action(ui, "update", "Refresh", true, false);
	if (in_compost || *ui->last_trashed)
		push_action(ui, "undo", "Restore from Compost", true, false);
	if (!is_root)
		push_action(ui, "delete", "Move to Compost", true, true);
	if (ui->action_index >= ui->action_count)
		ui->action_index = ui->action_count ? ui->action_count - 1 : 0;
	if (ui->focus == TF_FOCUS_ACTION &&
	    (ui->action_count == 0 || !ui->actions[ui->action_index].enabled)) {
		size_t found = SIZE_MAX;
		for (size_t i = 0; i < ui->action_count; i++)
			if (ui->actions[i].enabled) {
				found = i;
				break;
			}
		if (found != SIZE_MAX)
			ui->action_index = found;
		else
			ui->focus = TF_FOCUS_CENTER;
	}
}

/* ---- History -------------------------------------------------------- */

static void history_record(struct tf_ui *ui, const char *path,
                           enum tf_entry_kind kind, bool broken)
{
	if (!path || !*path)
		return;
	size_t idx = ui->history_count;
	for (size_t i = 0; i < ui->history_count; i++) {
		if (strcmp(ui->history[i].path, path) == 0) {
			idx = i;
			break;
		}
	}
	if (idx < ui->history_count) {
		memmove(&ui->history[1], &ui->history[0],
		        idx * sizeof ui->history[0]);
	} else {
		size_t keep = ui->history_count < TF_HISTORY_MAX ?
			ui->history_count : TF_HISTORY_MAX - 1;
		memmove(&ui->history[1], &ui->history[0],
		        keep * sizeof ui->history[0]);
		if (ui->history_count < TF_HISTORY_MAX)
			ui->history_count++;
	}
	snprintf(ui->history[0].path, sizeof ui->history[0].path, "%s", path);
	ui->history[0].kind = kind;
	ui->history[0].broken_link = broken;
	ui->sec_open[TF_SEC_HISTORY] = true;
}

/* ---- Center contents & metadata ------------------------------------ */

bool tf_ui_selected_is_dir(const struct tf_ui *ui)
{
	return ui->selected_kind == TF_ENTRY_DIRECTORY;
}

const struct tf_browser_entry *tf_ui_center_chosen(const struct tf_ui *ui)
{
	return tf_browser_get(&ui->center, ui->center_list.current);
}

static void show_center_dir(struct tf_ui *ui, const char *dir,
                            const char *seek)
{
	bool same = ui->center.path && strcmp(ui->center.path, dir) == 0;
	if (!same) {
		save_sort(ui);
		tf_browser_cancel(&ui->center);
		(void)tf_browser_start(&ui->center, dir, ui->cfg->show_hidden);
		restore_sort(ui);
		memset(&ui->center_list, 0, sizeof ui->center_list);
		(void)tf_browser_step(&ui->center, FIRST_READ);
	}
	snprintf(ui->center_seek, sizeof ui->center_seek, "%s",
	         seek ? seek : "");
	ui->center_seeking = true;
	if (ui->center.complete) {
		if (*ui->center_seek) {
			size_t row = tf_browser_index(&ui->center, ui->center_seek);
			ui->center_list.current = row != SIZE_MAX ? row : 0;
		} else if (ui->center_list.current >= ui->center.visible_count) {
			ui->center_list.current = 0;
		}
		ui->center_seeking = false;
	}
}

static void load_preview_for(struct tf_ui *ui, const char *path)
{
	char parent[PATH_MAX];
	tf_parent_of(path, parent);
	const char *name = tf_is_top(path) ? "/" : tf_base_name(path);
	bool same = strcmp(ui->preview.path, path) == 0;
	if (!same) {
		memset(&ui->view, 0, sizeof ui->view);
		tf_preview_show(&ui->preview, parent, name);
		tf_preview_step(&ui->preview);
	}
	ui->preview_has_meta = stat_path(path, &ui->preview_kind,
	                                 &ui->selected_broken,
	                                 &ui->preview_size,
	                                 &ui->preview_btime,
	                                 &ui->preview_mtime,
	                                 &ui->preview_has_btime);
	if (tf_ui_preview_format(ui) == TAM_RENDER_FORMAT_RAW)
		ui->render_mode = false;
}

static void apply_selection(struct tf_ui *ui, const char *path,
                            enum tf_entry_kind kind, bool broken,
                            enum tf_left_section sec, bool record_history)
{
	if (!path || !*path)
		return;
	/* Re-stat to stay honest if disk changed under us. */
	enum tf_entry_kind disk_kind = kind;
	bool disk_broken = broken;
	if (stat_path(path, &disk_kind, &disk_broken, &ui->preview_size,
	              &ui->preview_btime, &ui->preview_mtime,
	              &ui->preview_has_btime)) {
		kind = disk_kind;
		broken = disk_broken;
		ui->preview_kind = kind;
		ui->preview_has_meta = true;
	} else {
		ui->preview_has_meta = false;
	}

	bool changed = strcmp(ui->selected_path, path) != 0 ||
	               ui->selected_kind != kind;
	if (changed || sec != TF_SEC_EXPLORER)
		ui->explorer_locked = false;
	if (path != ui->selected_path)
		snprintf(ui->selected_path, sizeof ui->selected_path, "%s", path);
	ui->selected_kind = kind;
	ui->selected_broken = broken;
	ui->selected_section = sec;
	if (kind == TF_ENTRY_DIRECTORY)
		snprintf(ui->selected_dir, sizeof ui->selected_dir, "%s", path);
	else
		tf_parent_of(path, ui->selected_dir);

	if (kind == TF_ENTRY_DIRECTORY) {
		if (changed)
			show_center_dir(ui, path, "");
		load_preview_for(ui, path);
	} else {
		load_preview_for(ui, path);
	}

	if (record_history)
		history_record(ui, path, kind, broken);
	rebuild_actions(ui);
}

static bool select_path_in_tree(struct tf_ui *ui, const char *path,
                                bool record_history)
{
	char real[PATH_MAX];
	struct stat st;
	const char *target = path;
	if (lstat(path, &st) != 0) {
		if (!realpath(path, real) || lstat(real, &st) != 0) {
			char text[PATH_MAX + 64];
			snprintf(text, sizeof text, "%s: %s", path,
			         strerror(errno));
			tf_ui_message(ui, text, true);
			return false;
		}
		target = real;
	}
	enum tf_entry_kind kind = kind_from_mode(st.st_mode);
	bool broken = false;
	if (kind == TF_ENTRY_SYMLINK) {
		struct stat tst;
		broken = stat(target, &tst) != 0;
	}
	size_t idx = tf_tree_reveal(&ui->tree, target);
	if (idx != SIZE_MAX) {
		ui->sec_open[TF_SEC_EXPLORER] = true;
		ui->sec_lists[TF_SEC_EXPLORER].current = idx;
	}
	apply_selection(ui, target, kind, broken, TF_SEC_EXPLORER,
	                record_history);
	return true;
}

/* ---- Left column queries -------------------------------------------- */

size_t tf_ui_left_count(struct tf_ui *ui, enum tf_left_section sec)
{
	switch (sec) {
	case TF_SEC_MATCHES:
		return ui->find.count;
	case TF_SEC_EXPLORER:
		return tf_tree_count(&ui->tree);
	case TF_SEC_HISTORY:
		return ui->history_count;
	default:
		return 0;
	}
}

bool tf_ui_left_info(struct tf_ui *ui, enum tf_left_section sec, size_t index,
                     const char **path, const char **label,
                     enum tf_entry_kind *kind, bool *broken)
{
	switch (sec) {
	case TF_SEC_MATCHES: {
		const struct tf_find_hit *h = tf_find_get(&ui->find, index);
		if (!h)
			return false;
		if (path)
			*path = h->path;
		if (label)
			*label = h->rel;
		if (kind)
			*kind = h->kind;
		if (broken)
			*broken = h->broken_link;
		return true;
	}
	case TF_SEC_EXPLORER: {
		struct tf_tree_node *n = tf_tree_at(&ui->tree, index);
		if (!n)
			return false;
		if (path)
			*path = n->path;
		if (label)
			*label = n->name;
		if (kind)
			*kind = n->kind;
		if (broken)
			*broken = n->broken_link;
		return true;
	}
	case TF_SEC_HISTORY: {
		if (index >= ui->history_count)
			return false;
		const struct tf_history_item *h = &ui->history[index];
		if (path)
			*path = h->path;
		if (label)
			*label = tf_base_name(h->path);
		if (kind)
			*kind = h->kind;
		if (broken)
			*broken = h->broken_link;
		return true;
	}
	default:
		return false;
	}
}

/* ---- Focus cycling (exact Req 7 order) ------------------------------ */

void tf_ui_focus_set(struct tf_ui *ui, enum tf_focus focus)
{
	ui->focus = focus;
	if (focus == TF_FOCUS_ACTION && ui->action_count > 0 &&
	    !ui->actions[ui->action_index].enabled) {
		for (size_t i = 0; i < ui->action_count; i++) {
			if (ui->actions[i].enabled) {
				ui->action_index = i;
				break;
			}
		}
	}
}

void tf_ui_focus_step(struct tf_ui *ui, int delta)
{
	/* Flat ring: Find, Regex, Matches, Explorer, History, Center,
	 * then each enabled Action[i]. */
	int stops = 6 + (int)ui->action_count;
	int cur = 0;
	switch (ui->focus) {
	case TF_FOCUS_FIND:     cur = 0; break;
	case TF_FOCUS_REGEX:    cur = 1; break;
	case TF_FOCUS_MATCHES:  cur = 2; break;
	case TF_FOCUS_EXPLORER: cur = 3; break;
	case TF_FOCUS_HISTORY:  cur = 4; break;
	case TF_FOCUS_CENTER:   cur = 5; break;
	case TF_FOCUS_ACTION:   cur = 6 + (int)ui->action_index; break;
	}
	int step = delta >= 0 ? 1 : -1;
	for (int tries = 0; tries < stops; tries++) {
		cur = (cur + step + stops) % stops;
		if (cur < 6) {
			/* Skip center/right only when window is too narrow. */
			if (cur == 5 && !ui->open[1])
				continue;
			if ((cur >= 2 && cur <= 4) && !ui->open[0])
				continue;
			ui->focus = (enum tf_focus)cur;
			return;
		}
		size_t ai = (size_t)(cur - 6);
		if (!ui->open[2])
			continue;
		if (ui->actions[ai].enabled) {
			ui->focus = TF_FOCUS_ACTION;
			ui->action_index = ai;
			return;
		}
	}
}

/* ---- Find controls (Reqs 1b, 3) ------------------------------------- */

static void restart_find(struct tf_ui *ui, bool relatch_root)
{
	if (!*ui->find_query) {
		tf_find_clear(&ui->find);
		ui->find_root[0] = '\0';
		ui->sec_lists[TF_SEC_MATCHES].current = 0;
		ui->sec_lists[TF_SEC_MATCHES].top = 0;
		return;
	}
	if (relatch_root || !*ui->find_root)
		snprintf(ui->find_root, sizeof ui->find_root, "%s",
		         ui->selected_dir);
	(void)tf_find_start(&ui->find, ui->find_root, ui->find_query,
	                    ui->find_regex, ui->cfg->show_hidden);
	ui->sec_open[TF_SEC_MATCHES] = true;
	ui->sec_lists[TF_SEC_MATCHES].current = 0;
	ui->sec_lists[TF_SEC_MATCHES].top = 0;
	(void)tf_find_step(&ui->find, 512);
}

void tf_ui_set_find(struct tf_ui *ui, const char *query)
{
	const char *q = query ? query : "";
	bool was_empty = ui->find_query[0] == '\0';
	snprintf(ui->find_query, sizeof ui->find_query, "%s", q);
	restart_find(ui, was_empty);
}

void tf_ui_toggle_regex(struct tf_ui *ui)
{
	ui->find_regex = !ui->find_regex;
	if (*ui->find_query)
		restart_find(ui, false);
}

/* ---- Left column interactions (Reqs 4, 5, 6, 8, 10) ----------------- */

void tf_ui_section_toggle(struct tf_ui *ui, enum tf_left_section sec)
{
	if ((unsigned)sec >= TF_SEC_COUNT)
		return;
	ui->sec_open[sec] = !ui->sec_open[sec];
}

void tf_ui_left_hover(struct tf_ui *ui, enum tf_left_section sec, size_t index)
{
	const char *path = NULL;
	enum tf_entry_kind kind = TF_ENTRY_OTHER;
	bool broken = false;
	if (!tf_ui_left_info(ui, sec, index, &path, NULL, &kind, &broken))
		return;
	if (ui->explorer_locked)
		return;
	ui->sec_lists[sec].current = index;
	ui->focus = (enum tf_focus)(TF_FOCUS_MATCHES + (int)sec);
	apply_selection(ui, path, kind, broken, sec, false);
}

static void left_choose(struct tf_ui *ui, enum tf_left_section sec,
                        size_t index, bool toggle_lock)
{
	const char *path = NULL;
	enum tf_entry_kind kind = TF_ENTRY_OTHER;
	bool broken = false;
	if (!tf_ui_left_info(ui, sec, index, &path, NULL, &kind, &broken))
		return;
	ui->sec_lists[sec].current = index;
	ui->focus = (enum tf_focus)(TF_FOCUS_MATCHES + (int)sec);
	bool lock = !ui->explorer_locked || strcmp(ui->selected_path, path) != 0;
	apply_selection(ui, path, kind, broken, sec, true);
	if (sec == TF_SEC_EXPLORER && toggle_lock) {
		ui->explorer_locked = lock;
		if (*ui->find_query && strcmp(ui->find_root, ui->selected_dir) != 0)
			restart_find(ui, true);
	}
}

void tf_ui_left_click(struct tf_ui *ui, enum tf_left_section sec, size_t index)
{
	left_choose(ui, sec, index, true);
}

void tf_ui_left_context(struct tf_ui *ui, enum tf_left_section sec, size_t index)
{
	left_choose(ui, sec, index, false);
}

void tf_ui_explorer_toggle(struct tf_ui *ui, size_t index)
{
	struct tf_tree_node *n = tf_tree_at(&ui->tree, index);
	if (!n || n->kind != TF_ENTRY_DIRECTORY)
		return;
	(void)tf_tree_toggle(&ui->tree, n);
	if (n->expanded && n->loading) {
		(void)tf_tree_step(&ui->tree, FIRST_READ);
	}
	rebuild_actions(ui);
}

static void move_left_selection(struct tf_ui *ui, enum tf_left_section sec,
                                const char *id)
{
	size_t count = tf_ui_left_count(ui, sec);
	if (count == 0)
		return;
	if (!tam_tui_list_action(&ui->sec_lists[sec], count, id))
		return;
	const char *path = NULL;
	enum tf_entry_kind kind = TF_ENTRY_OTHER;
	bool broken = false;
	if (tf_ui_left_info(ui, sec, ui->sec_lists[sec].current,
	                    &path, NULL, &kind, &broken))
		apply_selection(ui, path, kind, broken, sec, false);
}

static void explorer_right(struct tf_ui *ui)
{
	size_t idx = ui->sec_lists[TF_SEC_EXPLORER].current;
	struct tf_tree_node *n = tf_tree_at(&ui->tree, idx);
	if (!n)
		return;
	if (n->kind != TF_ENTRY_DIRECTORY) {
		if (ui->open[1])
			ui->focus = TF_FOCUS_CENTER;
		return;
	}
	if (!n->expanded) {
		(void)tf_tree_expand(&ui->tree, n);
		if (n->loading)
			(void)tf_tree_step(&ui->tree, FIRST_READ);
		rebuild_actions(ui);
		return;
	}
	if (n->loading)
		(void)tf_tree_step(&ui->tree, FIRST_READ);
	if (n->child_count > 0) {
		ui->explorer_locked = false;
		tf_ui_left_hover(ui, TF_SEC_EXPLORER, idx + 1);
		return;
	}
	size_t next = tf_tree_next_folder(&ui->tree, idx);
	if (next != SIZE_MAX) {
		ui->explorer_locked = false;
		tf_ui_left_hover(ui, TF_SEC_EXPLORER, next);
	}
}

static void explorer_left(struct tf_ui *ui)
{
	size_t idx = ui->sec_lists[TF_SEC_EXPLORER].current;
	struct tf_tree_node *n = tf_tree_at(&ui->tree, idx);
	if (!n)
		return;
	if (n->kind == TF_ENTRY_DIRECTORY) {
		if (n->expanded) {
			tf_tree_collapse(&ui->tree, n);
			/* Keep selection valid (still on this folder). */
			size_t cur = tf_tree_index_of(&ui->tree, n->path);
			if (cur != SIZE_MAX)
				ui->sec_lists[TF_SEC_EXPLORER].current = cur;
			rebuild_actions(ui);
			return;
		}
		size_t prev = tf_tree_prev_folder(&ui->tree, idx);
		if (prev != SIZE_MAX) {
			ui->explorer_locked = false;
			tf_ui_left_hover(ui, TF_SEC_EXPLORER, prev);
		}
		return;
	}
	if (n->parent) {
		size_t pidx = tf_tree_index_of(&ui->tree, n->parent->path);
		if (pidx != SIZE_MAX) {
			ui->explorer_locked = false;
			tf_ui_left_hover(ui, TF_SEC_EXPLORER, pidx);
		}
	}
}

/* ---- Center column interactions (Reqs 1d, 6) ------------------------ */

void tf_ui_center_hover(struct tf_ui *ui, size_t index)
{
	if (!tf_ui_selected_is_dir(ui))
		return;
	if (index < ui->center.visible_count)
		ui->center_list.current = index;
	ui->focus = TF_FOCUS_CENTER;
}

static void open_file(struct tf_ui *ui, const char *path)
{
	char why[256] = "";
	bool opened = ui->face.open(ui->face.data, path, why, sizeof why);
	tf_ui_refresh(ui);
	tf_ui_message(ui, why, !opened);
}

void tf_ui_center_click(struct tf_ui *ui, size_t index, bool again)
{
	if (!tf_ui_selected_is_dir(ui)) {
		ui->focus = TF_FOCUS_CENTER;
		return;
	}
	const struct tf_browser_entry *entry =
		tf_browser_get(&ui->center, index);
	if (!entry) {
		ui->focus = TF_FOCUS_CENTER;
		return;
	}
	char full[PATH_MAX];
	if (!join(full, ui->selected_dir, entry->name))
		return;
	ui->center_list.current = index;
	if (again && entry->kind == TF_ENTRY_FILE) {
		open_file(ui, full);
		return;
	}
	if (again && entry->kind == TF_ENTRY_SYMLINK) {
		struct stat st;
		if (stat(full, &st) == 0 && !S_ISDIR(st.st_mode)) {
			open_file(ui, full);
			return;
		}
	}
	(void)select_path_in_tree(ui, full, true);
}

void tf_ui_set_render(struct tf_ui *ui, bool rendered)
{
	if (rendered && tf_ui_preview_format(ui) == TAM_RENDER_FORMAT_RAW) {
		ui->render_mode = false;
		return;
	}
	ui->render_mode = rendered;
	ui->view.top = 0;
}

static bool has_ext(const char *path, const char *ext)
{
	size_t plen = strlen(path);
	size_t elen = strlen(ext);
	if (plen <= elen)
		return false;
	const char *p = path + plen - elen;
	for (size_t i = 0; i < elen; i++) {
		char a = p[i];
		char b = ext[i];
		if (a >= 'A' && a <= 'Z')
			a = (char)(a - 'A' + 'a');
		if (a != b)
			return false;
	}
	return true;
}

enum tam_render_format tf_ui_preview_format(const struct tf_ui *ui)
{
	if (!*ui->preview.path || ui->selected_kind != TF_ENTRY_FILE ||
	    ui->preview.len == 0)
		return TAM_RENDER_FORMAT_RAW;
	if (has_ext(ui->preview.path, ".md") ||
	    has_ext(ui->preview.path, ".markdown") ||
	    has_ext(ui->preview.path, ".mdown"))
		return TAM_RENDER_FORMAT_MARKDOWN;
	if (has_ext(ui->preview.path, ".html") ||
	    has_ext(ui->preview.path, ".htm"))
		return TAM_RENDER_FORMAT_HTML;
	if (has_ext(ui->preview.path, ".mmd") ||
	    has_ext(ui->preview.path, ".mermaid"))
		return TAM_RENDER_FORMAT_MERMAID;
	return TAM_RENDER_FORMAT_RAW;
}

/* ---- Refresh & step ------------------------------------------------- */

static void refresh_all(struct tf_ui *ui)
{
	char sel[PATH_MAX], dir[PATH_MAX];
	snprintf(sel, sizeof sel, "%s", ui->selected_path);
	struct stat st;
	while (!tf_is_top(sel) && lstat(sel, &st) != 0) {
		tf_parent_of(sel, dir);
		snprintf(sel, sizeof sel, "%s", dir);
	}
	if (strcmp(sel, ui->selected_path) != 0)
		ui->explorer_locked = false;
	tf_tree_refresh(&ui->tree);
	size_t idx = tf_tree_reveal(&ui->tree, sel);
	if (idx != SIZE_MAX)
		ui->sec_lists[TF_SEC_EXPLORER].current = idx;

	enum tf_entry_kind kind = TF_ENTRY_DIRECTORY;
	bool broken = false;
	(void)stat_path(sel, &kind, &broken, &ui->preview_size,
	                &ui->preview_btime, &ui->preview_mtime,
	                &ui->preview_has_btime);
	snprintf(ui->selected_path, sizeof ui->selected_path, "%s", sel);
	ui->selected_kind = kind;
	ui->selected_broken = broken;
	if (kind == TF_ENTRY_DIRECTORY)
		snprintf(ui->selected_dir, sizeof ui->selected_dir, "%s", sel);
	else
		tf_parent_of(sel, ui->selected_dir);

	if (kind == TF_ENTRY_DIRECTORY) {
		save_sort(ui);
		tf_browser_cancel(&ui->center);
		(void)tf_browser_start(&ui->center, sel, ui->cfg->show_hidden);
		restore_sort(ui);
		(void)tf_browser_step(&ui->center, FIRST_READ);
		if (ui->center_list.current >= ui->center.visible_count)
			ui->center_list.current = 0;
		ui->center_seeking = !ui->center.complete;
	}
	const tam_tui_view_t saved_view = ui->view;
	char prev_path[PATH_MAX];
	snprintf(prev_path, sizeof prev_path, "%s", ui->preview.path);
	tf_preview_close(&ui->preview);
	load_preview_for(ui, sel);
	if (*prev_path && strcmp(ui->preview.path, prev_path) == 0)
		ui->view = saved_view;
	if (*ui->find_query && ui->find.complete)
		restart_find(ui, false);
	rebuild_actions(ui);
}

void tf_ui_refresh(struct tf_ui *ui)
{
	refresh_all(ui);
}

bool tf_ui_loading(const struct tf_ui *ui)
{
	return tf_tree_loading(&ui->tree) || ui->find.loading ||
	       (ui->center.path && !ui->center.complete) ||
	       ui->preview.loading;
}

void tf_ui_step(struct tf_ui *ui)
{
	if (tf_tree_loading(&ui->tree))
		(void)tf_tree_step(&ui->tree, 256);
	if (ui->find.loading)
		(void)tf_find_step(&ui->find, 256);
	if (ui->center.path && !ui->center.complete) {
		(void)tf_browser_step(&ui->center, 256);
		if (ui->center.complete && ui->center_seeking) {
			if (*ui->center_seek) {
				size_t row = tf_browser_index(&ui->center,
				                              ui->center_seek);
				ui->center_list.current = row != SIZE_MAX ? row : 0;
			}
			ui->center_seeking = false;
		}
	}
	if (ui->preview.loading)
		tf_preview_step(&ui->preview);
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
	ui->open[0] = ui->open[1] = ui->open[2] = true;
	ui->sec_open[TF_SEC_MATCHES] = true;
	ui->sec_open[TF_SEC_EXPLORER] = true;
	ui->sec_open[TF_SEC_HISTORY] = true;
	ui->focus = TF_FOCUS_EXPLORER;
	tf_find_init(&ui->find);
	(void)tf_tree_init(&ui->tree, cfg->show_hidden);
	(void)tf_tree_expand(&ui->tree, ui->tree.root);
	(void)tf_tree_step(&ui->tree, FIRST_READ);

	if (!select_path_in_tree(ui, startup_dir, false)) {
		char cwd[PATH_MAX];
		const char *fallback =
			(getcwd(cwd, sizeof cwd) && *cwd == '/') ? cwd : "/";
		(void)select_path_in_tree(ui, fallback, false);
	}
}

static void clear_paste_queue(struct tf_ui *ui)
{
	free(ui->paste_queue);
	ui->paste_queue = NULL;
	ui->paste_queue_count = 0;
	ui->paste_queue_pos = 0;
	ui->paste_queue_cut = false;
	ui->paste_queue_dest[0] = '\0';
}

static void clear_cut_done(struct tf_ui *ui)
{
	if (ui->cut_done_paths) {
		for (size_t i = 0; i < ui->cut_done_count; i++)
			free(ui->cut_done_paths[i]);
		free(ui->cut_done_paths);
		ui->cut_done_paths = NULL;
	}
	ui->cut_done_count = 0;
}

static void record_cut_done(struct tf_ui *ui, const char *path)
{
	char **next = realloc(ui->cut_done_paths, (ui->cut_done_count + 1) * sizeof(*next));
	if (!next)
		return;
	ui->cut_done_paths = next;
	ui->cut_done_paths[ui->cut_done_count] = strdup(path);
	if (ui->cut_done_paths[ui->cut_done_count])
		ui->cut_done_count++;
}

static void finish_paste_queue_cuts(struct tf_ui *ui)
{
	if (ui->cut_done_count > 0) {
		tf_clip_notify_cut_done((const char *const *)ui->cut_done_paths,
		                        ui->cut_done_count);
		tf_clip_clear_cut(ui->cut_done_paths, ui->cut_done_count);
		clear_cut_done(ui);
	}
}

void tf_ui_close(struct tf_ui *ui)
{
	struct tf_result result;
	tf_job_stop(&ui->job, &result);
	clear_paste_queue(ui);
	clear_cut_done(ui);
	tf_tree_free(&ui->tree);
	tf_find_free(&ui->find);
	tf_browser_cancel(&ui->center);
	tf_preview_close(&ui->preview);
}

/* ---- File operations ------------------------------------------------ */

static bool busy(struct tf_ui *ui)
{
	if (ui->job.pid <= 0)
		return false;
	tf_ui_message(ui, "Wait for the copy or move to finish, or stop it",
	              false);
	return true;
}

static bool subject(struct tf_ui *ui, char path[PATH_MAX])
{
	if (!*ui->selected_path) {
		tf_ui_message(ui, "No entry selected", false);
		return false;
	}
	snprintf(path, PATH_MAX, "%s", ui->selected_path);
	return true;
}

static void hold(struct tf_ui *ui, bool cut)
{
	char path[PATH_MAX], text[NAME_MAX + 64];
	if (!subject(ui, path))
		return;
	if (tf_is_top(path)) {
		tf_ui_message(ui, "Cannot copy or cut /", true);
		return;
	}
	snprintf(ui->held, sizeof ui->held, "%s", path);
	ui->held_cut = cut;
	if (tf_clip_publish_file(cut ? TF_CLIP_CUT : TF_CLIP_COPY, path))
		ui->held[0] = 0;
	rebuild_actions(ui);
	snprintf(text, sizeof text, "%s %.255s; Ctrl+V pastes it",
	         cut ? "Cut" : "Copied", tf_base_name(path));
	tf_ui_message(ui, text, false);
}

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
		tf_parent_of(probe, probe);
	}
	return sa.st_dev == sb.st_dev;
}

static void finish_op(struct tf_ui *ui, const struct tf_op *op,
                      const struct tf_result *result);

static void show_result(struct tf_ui *ui, const char *path)
{
	refresh_all(ui);
	(void)select_path_in_tree(ui, path, false);
}

static void rename_now(struct tf_ui *ui, const struct tf_op *op)
{
	struct tf_result result;
	char text[NAME_MAX + 128];
	tf_op_run(op, NULL, &result);
	if (result.status != TF_DONE) {
		snprintf(text, sizeof text, "Not renamed: %s: %s",
		         tf_base_name(op->from), strerror(result.error));
		refresh_all(ui);
		tf_ui_message(ui, text, true);
		return;
	}
	if (strcmp(ui->held, op->from) == 0)
		snprintf(ui->held, sizeof ui->held, "%s", op->to);
	show_result(ui, op->to);
	snprintf(text, sizeof text, "Renamed to %.255s", tf_base_name(op->to));
	tf_ui_message(ui, text, false);
}

static void start_job(struct tf_ui *ui, const struct tf_op *op)
{
	char a[PATH_MAX], b[PATH_MAX];
	tf_parent_of(op->from, a);
	tf_parent_of(op->to, b);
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

static void paste_next_queued(struct tf_ui *ui)
{
	while (ui->paste_queue_pos < ui->paste_queue_count) {
		const char *src = ui->paste_queue[ui->paste_queue_pos++];
		struct tf_op op = { .move = ui->paste_queue_cut };
		snprintf(op.from, sizeof op.from, "%s", src);
		if (!join(op.to, ui->paste_queue_dest, tf_base_name(src))) {
			tf_ui_message(ui, "That path is too long", true);
			continue;
		}
		if (strcmp(op.from, op.to) == 0) {
			if (ui->paste_queue_count == 1)
				tf_ui_message(ui, "It is already in that folder", false);
			continue;
		}
		begin(ui, &op);
		if (busy(ui) || ui->ask == TF_ASK_REPLACE)
			return;
	}
	finish_paste_queue_cuts(ui);
	clear_paste_queue(ui);
}

static void paste(struct tf_ui *ui, const char *into)
{
	if (busy(ui))
		return;
	clear_paste_queue(ui);
	clear_cut_done(ui);

	const char *dest = *into ? into : ui->selected_dir;
	if (!*ui->held && tf_clip_available()) {
		char (*clip_paths)[PATH_MAX] = calloc(TF_CLIP_MAX_PATHS, sizeof(*clip_paths));
		enum tf_clip_op clip_op = TF_CLIP_NONE;
		size_t clip_count = 0;
		if (!clip_paths) {
			tf_ui_message(ui, "Cannot allocate paste queue", true);
			return;
		}
		if (tf_clip_read_files(&clip_op, clip_paths, TF_CLIP_MAX_PATHS, &clip_count)) {
			ui->paste_queue = clip_paths;
			ui->paste_queue_count = clip_count;
			ui->paste_queue_cut = clip_op == TF_CLIP_CUT;
			snprintf(ui->paste_queue_dest, sizeof ui->paste_queue_dest, "%s", dest);
			paste_next_queued(ui);
			return;
		}
		free(clip_paths);
		if (clip_op == TF_CLIP_INVALID) {
			tf_ui_message(ui, "Invalid or oversized clipboard file list", true);
			return;
		}
	}

	if (!*ui->held) {
		tf_ui_message(ui, "Nothing to paste; copy or cut first", false);
		return;
	}
	struct tf_op op = { .move = ui->held_cut };
	snprintf(op.from, sizeof op.from, "%s", ui->held);
	if (!join(op.to, dest, tf_base_name(ui->held))) {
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
	if (tf_is_top(ui->renaming)) {
		tf_ui_message(ui, "Cannot rename /", true);
		return;
	}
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
	if (!valid_entry_name(name)) {
		tf_ui_message(ui, "A name cannot be empty, . or .., or hold /",
		              true);
		return;
	}
	tf_parent_of(ui->renaming, parent);
	snprintf(op.from, sizeof op.from, "%s", ui->renaming);
	if (!join(op.to, parent, name)) {
		tf_ui_message(ui, "That path is too long", true);
		return;
	}
	begin(ui, &op);
}

static void start_new_entry(struct tf_ui *ui, bool folder)
{
	if (busy(ui))
		return;
	const char *label = folder ? "New Folder" : "New File";
	if (ui->face.prompt(ui->face.data, label, "Create", "") == 0)
		ui->prompt = folder ? TF_PROMPT_NEW_FOLDER : TF_PROMPT_NEW_FILE;
}

static void finish_new_entry(struct tf_ui *ui, const char *name, bool folder)
{
	char target[PATH_MAX], text[NAME_MAX + 128];
	if (!valid_entry_name(name)) {
		tf_ui_message(ui, "A name cannot be empty, . or .., or hold /",
		              true);
		return;
	}
	if (!join(target, ui->selected_dir, name)) {
		tf_ui_message(ui, "That path is too long", true);
		return;
	}
	int rc;
	if (folder) {
		rc = mkdir(target, 0777);
	} else {
		int fd = open(target, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666);
		rc = fd < 0 ? -1 : 0;
		if (fd >= 0)
			close(fd);
	}
	if (rc != 0) {
		snprintf(text, sizeof text, "Cannot create %.255s: %s", name,
		         strerror(errno));
		tf_ui_message(ui, text, true);
		return;
	}
	show_result(ui, target);
	snprintf(text, sizeof text, "Created %s %.255s",
	         folder ? "folder" : "file", name);
	tf_ui_message(ui, text, false);
}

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
		if (result->status == TF_DONE && strcmp(ui->held, op->from) == 0)
			ui->held[0] = '\0';
		refresh_all(ui);
		tf_ui_message(ui, text, error);
		return;
	}
	if (op->kind == TF_OP_RESTORE) {
		switch (result->status) {
		case TF_DONE: {
			char into[PATH_MAX];
			tf_parent_of(op->to, into);
			snprintf(text, sizeof text, "Restored %.255s to %.255s",
			         name, into);
			if (strcmp(ui->last_trashed, tf_base_name(op->from)) == 0)
				ui->last_trashed[0] = '\0';
			break;
		}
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
			refresh_all(ui);
		tf_ui_message(ui, text, error);
		return;
	}
	switch (result->status) {
	case TF_DONE: {
		char into[PATH_MAX];
		tf_parent_of(op->to, into);
		snprintf(text, sizeof text, "%s %.255s into %.255s",
		         op->move ? "Moved" : "Copied", name,
		         tf_base_name(into));
		break;
	}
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
		         "Copied, but the original %s is kept: %s",
		         result->what, why);
		break;
	}
	if (op->move && result->status == TF_DONE) {
		if (strcmp(ui->held, op->from) == 0)
			ui->held[0] = '\0';
		if (ui->paste_queue_count > 0 && ui->paste_queue_cut) {
			record_cut_done(ui, op->from);
		}
	}
	if (result->status == TF_DONE)
		show_result(ui, op->to);
	else
		refresh_all(ui);
	tf_ui_message(ui, text, error);
	if (ui->paste_queue_count > 0 && result->status != TF_CANCELLED)
		paste_next_queued(ui);
	else if (ui->paste_queue_count > 0 && result->status == TF_CANCELLED) {
		finish_paste_queue_cuts(ui);
		clear_paste_queue(ui);
	}
}

static void trash_selected(struct tf_ui *ui)
{
	if (busy(ui))
		return;
	char path[PATH_MAX], why[NAME_MAX + 128];
	if (!subject(ui, path))
		return;
	if (tf_is_top(path)) {
		tf_ui_message(ui, "Cannot move / to Compost", true);
		return;
	}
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
	if (tf_trash_is_files_dir(ui->selected_dir) &&
	    !tf_trash_is_files_dir(ui->selected_path))
		trash_name = tf_base_name(ui->selected_path);
	else if (*ui->last_trashed)
		trash_name = ui->last_trashed;
	else {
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
	(void)select_path_in_tree(ui, files, true);
}

int tf_ui_job_fd(const struct tf_ui *ui)
{
	return ui->job.pid > 0 ? ui->job.fd : -1;
}

void tf_ui_job_step(struct tf_ui *ui)
{
	struct tf_result result;
	if (ui->job.pid > 0 && tf_job_read(&ui->job, &result))
		finish_op(ui, &ui->job.op, &result);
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
	if (!yes) {
		if (ask == TF_ASK_REPLACE && ui->paste_queue_count > 0)
			paste_next_queued(ui);
		return;
	}
	if (ask == TF_ASK_REPLACE) {
		ui->pending.replace = true;
		begin(ui, &ui->pending);
		if (ui->paste_queue_count && !busy(ui) && ui->ask == TF_ASK_NOTHING)
			paste_next_queued(ui);
	} else if (ask == TF_ASK_STOP) {
		tf_job_cancel(&ui->job);
	} else if (ask == TF_ASK_QUIT) {
		ui->running = false;
	}
}

static void activate_selected(struct tf_ui *ui)
{
	if (ui->selected_kind == TF_ENTRY_FILE) {
		open_file(ui, ui->selected_path);
	} else if (ui->selected_kind == TF_ENTRY_SYMLINK) {
		char real[PATH_MAX];
		struct stat st;
		if (!realpath(ui->selected_path, real) || stat(real, &st) != 0) {
			tf_ui_message(ui, "Broken symlink", true);
			return;
		}
		if (S_ISDIR(st.st_mode))
			(void)select_path_in_tree(ui, real, true);
		else
			open_file(ui, real);
	} else if (ui->selected_kind == TF_ENTRY_DIRECTORY) {
		(void)select_path_in_tree(ui, ui->selected_path, true);
	}
}

void tf_ui_panel_action(struct tf_ui *ui, size_t index)
{
	if (index >= ui->action_count || !ui->actions[index].enabled)
		return;
	if (strcmp(ui->actions[index].id, "open") == 0)
		activate_selected(ui);
	else
		tf_ui_action_run(ui, ui->actions[index].id);
}

static void open_selected(struct tf_ui *ui)
{
	if (ui->focus == TF_FOCUS_MATCHES || ui->focus == TF_FOCUS_HISTORY) {
		enum tf_left_section sec =
			ui->focus == TF_FOCUS_MATCHES ? TF_SEC_MATCHES : TF_SEC_HISTORY;
		tf_ui_left_click(ui, sec, ui->sec_lists[sec].current);
		if (ui->selected_kind == TF_ENTRY_FILE)
			return;
		(void)select_path_in_tree(ui, ui->selected_path, false);
		return;
	}
	if (ui->focus == TF_FOCUS_EXPLORER) {
		tf_ui_left_click(ui, TF_SEC_EXPLORER,
		                 ui->sec_lists[TF_SEC_EXPLORER].current);
		return;
	}
	if (ui->focus == TF_FOCUS_CENTER && tf_ui_selected_is_dir(ui)) {
		tf_ui_center_click(ui, ui->center_list.current, true);
		return;
	}
	activate_selected(ui);
}

static void apply_sort(struct tf_ui *ui, enum tf_sort_mode mode,
                       bool toggle, bool reverse_only)
{
	if (!tf_ui_selected_is_dir(ui))
		return;
	struct tf_browser *b = &ui->center;
	const struct tf_browser_entry *entry = tf_ui_center_chosen(ui);
	char name[NAME_MAX + 1] = "";
	if (entry)
		snprintf(name, sizeof name, "%s", entry->name);
	if (reverse_only)
		tf_browser_set_sort_dir(b, b->sort_mode, !b->sort_desc);
	else if (toggle)
		tf_browser_toggle_sort(b, mode);
	else
		tf_browser_set_sort(b, mode);
	save_sort(ui);
	if (*name) {
		size_t row = tf_browser_index(b, name);
		if (row != SIZE_MAX)
			ui->center_list.current = row;
	}
}

static void copy_path(struct tf_ui *ui)
{
	if (!*ui->selected_path)
		return;
	if (ui->face.copy_text && ui->face.copy_text(ui->face.data, ui->selected_path)) {
		tf_ui_message(ui, "Copied path", false);
	} else {
		char text[PATH_MAX + 16];
		snprintf(text, sizeof text, "Path: %s", ui->selected_path);
		tf_ui_message(ui, text, false);
	}
}

void tf_ui_action_run(struct tf_ui *ui, const char *id)
{
	const tam_tui_event_t ev = { .type = TAM_TUI_EVENT_ACTION, .action = id };
	tf_ui_event(ui, &ev);
}

static void act(struct tf_ui *ui, const tam_tui_event_t *ev)
{
	const char *id = ev->action;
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
	} else if (strcmp(id, "new-folder") == 0) {
		start_new_entry(ui, true);
	} else if (strcmp(id, "new-file") == 0) {
		start_new_entry(ui, false);
	} else if (strcmp(id, "delete") == 0) {
		trash_selected(ui);
	} else if (strcmp(id, "undo") == 0) {
		restore_compost(ui);
	} else if (strcmp(id, "open-compost") == 0) {
		open_compost(ui);
	} else if (strcmp(id, "copy-path") == 0) {
		copy_path(ui);
	} else if (strcmp(id, "stop-job") == 0) {
		if (ui->job.pid > 0)
			ask_to(ui, TF_ASK_STOP, "Stop the copy or move?");
		else
			tf_ui_message(ui, "Nothing is being copied or moved",
			              false);
	} else if (strcmp(id, "open") == 0) {
		if (ui->focus == TF_FOCUS_REGEX)
			tf_ui_toggle_regex(ui);
		else if (ui->focus == TF_FOCUS_ACTION &&
		         ui->action_index < ui->action_count)
			tf_ui_panel_action(ui, ui->action_index);
		else
			open_selected(ui);
	} else if (strcmp(id, "expand-folder") == 0) {
		struct tf_tree_node *n =
			tf_tree_at(&ui->tree, ui->sec_lists[TF_SEC_EXPLORER].current);
		if (n && n->kind == TF_ENTRY_DIRECTORY) {
			(void)tf_tree_expand(&ui->tree, n);
			if (n->loading)
				(void)tf_tree_step(&ui->tree, FIRST_READ);
			rebuild_actions(ui);
		}
	} else if (strcmp(id, "collapse-folder") == 0) {
		struct tf_tree_node *n =
			tf_tree_at(&ui->tree, ui->sec_lists[TF_SEC_EXPLORER].current);
		if (n && n->kind == TF_ENTRY_DIRECTORY) {
			tf_tree_collapse(&ui->tree, n);
			rebuild_actions(ui);
		}
	} else if (strcmp(id, "parent") == 0) {
		char parent[PATH_MAX];
		tf_parent_of(ui->selected_path, parent);
		(void)select_path_in_tree(ui, parent, true);
	} else if (strcmp(id, "left") == 0) {
		if (ui->focus == TF_FOCUS_EXPLORER) {
			explorer_left(ui);
		} else if (ui->focus == TF_FOCUS_CENTER) {
			ui->focus = (enum tf_focus)(TF_FOCUS_MATCHES +
			                            (int)ui->selected_section);
		} else if (ui->focus == TF_FOCUS_ACTION) {
			ui->focus = TF_FOCUS_CENTER;
		}
	} else if (strcmp(id, "right") == 0) {
		if (ui->focus == TF_FOCUS_EXPLORER) {
			explorer_right(ui);
		} else if (ui->focus == TF_FOCUS_MATCHES ||
		           ui->focus == TF_FOCUS_HISTORY) {
			if (ui->open[1])
				ui->focus = TF_FOCUS_CENTER;
		} else if (ui->focus == TF_FOCUS_CENTER) {
			if (ui->open[2] && ui->action_count > 0)
				ui->focus = TF_FOCUS_ACTION;
		}
	} else if (strcmp(id, "next-pane") == 0) {
		tf_ui_focus_step(ui, 1);
	} else if (strcmp(id, "previous-pane") == 0) {
		tf_ui_focus_step(ui, -1);
	} else if (strcmp(id, "find") == 0) {
		ui->focus = TF_FOCUS_FIND;
	} else if (strcmp(id, "toggle-regex") == 0) {
		tf_ui_toggle_regex(ui);
	} else if (strcmp(id, "toggle-render") == 0) {
		tf_ui_set_render(ui, !ui->render_mode);
	} else if (strcmp(id, "path") == 0) {
		if (ui->face.prompt(ui->face.data, "Path", "Open", NULL) == 0)
			ui->prompt = TF_PROMPT_PATH;
	} else if (strcmp(id, "home") == 0) {
		const char *home = getenv("HOME");
		(void)select_path_in_tree(ui, home && *home ? home : "/", true);
	} else if (strcmp(id, "back") == 0) {
		if (ui->history_count > 1)
			tf_ui_left_click(ui, TF_SEC_HISTORY, 1);
		else
			tf_ui_message(ui, "No earlier item", false);
	} else if (strcmp(id, "sort") == 0) {
		enum tf_sort_mode next = (enum tf_sort_mode)
			((ui->center.sort_mode + 1) % TF_SORT_COUNT);
		apply_sort(ui, next, false, false);
	} else if (strcmp(id, "sort-name") == 0) {
		apply_sort(ui, TF_SORT_NAME, true, false);
	} else if (strcmp(id, "sort-size") == 0) {
		apply_sort(ui, TF_SORT_SIZE, true, false);
	} else if (strcmp(id, "sort-created") == 0) {
		apply_sort(ui, TF_SORT_CREATED, true, false);
	} else if (strcmp(id, "sort-updated") == 0) {
		apply_sort(ui, TF_SORT_MTIME, true, false);
	} else if (strcmp(id, "sort-reverse") == 0) {
		apply_sort(ui, ui->center.sort_mode, false, true);
	} else if (strcmp(id, "update") == 0) {
		refresh_all(ui);
		tf_ui_message(ui, "Refreshed", false);
	} else if (strcmp(id, "clear-screen") == 0) {
		ui->face.redraw(ui->face.data);
	} else if (strcmp(id, "cancel") == 0) {
		if (ui->job.pid > 0)
			ask_to(ui, TF_ASK_STOP, "Stop the copy or move?");
		else if (ui->focus == TF_FOCUS_FIND && *ui->find_query)
			tf_ui_set_find(ui, "");
		else
			tf_ui_message(ui, "", false);
	} else if (ui->focus == TF_FOCUS_MATCHES) {
		move_left_selection(ui, TF_SEC_MATCHES, id);
	} else if (ui->focus == TF_FOCUS_EXPLORER) {
		move_left_selection(ui, TF_SEC_EXPLORER, id);
	} else if (ui->focus == TF_FOCUS_HISTORY) {
		move_left_selection(ui, TF_SEC_HISTORY, id);
	} else if (ui->focus == TF_FOCUS_CENTER) {
		if (tf_ui_selected_is_dir(ui))
			(void)tam_tui_list_action(&ui->center_list,
			                          ui->center.visible_count, id);
		else
			(void)tam_tui_view_action(&ui->view,
			                          tf_preview_count(&ui->preview), id);
	} else if (ui->focus == TF_FOCUS_ACTION && ui->action_count > 0) {
		int dir = strcmp(id, "up") == 0 ? -1 :
		          strcmp(id, "down") == 0 ? 1 : 0;
		if (dir != 0) {
			for (size_t tries = 0; tries < ui->action_count; tries++) {
				ui->action_index =
					(ui->action_index + ui->action_count + (size_t)dir) %
					ui->action_count;
				if (ui->actions[ui->action_index].enabled)
					break;
			}
		}
	}
}

void tf_ui_event(struct tf_ui *ui, const tam_tui_event_t *ev)
{
	switch (ev->type) {
	case TAM_TUI_EVENT_ACTION:
		act(ui, ev);
		break;
	case TAM_TUI_EVENT_SUBMIT:
		if (ui->prompt == TF_PROMPT_PATH && ev->len > 0)
			(void)select_path_in_tree(ui, ev->text, true);
		else if (ui->prompt == TF_PROMPT_RENAME)
			finish_rename(ui, ev->text ? ev->text : "");
		else if (ui->prompt == TF_PROMPT_NEW_FOLDER)
			finish_new_entry(ui, ev->text ? ev->text : "", true);
		else if (ui->prompt == TF_PROMPT_NEW_FILE)
			finish_new_entry(ui, ev->text ? ev->text : "", false);
		ui->prompt = TF_PROMPT_NONE;
		break;
	case TAM_TUI_EVENT_ANSWER:
		answer(ui, ev->yes);
		break;
	case TAM_TUI_EVENT_CANCEL:
		if (ui->ask == TF_ASK_REPLACE) {
			finish_paste_queue_cuts(ui);
			clear_paste_queue(ui);
		}
		ui->prompt = TF_PROMPT_NONE;
		ui->ask = TF_ASK_NOTHING;
		ui->paste_into[0] = '\0';
		break;
	default:
		break;
	}
}

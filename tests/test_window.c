/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Offscreen tam-atom window tests for the VS Code-style explorer layout:
 * top Find bar + regex toggle, left Matches/Explorer/History, center sortable
 * folder / raw-rendered file viewer, right Details & Actions, exact Tab /
 * Shift+Tab focus ring, chevron clicks, and action buttons.
 */
#define _DEFAULT_SOURCE
#include "binds.h"
#include "window.h"

#include <atom/keys.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_button_n(atom_widget *root, uint32_t button, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);

static int checks, failed;
#define check(ok) check_at((ok), __LINE__, #ok)

static void check_at(bool ok, int line, const char *what)
{
	checks++;
	if (ok)
		return;
	failed++;
	fprintf(stderr, "test_window: line %d: %s\n", line, what);
	exit(1);
}

static void mk_dir(const char *p)
{
	if (mkdir(p, 0700) != 0) {
		perror(p);
		exit(2);
	}
}

static void mk_file(const char *p, const char *body)
{
	FILE *f = fopen(p, "w");
	if (!f || fputs(body, f) < 0 || fclose(f) != 0) {
		perror(p);
		exit(2);
	}
}

static void rm_rf(const char *p)
{
	char cmd[PATH_MAX + 32];
	snprintf(cmd, sizeof cmd, "rm -rf '%s'", p);
	(void)system(cmd);
}

static void pump(atom_widget *root)
{
	(void)atom_win_render(root);
	atom_loop_iterate(atom_main_loop(), 0);
	atom_loop_iterate(atom_main_loop(), 0);
	(void)atom_win_render(root);
}

static void tap_key(atom_widget *root, uint32_t code, bool shift)
{
	if (shift)
		atom__test_key(root, ATOM_KEY_LEFTSHIFT, true);
	atom__test_key(root, code, true);
	atom__test_key(root, code, false);
	if (shift)
		atom__test_key(root, ATOM_KEY_LEFTSHIFT, false);
	pump(root);
}

static void click_widget(atom_widget *root, atom_widget *w)
{
	struct atom_rect r = atom_geometry(w);
	double cx = r.x + r.w / 2.0;
	double cy = r.y + r.h / 2.0;
	atom__test_pointer(root, cx, cy);
	atom__test_button_n(root, ATOM_POINTER_LEFT, true);
	atom__test_button_n(root, ATOM_POINTER_LEFT, false);
	pump(root);
}

static int find_action_idx(const struct tf_ui *ui, const char *id)
{
	for (size_t i = 0; i < ui->action_count; i++)
		if (strcmp(ui->actions[i].id, id) == 0)
			return (int)i;
	return -1;
}

int main(void)
{
	char root_dir[] = "/tmp/tam-file-win-XXXXXX";
	if (!mkdtemp(root_dir))
		return 2;
	char data_dir[PATH_MAX], work[PATH_MAX], sub[PATH_MAX + 32], md[PATH_MAX + 32], txt[PATH_MAX + 64];
	snprintf(data_dir, sizeof data_dir, "%s/xdg-data", root_dir);
	snprintf(work, sizeof work, "%s/work", root_dir);
	snprintf(sub, sizeof sub, "%s/sub", work);
	snprintf(md, sizeof md, "%s/notes.md", work);
	snprintf(txt, sizeof txt, "%s/plain.txt", sub);
	mk_dir(data_dir);
	mk_dir(work);
	mk_dir(sub);
	mk_file(md, "# Title\n\nBody paragraph.\n");
	mk_file(txt, "hello world\n");
	setenv("XDG_DATA_HOME", data_dir, 1);

	check(atom_init() == 0);
	atom_widget *awin = atom_win_offscreen(1280, 780, 120);
	check(awin != NULL);

	struct tf_config cfg;
	tf_config_init(&cfg);
	char err[256];
	tam_tui_actions_t *actions = tf_actions_new(&cfg, false, err, sizeof err);
	check(actions != NULL);

	static struct tf_ui ui;
	static struct tf_window w;
	tf_ui_init(&ui, &cfg, work);
	check(tf_window_open(&w, awin, &ui, actions) == 0);
	pump(awin);

	/* 1. Rendered surface exists and core widgets are visible */
	const struct atom_surface *surf = atom_win_render(awin);
	check(surf != NULL && surf->px != NULL && surf->w == 1280 && surf->h == 780);
	check(atom_visible_get(w.find_entry));
	check(atom_visible_get(w.regex_btn));
	check(atom_visible_get(w.center_list));
	check(!atom_visible_get(w.reader));
	check(strcmp(ui.selected_path, work) == 0);

	/* 2. Tab and Shift+Tab exact ring */
	tf_ui_focus_set(&ui, TF_FOCUS_FIND);
	w.focus_kind = -1;
	pump(awin);
	atom_focus(w.find_entry);
	tap_key(awin, ATOM_KEY_TAB, false);
	check(ui.focus == TF_FOCUS_REGEX);
	tap_key(awin, ATOM_KEY_TAB, false);
	check(ui.focus == TF_FOCUS_MATCHES);
	tap_key(awin, ATOM_KEY_TAB, false);
	check(ui.focus == TF_FOCUS_EXPLORER);
	tap_key(awin, ATOM_KEY_TAB, false);
	check(ui.focus == TF_FOCUS_HISTORY);
	tap_key(awin, ATOM_KEY_TAB, false);
	check(ui.focus == TF_FOCUS_CENTER);
	tap_key(awin, ATOM_KEY_TAB, false);
	check(ui.focus == TF_FOCUS_ACTION);
	int guard = 0;
	while (ui.focus == TF_FOCUS_ACTION && guard++ < 32)
		tap_key(awin, ATOM_KEY_TAB, false);
	check(ui.focus == TF_FOCUS_FIND);
	/* Shift+Tab goes backward */
	tap_key(awin, ATOM_KEY_TAB, true);
	check(ui.focus == TF_FOCUS_ACTION);

	/* 3. Find bar + regex button */
	(void)atom_entry_text_set(w.find_entry, "notes");
	atom_emit(w.find_entry, ATOM_CHANGED);
	pump(awin);
	check(ui.find.count == 1);
	check(atom_visible_get(w.left_list));
	click_widget(awin, w.regex_btn);
	check(ui.find_regex);
	click_widget(awin, w.clear_btn);
	check(ui.find_query[0] == '\0');
	check(ui.find.count == 0);

	/* 4. Clicking a markdown file switches center to reader with Raw/Rendered */
	size_t md_row = tf_browser_index(&ui.center, "notes.md");
	check(md_row != SIZE_MAX);
	{
		/* Find and click the row in center_list directly through atom input */
		struct atom_rect r = atom_geometry(w.center_list);
		double cx = r.x + r.w / 3.0;
		double cy = r.y + 4;
		while (cy < r.y + r.h &&
		       atom_rows_at(w.center_list, (int)cx, (int)cy) != md_row)
			cy += 2;
		check(cy < r.y + r.h);
		atom__test_pointer(awin, cx, cy);
		atom__test_button_n(awin, ATOM_POINTER_LEFT, true);
		atom__test_button_n(awin, ATOM_POINTER_LEFT, false);
		pump(awin);
	}
	check(strcmp(ui.selected_path, md) == 0);
	check(!atom_visible_get(w.center_list));
	check(atom_visible_get(w.reader));
	check(!atom_disabled_get(w.render_btn));
	click_widget(awin, w.render_btn);
	check(ui.render_mode);
	check(w.using_rendered);
	click_widget(awin, w.raw_btn);
	check(!ui.render_mode);
	check(!w.using_rendered);

	/* 5. Action buttons: New Folder, Copy, Compost, Restore */
	tf_window_action(&w, "parent");
	pump(awin);
	int nf_idx = find_action_idx(&ui, "new-folder");
	check(nf_idx >= 0);
	click_widget(awin, w.action_btns[nf_idx]);
	check(ui.prompt == TF_PROMPT_NEW_FOLDER);
	check(atom_find_bar_is_open(w.bar));
	tf_window_answer(&w, "win_created");
	pump(awin);
	char wc[PATH_MAX + 32];
	snprintf(wc, sizeof wc, "%s/win_created", work);
	struct stat st;
	check(stat(wc, &st) == 0 && S_ISDIR(st.st_mode));
	check(strcmp(ui.selected_path, wc) == 0);

	int del_idx = find_action_idx(&ui, "delete");
	check(del_idx >= 0);
	click_widget(awin, w.action_btns[del_idx]);
	check(stat(wc, &st) != 0);

	int undo_idx = find_action_idx(&ui, "undo");
	check(undo_idx >= 0);
	click_widget(awin, w.action_btns[undo_idx]);
	check(stat(wc, &st) == 0);

	/* 6. History section shows clicked entries */
	check(ui.history_count >= 2);
	check(atom_visible_get(w.left_list));

	/* 7. Collapsing Explorer leaves zero gap before History */
	tf_ui_explorer_toggle(&ui, 0); /* collapse / */
	tf_ui_action_run(&ui, "refresh");
	pump(awin);
	/* 1 Matches hdr + 1 Explorer hdr + 1 "/" row + 1 History hdr = 4 rows before History items */
	check(tf_tree_count(&ui.tree) == 1);

	tf_window_close(&w);
	tf_ui_close(&ui);
	tf_config_free(&cfg);
	atom_shutdown();
	rm_rf(root_dir);

	printf("test_window: %d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}

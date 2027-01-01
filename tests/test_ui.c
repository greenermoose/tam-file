/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Core UI and terminal-screen tests for the VS Code-style collapsible explorer.
 */
#define _DEFAULT_SOURCE
#include "binds.h"
#include "screen.h"
#include "words.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROWS 32
#define COLS 130

static struct tf_ui ui;
static struct tf_screen screen;
static struct tf_config cfg;
static tam_tui_actions_t *actions;
static tam_tui_t *tui;
static char root[] = "/tmp/tam-file-ui-XXXXXX";
static char data_dir[PATH_MAX];
static char opened_path[PATH_MAX];
static int open_count;

static int checks, failed;
#define check(ok) check_at((ok), __LINE__, #ok)

static void row_text(int row, char *out, size_t cap)
{
	size_t len = 0;
	out[0] = '\0';
	for (int col = 0; col < COLS; col++) {
		tam_tui_cell_t cell;
		if (!tam_tui_cell(tui, row, col, &cell))
			break;
		len += (size_t)snprintf(out + len, cap - len, "%s", cell.text);
		if (len >= cap)
			break;
	}
}

static void check_at(bool ok, int line, const char *what)
{
	checks++;
	if (ok)
		return;
	failed++;
	fprintf(stderr, "test_ui: line %d: %s\n", line, what);
	for (int r = 0; tui && r < ROWS; r++) {
		char text[COLS * 4 + 1];
		row_text(r, text, sizeof text);
		fprintf(stderr, "|%s|\n", text);
	}
	exit(1);
}

static bool screen_has(const char *needle)
{
	char line[COLS * 4 + 1];
	for (int r = 0; r < ROWS; r++) {
		row_text(r, line, sizeof line);
		if (strstr(line, needle))
			return true;
	}
	return false;
}

static void settle(void)
{
	while (tf_ui_loading(&ui))
		tf_ui_step(&ui);
	check(tf_screen_draw(&screen) == 0);
}

static bool stub_open(void *data, const char *path, char *why, size_t cap)
{
	(void)data;
	(void)cap;
	why[0] = '\0';
	snprintf(opened_path, sizeof opened_path, "%s", path);
	open_count++;
	return true;
}

static int stub_prompt_rc;
static const char *stub_prompt_reply;
static int stub_prompt(void *data, const char *label, const char *submit,
                       const char *initial)
{
	(void)data;
	(void)label;
	(void)submit;
	(void)initial;
	return stub_prompt_rc;
}

static int stub_confirm(void *data, const char *question)
{
	(void)data;
	(void)question;
	return 0;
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

static bool has_action(const char *id)
{
	for (size_t i = 0; i < ui.action_count; i++)
		if (strcmp(ui.actions[i].id, id) == 0)
			return true;
	return false;
}

static void rm_rf(const char *p)
{
	char cmd[PATH_MAX + 32];
	snprintf(cmd, sizeof cmd, "rm -rf '%s'", p);
	(void)system(cmd);
}

static void submit_prompt(const char *text)
{
	const tam_tui_event_t ev = {
		.type = TAM_TUI_EVENT_SUBMIT, .text = text, .len = strlen(text)
	};
	tf_ui_event(&ui, &ev);
	settle();
}

int main(void)
{
	if (!mkdtemp(root))
		return 2;
	snprintf(data_dir, sizeof data_dir, "%s/xdg-data", root);
	mk_dir(data_dir);
	setenv("XDG_DATA_HOME", data_dir, 1);

	char work[PATH_MAX], alpha[PATH_MAX + 32], beta[PATH_MAX + 32], empty[PATH_MAX + 32];
	char md[PATH_MAX + 32], cfile[PATH_MAX + 64], broken[PATH_MAX + 32];
	snprintf(work, sizeof work, "%s/work", root);
	snprintf(alpha, sizeof alpha, "%s/alpha", work);
	snprintf(beta, sizeof beta, "%s/beta", work);
	snprintf(empty, sizeof empty, "%s/empty", work);
	snprintf(md, sizeof md, "%s/README.md", work);
	snprintf(cfile, sizeof cfile, "%s/main.c", alpha);
	snprintf(broken, sizeof broken, "%s/deadlink", work);

	mk_dir(work);
	mk_dir(alpha);
	mk_dir(beta);
	mk_dir(empty);
	mk_file(md, "# Hello\n\nSome **bold** text.\n");
	mk_file(cfile, "int main(void) { return 0; }\n");
	check(symlink("/nonexistent/target", broken) == 0);

	tf_config_init(&cfg);
	char err[256];
	actions = tf_actions_new(&cfg, false, err, sizeof err);
	check(actions != NULL);
	const tam_tui_options_t opt = {
		.rows = ROWS, .cols = COLS, .colors = TAM_TUI_COLORS_256,
		.chars = TAM_TUI_CHARS_ASCII
	};
	tui = tam_tui_open(&opt);
	check(tui != NULL);

	tf_ui_init(&ui, &cfg, work);
	tf_screen_open(&screen, &ui, tui, actions);
	ui.face.open = stub_open;
	ui.face.prompt = stub_prompt;
	ui.face.confirm = stub_confirm;
	(void)stub_prompt_reply;
	settle();

	/* 1. Startup rooted at / with startup_dir revealed and selected */
	check(strcmp(tf_tree_at(&ui.tree, 0)->path, "/") == 0);
	check(strcmp(ui.selected_path, work) == 0);
	check(tf_ui_selected_is_dir(&ui));
	check(screen_has("Regexp Off"));
	check(screen_has("Matches"));
	check(screen_has("Explorer"));
	check(screen_has("History"));
	check(screen_has("Actions"));
	check(screen_has("alpha"));
	check(screen_has("README.md"));

	/* 2. Exact Tab / Shift+Tab focus ring (Req 7) */
	tf_ui_focus_set(&ui, TF_FOCUS_FIND);
	tf_ui_focus_step(&ui, 1); check(ui.focus == TF_FOCUS_REGEX);
	tf_ui_focus_step(&ui, 1); check(ui.focus == TF_FOCUS_MATCHES);
	tf_ui_focus_step(&ui, 1); check(ui.focus == TF_FOCUS_EXPLORER);
	tf_ui_focus_step(&ui, 1); check(ui.focus == TF_FOCUS_HISTORY);
	tf_ui_focus_step(&ui, 1); check(ui.focus == TF_FOCUS_CENTER);
	tf_ui_focus_step(&ui, 1); check(ui.focus == TF_FOCUS_ACTION);
	size_t seen_actions = 0;
	while (ui.focus == TF_FOCUS_ACTION) {
		seen_actions++;
		tf_ui_focus_step(&ui, 1);
	}
	check(seen_actions >= 4);
	check(ui.focus == TF_FOCUS_FIND);
	tf_ui_focus_step(&ui, -1);
	check(ui.focus == TF_FOCUS_ACTION);

	/* 3. Explorer Right/Left arrow rules (Req 8) */
	size_t widx = tf_tree_index_of(&ui.tree, work);
	check(widx != SIZE_MAX);
	ui.focus = TF_FOCUS_EXPLORER;
	ui.sec_lists[TF_SEC_EXPLORER].current = widx;
	tf_ui_explorer_toggle(&ui, widx); /* ensure known collapsed first */
	if (tf_tree_at(&ui.tree, widx)->expanded)
		tf_ui_explorer_toggle(&ui, widx);
	check(!tf_tree_at(&ui.tree, widx)->expanded);
	/* Right expands collapsed folder */
	tf_ui_action_run(&ui, "right");
	settle();
	check(tf_tree_at(&ui.tree, widx)->expanded);
	check(strcmp(ui.selected_path, work) == 0);
	/* Right on expanded non-empty descends to first child (alpha) */
	tf_ui_action_run(&ui, "right");
	settle();
	check(strcmp(ui.selected_path, alpha) == 0);
	/* Left collapses if expanded, else moves to previous folder (work) */
	tf_ui_action_run(&ui, "left");
	settle();
	check(strcmp(ui.selected_path, work) == 0);

	/* Expand empty folder, then Right jumps to next folder (wait: order alpha, beta, empty) */
	size_t bidx = tf_tree_index_of(&ui.tree, beta);
	check(bidx != SIZE_MAX);
	tf_ui_left_hover(&ui, TF_SEC_EXPLORER, bidx);
	tf_ui_action_run(&ui, "right"); /* expand beta */
	settle();
	check(tf_tree_at(&ui.tree, bidx)->expanded);
	tf_ui_action_run(&ui, "right"); /* empty -> next folder (empty) */
	settle();
	check(strcmp(ui.selected_path, empty) == 0);

	/* 4. Hover does NOT add to History; click/Enter DOES (Req 5, 10) */
	size_t hist_before = ui.history_count;
	size_t aidx = tf_tree_index_of(&ui.tree, alpha);
	tf_ui_left_hover(&ui, TF_SEC_EXPLORER, aidx);
	check(ui.history_count == hist_before);
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, aidx);
	check(ui.history_count == hist_before + 1);
	check(strcmp(ui.history[0].path, alpha) == 0);
	/* Clicking same item again deduplicates */
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, aidx);
	check(ui.history_count == hist_before + 1);

	/* 5. Find & regex rooted at selected_dir (Reqs 1b, 3) */
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, widx);
	tf_ui_set_find(&ui, "main");
	settle();
	check(strcmp(ui.find_root, work) == 0);
	check(ui.find.count == 1);
	check(strcmp(tf_find_get(&ui.find, 0)->path, cfile) == 0);
	check(ui.explorer_locked);
	tf_ui_left_hover(&ui, TF_SEC_EXPLORER, bidx);
	check(strcmp(ui.selected_path, work) == 0);
	tf_ui_left_hover(&ui, TF_SEC_MATCHES, 0);
	check(strcmp(ui.selected_path, work) == 0);
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, bidx);
	settle();
	check(ui.explorer_locked && strcmp(ui.find_root, beta) == 0 && ui.find.count == 0);
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, bidx);
	check(!ui.explorer_locked);
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, widx);
	settle();
	check(strcmp(ui.find_root, work) == 0 && ui.find.count == 1);
	/* Regex toggle */
	tf_ui_toggle_regex(&ui);
	tf_ui_set_find(&ui, "\\.(md|c)$");
	settle();
	check(ui.find_regex);
	check(ui.find.count == 2);
	/* Invalid regex safe */
	tf_ui_set_find(&ui, "[bad");
	settle();
	check(ui.find.error[0] != '\0');
	check(ui.find.count == 0);
	tf_ui_toggle_regex(&ui);
	tf_ui_set_find(&ui, "");
	settle();

	tf_screen_event(&screen, &(tam_tui_event_t){ .type = TAM_TUI_EVENT_ACTION,
	                                        .action = "guidance" });
	settle();
	check(screen_has("POSIX extended regular expressions"));
	tf_screen_event(&screen, &(tam_tui_event_t){ .type = TAM_TUI_EVENT_ACTION,
	                                        .action = "cancel" });
	settle();
	check(screen_has("Regexp Off"));

	/* 6. Center column: hover = focus, single-click = select, double-click file = open */
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, widx);
	settle();
	size_t md_row = tf_browser_index(&ui.center, "README.md");
	check(md_row != SIZE_MAX);
	tf_ui_center_hover(&ui, md_row);
	check(strcmp(ui.selected_path, work) == 0); /* hover did NOT hijack left */
	tf_ui_center_click(&ui, md_row, false);
	settle();
	check(strcmp(ui.selected_path, md) == 0);
	check(strcmp(ui.history[0].path, md) == 0);
	size_t file_index = tf_tree_index_of(&ui.tree, md);
	check(file_index != SIZE_MAX);
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, file_index);
	tf_ui_set_find(&ui, "README");
	settle();
	check(strcmp(ui.find_root, work) == 0 && ui.find.count == 1);
	tf_ui_set_find(&ui, "");
	open_count = 0;
	tf_ui_panel_action(&ui, 0);
	check(open_count == 1 && strcmp(opened_path, md) == 0);
	tf_ui_focus_set(&ui, TF_FOCUS_ACTION);
	ui.action_index = 0;
	tf_ui_action_run(&ui, "open");
	check(open_count == 2);
	check(tf_ui_preview_format(&ui) == TAM_RENDER_FORMAT_MARKDOWN);
	/* Raw / Rendered toggle */
	tf_ui_set_render(&ui, true);
	settle();
	check(ui.render_mode);
	check(screen_has("Hello"));
	tf_ui_set_render(&ui, false);
	settle();
	check(!ui.render_mode);
	/* Double click opens file via tam-open */
	widx = tf_tree_index_of(&ui.tree, work);
	check(widx != SIZE_MAX);
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, widx);
	settle();
	md_row = tf_browser_index(&ui.center, "README.md");
	open_count = 0;
	tf_ui_center_click(&ui, md_row, true);
	check(open_count == 1 && strcmp(opened_path, md) == 0);

	/* 7. Context-sensitive Actions: folder vs file vs broken link */
	widx = tf_tree_index_of(&ui.tree, work);
	check(widx != SIZE_MAX);
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, widx);
	check(has_action("new-folder"));
	check(has_action("new-file"));
	check(has_action("copy"));
	check(has_action("delete"));
	size_t dead_row = tf_browser_index(&ui.center, "deadlink");
	check(dead_row != SIZE_MAX);
	tf_ui_center_click(&ui, dead_row, false);
	check(!has_action("open")); /* broken link cannot be followed */
	check(has_action("delete"));

	/* 8. New Folder & New File + validation */
	widx = tf_tree_index_of(&ui.tree, work);
	check(widx != SIZE_MAX);
	tf_ui_left_click(&ui, TF_SEC_EXPLORER, widx);
	tf_ui_action_run(&ui, "new-folder");
	check(ui.prompt == TF_PROMPT_NEW_FOLDER);
	submit_prompt("created_dir");
	struct stat st;
	char created_dir[PATH_MAX + 32], created_file[PATH_MAX + 64];
	snprintf(created_dir, sizeof created_dir, "%s/created_dir", work);
	check(stat(created_dir, &st) == 0 && S_ISDIR(st.st_mode));
	check(strcmp(ui.selected_path, created_dir) == 0);

	tf_ui_action_run(&ui, "new-file");
	check(ui.prompt == TF_PROMPT_NEW_FILE);
	submit_prompt("hello.txt");
	snprintf(created_file, sizeof created_file, "%s/hello.txt", created_dir);
	check(stat(created_file, &st) == 0 && S_ISREG(st.st_mode));
	check(strcmp(ui.selected_path, created_file) == 0);

	/* Reject duplicate and invalid name */
	tf_ui_action_run(&ui, "new-file");
	submit_prompt("hello.txt");
	check(ui.error);
	tf_ui_action_run(&ui, "new-folder");
	submit_prompt("bad/name");
	check(ui.error);

	/* 9. Move to Compost & Restore */
	tf_ui_action_run(&ui, "delete");
	settle();
	check(stat(created_file, &st) != 0);
	tf_ui_action_run(&ui, "undo");
	settle();
	check(stat(created_file, &st) == 0);

	tf_screen_close(&screen);
	tf_ui_close(&ui);
	tam_tui_close(tui);
	tam_tui_actions_free(actions);
	tf_config_free(&cfg);
	rm_rf(root);

	printf("test_ui: %d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}

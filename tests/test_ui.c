/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static void check(bool ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "test_ui: %s\n", what);
		exit(1);
	}
}

static void scan(struct tf_browser *browser)
{
	while (!browser->complete)
		check(tf_browser_step(browser, 2), "browser scan step");
	check(!browser->failed, "browser scan succeeds");
}

static tam_key_event_t key(const char *name)
{
	tam_key_event_t ev;
	memset(&ev, 0, sizeof ev);
	check(tam_key_name_parse(name, &ev), "key name parses");
	return ev;
}

int main(void)
{
	char dir[] = "/tmp/tam-file-ui-XXXXXX";
	check(mkdtemp(dir) != NULL, "create ui fixture");
	char alpha[PATH_MAX];
	char bravo[PATH_MAX];
	check(snprintf(alpha, sizeof alpha, "%s/alpha", dir) <
	      (int)sizeof alpha, "alpha path fits");
	check(snprintf(bravo, sizeof bravo, "%s/bravo", dir) <
	      (int)sizeof bravo, "bravo path fits");
	check(mkdir(alpha, 0700) == 0, "create alpha directory");
	check(mkdir(bravo, 0700) == 0, "create bravo directory");

	struct tf_config cfg;
	tf_config_init(&cfg);
	struct tf_ui ui;
	memset(&ui, 0, sizeof ui);
	ui.cfg = &cfg;
	ui.running = true;
	ui.active = 1;
	check(tf_browser_start(&ui.current_browser, dir, false) == 0,
	      "start current browser");
	check(tf_browser_start(&ui.parent_browser, "/tmp", false) == 0,
	      "start parent browser");
	scan(&ui.current_browser);
	scan(&ui.parent_browser);
	snprintf(ui.history[0], sizeof ui.history[0], "%s", dir);
	ui.history_count = 1;
	ui.history_index = 0;

	tam_key_event_t ev = key("j");
	tf_ui_key(&ui, &ev);
	check(ui.cursor[1] == 1, "j moves the cursor down");
	ev = key("k");
	tf_ui_key(&ui, &ev);
	check(ui.cursor[1] == 0, "k moves the cursor up");
	ev = key("g");
	tf_ui_key(&ui, &ev);
	check(ui.g_pending, "first g starts gg");
	tf_ui_key(&ui, &ev);
	check(!ui.g_pending && ui.cursor[1] == 0, "gg moves to first entry");
	ev = key("G");
	tf_ui_key(&ui, &ev);
	check(ui.cursor[1] == (int)ui.current_browser.visible_count - 1,
	      "G moves to last entry");

	ui.cursor[1] = 0;
	ev = key("l");
	tf_ui_key(&ui, &ev);
	tf_ui_step(&ui);
	check(strcmp(ui.current_browser.path, alpha) == 0,
	      "l enters the highlighted directory");
	check(ui.history_count == 2, "directory entry is recorded");
	ev = key("-");
	tf_ui_key(&ui, &ev);
	tf_ui_step(&ui);
	check(strcmp(ui.current_browser.path, dir) == 0,
	      "- returns to the previous directory");

	ev = key("h");
	tf_ui_key(&ui, &ev);
	tf_ui_step(&ui);
	check(strcmp(ui.current_browser.path, "/tmp") == 0,
	      "h moves to the parent directory");
	ev = key("-");
	tf_ui_key(&ui, &ev);
	tf_ui_step(&ui);
	check(strcmp(ui.current_browser.path, dir) == 0,
	      "- returns after parent navigation");

	ev = key("/");
	tf_ui_key(&ui, &ev);
	check(ui.finding, "/ starts incremental find");
	ev = key("b");
	tf_ui_key(&ui, &ev);
	check(ui.cursor[1] == 1, "find moves to the matching bravo entry");
	ev = key("Enter");
	tf_ui_key(&ui, &ev);
	check(!ui.finding, "Enter accepts find");

	ev = key("Ctrl+P");
	tf_ui_key(&ui, &ev);
	check(ui.entering_path, "Ctrl+P starts path entry");
	snprintf(ui.path_prompt, sizeof ui.path_prompt, "%s", bravo);
	ev = key("Enter");
	tf_ui_key(&ui, &ev);
	tf_ui_step(&ui);
	check(!ui.entering_path &&
	      strcmp(ui.current_browser.path, bravo) == 0,
	      "Enter navigates to the typed path");

	check(setenv("HOME", dir, 1) == 0, "set HOME fixture");
	ev = key("~");
	tf_ui_key(&ui, &ev);
	tf_ui_step(&ui);
	check(strcmp(ui.current_browser.path, dir) == 0,
	      "~ navigates home");

	tf_browser_cancel(&ui.current_browser);
	tf_browser_cancel(&ui.parent_browser);
	check(rmdir(bravo) == 0, "remove bravo directory");
	check(rmdir(alpha) == 0, "remove alpha directory");
	check(rmdir(dir) == 0, "remove ui fixture");
	tf_config_free(&cfg);
	puts("test_ui: ok");
	return 0;
}

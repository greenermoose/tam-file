/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The same keys and clicks go to the text and to the window, each with a tree
 * of its own and nothing else shared: terminal bytes into a screen drawn in
 * memory, and key codes and pointer positions into a window drawn in memory.
 * After each step both must stand at the same place and say the same, and at
 * the end both trees must hold the same files. Then what only a window has.
 */
#include "binds.h"
#include "screen.h"
#include "window.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam_time.h>
#include <unistd.h>

/* tam-atom's hooks for tests: input as the compositor would send it. */
void atom__test_pointer(atom_widget *root, double x, double y);
void atom__test_button_n(atom_widget *root, uint32_t button, bool pressed);
void atom__test_key(atom_widget *root, uint32_t code, bool pressed);
void atom__test_axis(atom_widget *root, uint32_t axis, double value, int32_t v120);

#define ROWS 40
#define COLS 150
#define LEFT 0
#define CENTER 1
#define RIGHT 2

static int checks, failed;
static const char *step = "";
#define check(ok) check_at((ok), __LINE__, #ok)

static void check_at(bool ok, int line, const char *what)
{
	checks++;
	if (ok)
		return;
	failed++;
	fprintf(stderr, "test_window: line %d, after %s: %s\n", line, step, what);
}

static char top[] = "/tmp/tam-file-win-XXXXXX";

/* One face with its tree. */
struct side {
	const char *name;
	char root[128], data[128], bin[128];
	struct tf_config cfg;
	struct tf_ui ui;
	tam_tui_actions_t *actions;
};
static struct side text = { .name = "text" }, wind = { .name = "wind" };
static struct tf_screen screen;
static tam_tui_t *tui;
static struct tf_window win;

/* Both look these up while they work. */
static void enter(const struct side *s)
{
	char path[PATH_MAX * 2];
	snprintf(path, sizeof path, "%s:/usr/local/bin:/usr/bin:/bin", s->bin);
	if (setenv("XDG_DATA_HOME", s->data, 1) != 0 ||
	    setenv("HOME", s->root, 1) != 0 || setenv("PATH", path, 1) != 0)
		exit(2);
}

/* ---- The text ------------------------------------------------------- */

static void text_settle(void)
{
	while (tf_ui_loading(&text.ui))
		tf_ui_step(&text.ui);
	check(tf_screen_draw(&screen) == 0);
}

static void text_deliver(const tam_tui_event_t *ev)
{
	tf_ui_event(&text.ui, ev);
	if (text.ui.running)
		text_settle();
}

static void text_bytes(const char *in)
{
	size_t n = strlen(in), off = 0;
	tam_tui_event_t ev;
	enter(&text);
	while (off < n) {
		int took = tam_tui_feed(tui, in + off, n - off);
		if (took <= 0)
			exit(2);
		off += (size_t)took;
		while (tam_tui_next(tui, &ev) == 1)
			text_deliver(&ev);
	}
	while (tam_tui_waiting(tui) && tam_tui_timeout(tui, &ev) == 1)
		text_deliver(&ev);
}

/* Whether a list's row on the screen starts with a name. */
static bool text_starts(int row, int col, const char *name)
{
	size_t n = 0;
	tam_tui_cell_t cell;
	while (name[n] && tam_tui_cell(tui, row, col++, &cell)) {
		size_t len = strlen(cell.text);
		if (len == 0 || strncmp(name + n, cell.text, len) != 0)
			return false;
		n += len;
	}
	return !name[n];
}

/* The screen row of a list's row, with the pointer put over it. */
static int text_row(int column, const char *name, int *col)
{
	int lines[2] = { COLS, COLS }, n = 0;
	tam_tui_cell_t cell;
	for (int c = 0; c < COLS && n < 2; c++)
		if (tam_tui_cell(tui, 1, c, &cell) &&
		    strcmp(cell.text, "\342\224\202") == 0)
			lines[n++] = c;
	*col = (column == 0 ? 0 : lines[column - 1] + 1) + 3;
	for (int row = 1; row < ROWS - 1; row++) {
		char seq[64];
		if (!text_starts(row, *col - 1, name))
			continue;
		snprintf(seq, sizeof seq, "\033[<35;%d;%dM", *col + 1, row + 1);
		text_bytes(seq);
		const struct tf_browser_entry *e = tf_ui_chosen(&text.ui, column);
		if (text.ui.active == column && e && strcmp(e->name, name) == 0)
			return row;
	}
	return -1;
}

static void text_mouse(int button, int column, const char *name)
{
	int col, row = text_row(column, name, &col);
	char seq[96];
	if (row < 0) {
		check_at(false, __LINE__, name);
		return;
	}
	if (button < 0)
		return;
	snprintf(seq, sizeof seq, "\033[<%d;%d;%dM\033[<%d;%d;%dm", button,
	         col + 1, row + 1, button, col + 1, row + 1);
	text_bytes(seq);
}

/* ---- The window ------------------------------------------------------ */

static void wind_settle(void)
{
	for (int i = 0; i < 2000; i++) {
		atom_win_render(win.win);
		int did = tam_loop_iterate(atom_main_loop(), 0);
		if (did <= 0 && i > 3 && !tf_ui_loading(&wind.ui))
			return;
	}
}

static void wind_code(uint32_t code, unsigned mods)
{
	static const uint32_t held[3] = { 42, 29, 56 }; /* Shift, Ctrl, Alt */
	enter(&wind);
	for (int i = 0; i < 3; i++)
		if (mods & (1u << i))
			atom__test_key(win.win, held[i], true);
	atom__test_key(win.win, code, true);
	atom__test_key(win.win, code, false);
	for (int i = 0; i < 3; i++)
		if (mods & (1u << i))
			atom__test_key(win.win, held[i], false);
	wind_settle();
}

static size_t wind_index(int column, const char *name)
{
	const struct tf_browser *b = &wind.ui.browsers[column];
	for (size_t i = 0; i < b->visible_count; i++)
		if (strcmp(tf_browser_get(b, i)->name, name) == 0)
			return i;
	return SIZE_MAX;
}

/* Put the pointer over a row. */
static bool wind_over(int column, size_t index)
{
	struct atom_rect g = atom_geometry(win.lists[column]);
	enter(&wind);
	for (int y = g.y; index != SIZE_MAX && y < g.y + g.h; y++)
		if (atom_rows_at(win.lists[column], g.x + 20, y) == index) {
			atom__test_pointer(win.win, g.x + 20, y + 6);
			wind_settle();
			return true;
		}
	return false;
}

static void wind_button(uint32_t button)
{
	atom__test_button_n(win.win, button, true);
	atom__test_button_n(win.win, button, false);
	wind_settle();
}

static void wind_mouse(int button, int column, const char *name)
{
	if (!wind_over(column, wind_index(column, name))) {
		check_at(false, __LINE__, name);
		return;
	}
	if (button >= 0)
		wind_button(button == 0 ? ATOM_POINTER_LEFT : ATOM_POINTER_RIGHT);
}

/* ---- Both ------------------------------------------------------------ */

static const char *entry_name(const struct tf_ui *ui, int column)
{
	const struct tf_browser_entry *e = tf_ui_chosen(ui, column);
	const char *name = e ? e->name : "";
	/* The folder that holds a tree is all that the two have apart. */
	return strcmp(name, text.name) == 0 || strcmp(name, wind.name) == 0 ?
		"(side)" : name;
}

/* Everything a person can tell about where it stands, without the root. */
static void describe(const struct side *s, char *out, size_t cap)
{
	const struct tf_ui *ui = &s->ui;
	size_t len = 0;
	char all[8 * PATH_MAX];
	snprintf(all, sizeof all,
	         "at %s; left %s; center %s; column %d; locks %d%d; sort %d%d; "
	         "find '%s'; shows '%s'; asks %d%d; job %d; holds '%s' %d; "
	         "says '%s' %d; running %d",
	         ui->folder, entry_name(ui, LEFT), entry_name(ui, CENTER),
	         ui->active, ui->locked[LEFT], ui->locked[CENTER],
	         ui->browsers[CENTER].sort_mode, ui->browsers[CENTER].sort_desc,
	         ui->browsers[CENTER].filter, ui->preview.path, ui->prompt,
	         ui->ask, ui->job.pid > 0, ui->held, ui->held_cut, ui->message,
	         ui->error, ui->running);
	for (const char *p = all; *p && len + 1 < cap;) {
		/* The folder that holds the tree, which only the name tells apart. */
		size_t n = strlen(s->root) - strlen("/tree");
		if (strncmp(p, s->root, n) == 0) {
			out[len++] = '~';
			p += n;
		} else {
			out[len++] = *p++;
		}
	}
	out[len] = '\0';
}

static void agree_at(int line)
{
	static char a[8 * PATH_MAX], b[8 * PATH_MAX];
	/* A job ends in its own time; finish_jobs compares after it. */
	if (text.ui.job.pid > 0 || wind.ui.job.pid > 0)
		return;
	describe(&text, a, sizeof a);
	describe(&wind, b, sizeof b);
	checks++;
	if (strcmp(a, b) == 0)
		return;
	failed++;
	fprintf(stderr, "test_window: line %d, after %s:\n  text:   %s\n"
	        "  window: %s\n", line, step, a, b);
}

static const struct {
	const char *name, *bytes;
	uint32_t code;
	unsigned mods;
} keys[] = {
	{ "Enter", "\r", 28, 0 }, { "Escape", "\033", 1, 0 },
	{ "Tab", "\t", 15, 0 }, { "Shift+Tab", "\033[Z", 15, 1 },
	{ "Up", "\033[A", 103, 0 }, { "Down", "\033[B", 108, 0 },
	{ "Left", "\033[D", 105, 0 }, { "Right", "\033[C", 106, 0 },
	{ "Home", "\033[H", 102, 0 }, { "End", "\033[F", 107, 0 },
	{ "Delete", "\033[3~", 111, 0 }, { "F2", "\033OQ", 60, 0 },
	{ "Ctrl+C", "\003", 46, 2 }, { "Ctrl+X", "\030", 45, 2 },
	{ "Ctrl+V", "\026", 47, 2 }, { "Ctrl+Z", "\032", 44, 2 },
	{ "Ctrl+F", "\006", 33, 2 }, { "Ctrl+O", "\017", 24, 2 },
	{ "Ctrl+E", "\005", 18, 2 }, { "Ctrl+U", "\025", 22, 2 },
	{ "Alt+p", "\033p", 25, 4 }, { "Backspace", "\177", 14, 0 },
};

static void key_at(const char *name, int line)
{
	step = name;
	for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++)
		if (strcmp(keys[i].name, name) == 0) {
			text_bytes(keys[i].bytes);
			wind_code(keys[i].code, keys[i].mods);
			agree_at(line);
			return;
		}
	check_at(false, line, "no such key");
}
#define key(name) key_at((name), __LINE__)

static void wind_type(const char *s)
{
	static const char order[] =
		"\0\0001234567890-=\0\0qwertyuiop[]\0\0asdfghjkl;'`\0\\zxcvbnm,./";
	for (; *s; s++) {
		bool shift = *s >= 'A' && *s <= 'Z';
		char c = shift ? (char)(*s + 32) : *s;
		if (c == '~') {
			c = '`';
			shift = true;
		}
		const char *at = c == ' ' ? NULL : memchr(order, c, sizeof order - 1);
		wind_code(at ? (uint32_t)(at - order) : 57, shift);
	}
}

/* Characters, one by one: actions, or text for a line that is open. */
static void type_at(const char *s, int line)
{
	step = s;
	text_bytes(s);
	wind_type(s);
	agree_at(line);
}
#define type(s) type_at((s), __LINE__)

static void mouse_at(int button, int column, const char *name, int line)
{
	step = name;
	text_mouse(button, column, name);
	wind_mouse(button, column, name);
	agree_at(line);
}
#define hover(column, name) mouse_at(-1, (column), (name), __LINE__)
#define click(column, name) mouse_at(0, (column), (name), __LINE__)
#define menu(column, name) mouse_at(2, (column), (name), __LINE__)

/* A press starts a double click for the next one, unless time goes by. */
static void click_apart(int column, const char *name, int line)
{
	const struct timespec more = { .tv_nsec = 420 * 1000 * 1000 };
	nanosleep(&more, NULL);
	mouse_at(0, column, name, line);
}

static void visit_at(const char *rel, int line)
{
	char path[PATH_MAX * 2];
	step = rel;
	text_bytes("\033p");
	snprintf(path, sizeof path, "%s/%s", text.root, rel);
	text_bytes(path);
	text_bytes("\r");
	wind_code(25, 4);
	snprintf(path, sizeof path, "%s/%s", wind.root, rel);
	wind_type(path);
	wind_code(28, 0);
	agree_at(line);
}
#define visit(rel) visit_at((rel), __LINE__)

/* A question: the window's starts on Cancel, with the other button next. */
static void answer_at(bool yes, int line)
{
	step = yes ? "yes" : "no";
	text_bytes(yes ? "y" : "n");
	if (yes)
		wind_code(15, 0);
	wind_code(28, 0);
	agree_at(line);
}
#define answer(yes) answer_at((yes), __LINE__)

static void finish_jobs_at(int line)
{
	int64_t until = tam_monotonic_ms() + 10000;
	step = "a job";
	enter(&text);
	while (text.ui.job.pid > 0)
		tf_ui_job_step(&text.ui);
	text_settle();
	enter(&wind);
	while (wind.ui.job.pid > 0 && tam_monotonic_ms() < until)
		(void)tam_loop_iterate(atom_main_loop(), 100);
	wind_settle();
	agree_at(line);
}
#define finish_jobs() finish_jobs_at(__LINE__)

static bool there(const struct side *s, const char *rel)
{
	char path[PATH_MAX * 2];
	struct stat st;
	snprintf(path, sizeof path, "%s/%s", s->root, rel);
	return lstat(path, &st) == 0;
}
#define both_there(rel) (there(&text, rel) && there(&wind, rel))
#define neither_there(rel) (!there(&text, rel) && !there(&wind, rel))

static void run(const char *command)
{
	if (system(command) != 0) {
		fprintf(stderr, "test_window: cannot run %s\n", command);
		exit(2);
	}
}

/* Do something to both trees from outside. */
static void both(const char *command)
{
	char all[PATH_MAX * 3];
	const struct side *sides[] = { &text, &wind };
	for (int i = 0; i < 2; i++) {
		snprintf(all, sizeof all, "cd '%s' && %s", sides[i]->root, command);
		run(all);
	}
}

/* The files are the same, those in Compost too. */
static void same_trees_at(int line)
{
	char all[PATH_MAX * 5];
	snprintf(all, sizeof all, "diff -r --no-dereference -x '*.trashinfo' "
	         "'%s' '%s' >&2 && diff -r -x '*.trashinfo' '%s' '%s' >&2",
	         text.root, wind.root, text.data, wind.data);
	check_at(system(all) == 0, line, "the trees are the same");
}
#define same_trees() same_trees_at(__LINE__)

static void prepare(struct side *s)
{
	char all[PATH_MAX * 8];
	snprintf(s->root, sizeof s->root, "%s/%s/tree", top, s->name);
	snprintf(s->data, sizeof s->data, "%s/%s-data", top, s->name);
	snprintf(s->bin, sizeof s->bin, "%s/%s-bin", top, s->name);
	snprintf(all, sizeof all,
	         "mkdir -p '%s' '%s' '%s' && cd '%s' && mkdir -p alpha/inner bravo "
	         "charlie work/from/sub work/to garden && "
	         "for i in 1 2 3 4 5 6 7 8 9; do echo $i > alpha/file$i; done && "
	         "seq 1 400 > notes.md && printf 12345 > report.pdf && "
	         "echo one > work/from/one && seq 1 3 > work/from/two && "
	         "echo other > work/to/two && echo green > garden/leaf && "
	         "echo small > garden/twig && ln -s charlie to-folder && "
	         "ln -s notes.md to-file && ln -s nowhere to-nothing && "
	         "echo x > .hidden && touch -d '2026-12-01 10:00' notes.md && "
	         "touch -d '2026-12-02 10:00' report.pdf && "
	         "printf '#!/bin/sh\\nprintf %%%%s \"$2\" > %s/given.new\\n"
	         "mv %s/given.new %s/given\\n' > '%s/tam-open' && "
	         "chmod +x '%s/tam-open'",
	         s->root, s->data, s->bin, s->root, s->bin, s->bin, s->bin,
	         s->bin, s->bin);
	run(all);
}

static void start(void)
{
	char err[256];
	struct side *sides[] = { &text, &wind };
	for (int i = 0; i < 2; i++) {
		tf_config_init(&sides[i]->cfg);
		sides[i]->actions = tf_actions_new(&sides[i]->cfg, false, err,
		                                   sizeof err);
		enter(sides[i]);
		tf_ui_init(&sides[i]->ui, &sides[i]->cfg, sides[i]->root);
	}
	const tam_tui_options_t options = {
		.rows = ROWS, .cols = COLS,
		.colors = TAM_TUI_COLORS_256, .chars = TAM_TUI_CHARS_UNICODE
	};
	tui = tam_tui_open(&options);
	tf_screen_open(&screen, &text.ui, tui, text.actions);
	text_settle();
	if (tf_window_open(&win, atom_win_offscreen(1200, 900, 120), &wind.ui,
	                   wind.actions) != 0)
		exit(2);
	wind_settle();
	step = "the start";
	agree_at(__LINE__);
}

static void stop(void)
{
	tf_ui_close(&text.ui);
	tam_tui_close(tui);
	tam_tui_actions_free(text.actions);
	tf_config_free(&text.cfg);
	tf_window_close(&win);
	tf_ui_close(&wind.ui);
	tf_config_free(&wind.cfg);
}

/* ---- The same in both ------------------------------------------------- */

static void moving(void)
{
	start();
	key("Down");
	key("Down");
	key("Up");
	key("End");
	key("Up");
	key("Home");
	key("Right"); /* into alpha */
	key("Down");
	key("Down");
	key("Right"); /* its text */
	key("Down");
	key("Tab");
	key("Shift+Tab");
	key("Left");
	key("Left");
	key("Left");
	type("-");
	type("~");
	click(LEFT, "..");
	type("-");
	click(CENTER, "bravo");
	key("Left");
	click(LEFT, "charlie");
	hover(LEFT, "alpha");
	hover(LEFT, "work");
	key("Escape");
	hover(LEFT, "garden");
	hover(CENTER, "twig");
	key("Left");
	visit("");
	click(CENTER, "notes.md");
	hover(CENTER, "report.pdf");
	click_apart(CENTER, "notes.md", __LINE__);
	key("Escape");
	click(CENTER, "to-folder");
	visit("nowhere at all");
	type("-");
	stop();
}

static void sorting_and_finding(void)
{
	start();
	type("s");
	type("s");
	type("s");
	type("u");
	type("c");
	type("a");
	type("a");
	key("Ctrl+F");
	type("p");
	type("df");
	key("Enter");
	key("Down");
	type("n");
	type("N");
	key("Ctrl+F");
	key("Escape");
	/* A window opens the field with its text selected; End is after it in
	 * both. */
	key("Ctrl+F");
	key("End");
	for (int i = 0; i < 4; i++)
		key("Backspace");
	type("zzz");
	key("Enter");
	key("Down");
	type("/");
	key("End");
	for (int i = 0; i < 4; i++)
		key("Backspace");
	key("Enter");
	/* From the list of commands, found by its name. */
	key("Ctrl+E");
	type("reverse sort");
	key("Enter");
	stop();
}

static void files(void)
{
	start();
	/* Copy and paste; the source stays. */
	visit("work/from");
	hover(CENTER, "one");
	key("Ctrl+C");
	key("Ctrl+V");
	visit("work/to");
	key("Ctrl+V");
	finish_jobs();
	check(both_there("work/from/one") && both_there("work/to/one"));
	/* A file is there: No leaves it, Yes replaces it. */
	visit("work/from");
	hover(CENTER, "two");
	key("Ctrl+C");
	visit("work/to");
	key("Ctrl+V");
	check(text.ui.ask == TF_ASK_REPLACE && wind.ui.ask == TF_ASK_REPLACE);
	answer(false);
	same_trees();
	both("grep -q other work/to/two");
	key("Ctrl+V");
	answer(true);
	finish_jobs();
	both("cmp work/from/two work/to/two");
	/* Cut and paste moves, and is then spent. */
	hover(CENTER, "one");
	key("Ctrl+X");
	visit("work");
	key("Ctrl+V");
	finish_jobs();
	check(both_there("work/one") && neither_there("work/to/one"));
	key("Ctrl+V");
	/* Rename, from a line that starts with the old name. */
	hover(CENTER, "one");
	key("F2");
	key("End");
	for (int i = 0; i < 4; i++)
		key("Backspace");
	type("newer");
	key("Enter");
	check(both_there("work/newer") && neither_there("work/one"));
	key("F2");
	key("End");
	for (int i = 0; i < 6; i++)
		key("Backspace");
	type("a/b");
	key("Enter");
	key("Escape");
	key("F2");
	key("End");
	for (int i = 0; i < 6; i++)
		key("Backspace");
	type("from"); /* a folder is never replaced */
	key("Enter");
	key("Escape");
	check(both_there("work/newer"));
	/* Renaming the folder on show goes with it. */
	visit("work/to");
	key("Shift+Tab");
	hover(LEFT, "to");
	key("F2");
	key("End");
	for (int i = 0; i < 3; i++)
		key("Backspace");
	type("too");
	key("Enter");
	check(both_there("work/too/two"));
	same_trees();
	stop();
}

static void menus(void)
{
	start();
	/* Paste from a right click goes into the folder clicked. */
	visit("work/from");
	hover(CENTER, "two");
	key("Ctrl+C");
	menu(CENTER, "sub");
	type("paste");
	key("Enter");
	finish_jobs();
	check(both_there("work/from/sub/two"));
	/* A menu closed by Escape names no folder for a later paste. */
	menu(CENTER, "sub");
	key("Escape");
	key("Ctrl+V");
	check(!wind.ui.job.pid && !text.ui.job.pid);
	/* On a file, it is the folder on show. */
	visit("work");
	menu(CENTER, "newer");
	type("paste");
	key("Enter");
	finish_jobs();
	check(both_there("work/two"));
	menu(CENTER, "two");
	type("move to comp");
	key("Enter");
	finish_jobs();
	check(neither_there("work/two"));
	same_trees();
	stop();
}

static void compost(void)
{
	start();
	visit("garden");
	hover(CENTER, "leaf");
	key("Delete");
	finish_jobs();
	check(neither_there("garden/leaf"));
	key("Ctrl+Z");
	finish_jobs();
	check(both_there("garden/leaf"));
	hover(CENTER, "leaf");
	key("Delete");
	finish_jobs();
	key("Ctrl+E");
	type("open compost");
	key("Enter");
	hover(CENTER, "leaf");
	check(strncmp(atom_label_text_get(win.details[3]), "From: ", 6) == 0);
	check(strncmp(atom_label_text_get(win.details[4]), "Composted: ", 11) == 0);
	/* Another of that name came: asking, and No loses neither. */
	both("echo replacement > garden/leaf");
	key("Ctrl+Z");
	answer(false);
	both("grep -q replacement garden/leaf");
	same_trees();
	key("Ctrl+Z");
	answer(true);
	finish_jobs();
	both("grep -q green garden/leaf");
	same_trees();
	stop();
}

static void press_x(void)
{
	struct atom_rect g = atom_geometry(atom_win_header_close_get(win.header));
	atom__test_pointer(win.win, g.x + g.w / 2, g.y + g.h / 2);
	wind_button(ATOM_POINTER_LEFT);
}

/* The header names the program and the folder, and its X closes. */
static void header(void)
{
	start();
	step = "the header";
	check(strcmp(atom_win_header_subject_get(win.header), wind.ui.folder) == 0);
	wind_mouse(0, CENTER, "alpha");
	check(strstr(atom_win_header_subject_get(win.header), "/alpha") != NULL);
	press_x();
	check(win.over && !wind.ui.running);
	stop();
}

/* A copy long enough to be asked about while it runs. */
static void quitting(void)
{
	both("head -c 60000000 /dev/zero > big && mkdir away");
	start();
	hover(CENTER, "big");
	key("Ctrl+C");
	key("Right");
	visit("away");
	key("Ctrl+V");
	if (text.ui.job.pid > 0 && wind.ui.job.pid > 0) {
		key("Ctrl+V"); /* one at a time */
		type("q");
		check(wind.ui.running && !win.over);
		answer(false);
		check(wind.ui.running && !win.over);
		/* The X at the top asks the same question. */
		press_x();
		check(wind.ui.ask == TF_ASK_QUIT && !win.over);
		wind_code(1, 0);
		check(wind.ui.ask != TF_ASK_QUIT && wind.ui.running && !win.over);
	}
	/* However far it came, the source is whole and no part is left. */
	step = "stopping";
	tf_window_action(&win, "stop-job");
	wind_settle();
	if (wind.ui.ask == TF_ASK_STOP) {
		wind_code(15, 0);
		wind_code(28, 0);
	}
	while (wind.ui.job.pid > 0)
		(void)tam_loop_iterate(atom_main_loop(), 100);
	while (text.ui.job.pid > 0)
		tf_ui_job_step(&text.ui);
	both("test \"$(stat -c %s big)\" = 60000000 && "
	     "for f in away/* away/.[!.]*; do [ ! -e \"$f\" ] || "
	     "cmp big \"$f\"; done");
	stop();
	both("rm -r big away");
}

/* ---- Only in a window -------------------------------------------------- */

/* What tam-open was given, once it has been started; it is then forgotten. */
static const char *opened(bool wait)
{
	static char given[PATH_MAX];
	char path[PATH_MAX * 2];
	int64_t until = tam_monotonic_ms() + (wait ? 5000 : 150);
	snprintf(path, sizeof path, "%s/given", wind.bin);
	FILE *f = NULL;
	while (!(f = fopen(path, "r")) && tam_monotonic_ms() < until) {
		const struct timespec moment = { .tv_nsec = 5 * 1000 * 1000 };
		nanosleep(&moment, NULL);
	}
	if (!f)
		return "";
	size_t n = fread(given, 1, sizeof given - 1, f);
	given[n] = '\0';
	fclose(f);
	unlink(path);
	size_t skip = strlen(wind.root) + 1;
	return n > skip ? given + skip : "";
}

static void opening(void)
{
	start();
	/* Enter opens beside this window, which stays where it was. */
	wind_mouse(-1, CENTER, "notes.md");
	step = "Enter on a file";
	wind_code(28, 0);
	check(strcmp(opened(true), "notes.md") == 0);
	check(strcmp(wind.ui.message, "Opening notes.md") == 0 && !wind.ui.error);
	check(strcmp(entry_name(&wind.ui, CENTER), "notes.md") == 0);
	/* So does a double click, which leaves no lock. */
	step = "a double click";
	wind_mouse(0, CENTER, "report.pdf");
	check(wind.ui.locked[CENTER]);
	check(!*opened(false));
	wind_mouse(0, CENTER, "report.pdf");
	check(strcmp(opened(true), "report.pdf") == 0);
	check(!wind.ui.locked[CENTER]);
	/* On a folder, the second press is not for what is there now. */
	step = "a double click on a folder";
	wind_mouse(0, CENTER, "alpha");
	wind_button(ATOM_POINTER_LEFT);
	char alpha[PATH_MAX * 2];
	snprintf(alpha, sizeof alpha, "%s/alpha", wind.root);
	check(strcmp(wind.ui.folder, alpha) == 0 && !*opened(false));
	check(!wind.ui.locked[CENTER]);
	stop();
}

/* A press on a row while a list is being narrowed is for what it shows. */
static void pressing_while_finding(void)
{
	start();
	step = "a press while finding";
	wind_code(33, 2);
	wind_type("harl"); /* not the first row of the whole list */
	check(wind.ui.browsers[CENTER].visible_count == 1);
	check(atom_find_bar_is_open(win.bar));
	/* The pointer alone chooses nothing then. */
	wind_over(LEFT, 1);
	check(wind.ui.active == CENTER);
	wind_mouse(0, CENTER, "charlie");
	check(!atom_find_bar_is_open(win.bar) && wind.ui.prompt == TF_PROMPT_NONE);
	char charlie[PATH_MAX * 2];
	snprintf(charlie, sizeof charlie, "%s/charlie", wind.root);
	check(strcmp(wind.ui.folder, charlie) == 0);
	wind_mouse(0, LEFT, "alpha");
	/* A press ends a rename without doing it. */
	step = "a press while renaming";
	wind_mouse(-1, CENTER, "file2");
	wind_code(60, 0);
	wind_type("x");
	wind_mouse(0, CENTER, "file3");
	check(!atom_find_bar_is_open(win.bar) && there(&wind, "alpha/file2"));
	check(!there(&wind, "alpha/x"));
	/* And the keys go to the list again. */
	wind_code(108, 0);
	check(strcmp(entry_name(&wind.ui, CENTER), "file4") == 0);
	stop();
}

/* Another program's changes show by themselves, and the place stays. */
static void changes(void)
{
	start();
	step = "a change from outside";
	wind_mouse(-1, CENTER, "notes.md");
	wind_code(106, 0);
	wind_code(107, 0);
	size_t line = wind.ui.view.top;
	check(line > 300);
	char command[PATH_MAX * 2];
	snprintf(command, sizeof command, "touch '%s/aaa-new'", wind.root);
	run(command);
	int64_t until = tam_monotonic_ms() + 5000;
	while (wind_index(CENTER, "aaa-new") == SIZE_MAX &&
	       tam_monotonic_ms() < until)
		(void)tam_loop_iterate(atom_main_loop(), 100);
	wind_settle();
	check(wind_index(CENTER, "aaa-new") != SIZE_MAX);
	check(strcmp(entry_name(&wind.ui, CENTER), "notes.md") == 0);
	check(wind.ui.active == RIGHT && wind.ui.view.top == line);
	/* A menu for a file that is gone does not act on another. */
	step = "a menu for a file that is gone";
	wind_mouse(2, CENTER, "aaa-new");
	snprintf(command, sizeof command, "rm '%s/aaa-new'", wind.root);
	run(command);
	until = tam_monotonic_ms() + 5000;
	while (wind_index(CENTER, "aaa-new") != SIZE_MAX &&
	       tam_monotonic_ms() < until)
		(void)tam_loop_iterate(atom_main_loop(), 100);
	wind_type("move to comp");
	wind_code(28, 0);
	check(wind.ui.error && strstr(wind.ui.message, "choose again"));
	check(there(&wind, "alpha") && there(&wind, "notes.md"));
	stop();
}

static void text_column(void)
{
	start();
	step = "the text column";
	wind_mouse(-1, CENTER, "notes.md");
	struct atom_rect g = atom_geometry(win.reader);
	atom__test_pointer(win.win, g.x + 30, g.y + 30);
	wind_settle();
	check(wind.ui.active == RIGHT);
	atom__test_axis(win.win, 0, 480, 1200);
	wind_settle();
	check(wind.ui.view.top > 10);
	size_t line = wind.ui.view.top;
	wind_code(108, 0);
	check(wind.ui.view.top == line + 1);
	wind_code(102, 0);
	check(wind.ui.view.top == 0 && atom_reader_top_get(win.reader) == 0);
	/* Ctrl+C is for the text when some is selected, else for the file. */
	atom_reader_selection_set(win.reader, 0, 5);
	wind_code(46, 2);
	check(!*wind.ui.held);
	atom_reader_selection_set(win.reader, 0, 0);
	wind_code(46, 2);
	check(strstr(wind.ui.held, "notes.md") != NULL);
	stop();
}

/* Columns close as the window gets narrow, and nothing keeps it awake. */
static void sizes(void)
{
	static const struct { int w, h, columns; unsigned scale; } at[] = {
		{ 1200, 800, 3, 120 }, { 1200, 800, 3, 180 }, { 600, 500, 2, 120 },
		{ 300, 300, 1, 120 }, { 60, 40, 1, 240 }
	};
	enter(&wind);
	for (size_t i = 0; i < sizeof at / sizeof at[0]; i++) {
		char err[256];
		step = "a size";
		tf_config_init(&wind.cfg);
		tf_ui_init(&wind.ui, &wind.cfg, wind.root);
		check(tf_window_open(&win, atom_win_offscreen(at[i].w, at[i].h,
			at[i].scale), &wind.ui,
			tf_actions_new(&wind.cfg, false, err, sizeof err)) == 0);
		wind_settle();
		int open = 0;
		for (int c = 0; c < 3; c++)
			open += wind.ui.open[c];
		check(open == at[i].columns);
		wind_code(15, 0);
		check(wind.ui.open[wind.ui.active]);
		wind_code(108, 0);
		/* Settled: no turn of the loop finds work. */
		int busy = 0;
		for (int turn = 0; turn < 20; turn++) {
			atom_win_render(win.win);
			busy += tam_loop_iterate(atom_main_loop(), 0) > 0;
		}
		check(busy == 0);
		tf_window_close(&win);
		tf_ui_close(&wind.ui);
		tf_config_free(&wind.cfg);
	}
}

int main(void)
{
	if (!mkdtemp(top) || atom_init() != 0)
		return 2;
	(void)umask(077);
	prepare(&text);
	prepare(&wind);
	moving();
	sorting_and_finding();
	files();
	menus();
	compost();
	quitting();
	header();
	opening();
	pressing_while_finding();
	changes();
	text_column();
	sizes();
	atom_shutdown();
	char command[PATH_MAX * 2];
	snprintf(command, sizeof command, "rm -rf -- '%s'", top);
	run(command);
	if (failed) {
		fprintf(stderr, "test_window: %d of %d checks failed\n", failed, checks);
		return 1;
	}
	printf("test_window: ok (%d checks)\n", checks);
	return 0;
}

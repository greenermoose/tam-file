/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Every task by keyboard and every control by mouse: terminal bytes go
 * into a screen drawn in memory, and the checks read its cells.
 */
#include "screen.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROWS 20
#define COLS 80

static struct tf_ui ui;
static struct tf_screen screen;
static struct tf_config cfg;
static tam_tui_actions_t *actions;
static tam_tui_t *tui;
static char root[] = "/tmp/tam-file-ui-XXXXXX";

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
	if (ok)
		return;
	fprintf(stderr, "test_ui: line %d: %s\n", line, what);
	for (int r = 0; tui && r < ROWS; r++) {
		char text[COLS * 4 + 1];
		row_text(r, text, sizeof text);
		fprintf(stderr, "|%s|\n", text);
	}
	exit(1);
}

/* The column of `want` on a row (ASCII and box lines count as one), or -1. */
static int column(int row, const char *want)
{
	for (int col = 0; col < COLS; col++) {
		size_t n = 0;
		int c = col;
		tam_tui_cell_t cell;
		while (want[n] && tam_tui_cell(tui, row, c, &cell)) {
			size_t len = strlen(cell.text);
			if (len == 0 || strncmp(want + n, cell.text, len) != 0)
				break;
			n += len;
			c++;
		}
		if (!want[n])
			return col;
	}
	return -1;
}

static int row_of(const char *want)
{
	for (int row = 0; row < ROWS; row++)
		if (column(row, want) >= 0)
			return row;
	return -1;
}

static bool shown(const char *want)
{
	return row_of(want) >= 0;
}

static void settle(void)
{
	while (tf_ui_loading(&ui))
		tf_ui_step(&ui);
	check_at(tf_screen_draw(&screen) == 0, __LINE__, "draw");
}

static void deliver(const tam_tui_event_t *ev)
{
	tf_ui_event(&ui, ev);
	if (ui.running)
		settle();
}

static void bytes(const char *in)
{
	size_t n = strlen(in), off = 0;
	tam_tui_event_t ev;
	while (off < n) {
		int took = tam_tui_feed(tui, in + off, n - off);
		check(took > 0);
		off += (size_t)took;
		while (tam_tui_next(tui, &ev) == 1)
			deliver(&ev);
	}
	while (tam_tui_waiting(tui) && tam_tui_timeout(tui, &ev) == 1)
		deliver(&ev);
}

static void mouse(int button, int row, int col)
{
	char seq[80];
	snprintf(seq, sizeof seq, "\033[<%d;%d;%dM\033[<%d;%d;%dm",
	         button, col + 1, row + 1, button, col + 1, row + 1);
	bytes(seq);
}

static void click_on(const char *want, int button)
{
	int row = row_of(want);
	check_at(row >= 0, __LINE__, want);
	mouse(button, row, column(row, want));
}

#define LEFT_CLICK 0
#define RIGHT_CLICK 2
#define WHEEL_UP 64
#define WHEEL_DOWN 65

/* The row chosen in a column. */
static const char *chosen(int col)
{
	const struct tf_browser_entry *e = tf_browser_get(&ui.browsers[col],
		ui.lists[col].current);
	return e ? e->name : "";
}

/* Where a column starts and ends, by the lines between them. */
static void edges(int col, int *from, int *to)
{
	int lines[2] = { COLS, COLS }, n = 0;
	tam_tui_cell_t cell;
	for (int c = 0; c < COLS && n < 2; c++)
		if (tam_tui_cell(tui, 1, c, &cell) &&
		    strcmp(cell.text, "\342\224\202") == 0)
			lines[n++] = c;
	*from = col == 0 ? 0 : lines[col - 1] + 1;
	*to = col == 2 ? COLS : lines[col];
}

/* The text of one column, one row a line. */
static const char *column_text(int col)
{
	static char out[ROWS * (COLS * 4 + 1)];
	size_t len = 0;
	int from, to;
	edges(col, &from, &to);
	out[0] = '\0';
	for (int r = 1; r < ROWS - 1; r++) {
		tam_tui_cell_t cell;
		for (int c = from; c < to && tam_tui_cell(tui, r, c, &cell); c++)
			len += (size_t)snprintf(out + len, sizeof out - len,
			                        "%s", cell.text);
		len += (size_t)snprintf(out + len, sizeof out - len, "\n");
	}
	return out;
}

static bool in(int col, const char *want)
{
	return strstr(column_text(col), want) != NULL;
}

static int row_in(int col, const char *want)
{
	const char *text = column_text(col), *at = strstr(text, want);
	int row = 1;
	check_at(at != NULL, __LINE__, want);
	for (; text < at; text++)
		row += *text == '\n';
	return row;
}

/* The pointer, over a row of a column. */
#define OVER 35
static void hover(int col, const char *want)
{
	char seq[80];
	int from, to, row = row_in(col, want);
	edges(col, &from, &to);
	snprintf(seq, sizeof seq, "\033[<%d;%d;%dM", OVER, from + 4, row + 1);
	bytes(seq);
}

/* A click where the pointer is: it always gets there first. */
static void click(int col, const char *want)
{
	int from, to;
	hover(col, want);
	edges(col, &from, &to);
	mouse(LEFT_CLICK, row_in(col, want), from + 3);
}

static bool at(const char *rel)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s%s%s", root, *rel ? "/" : "", rel);
	return strcmp(ui.folder, path) == 0 &&
	       strcmp(ui.browsers[1].path, path) == 0;
}

static void make_dir(const char *name)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/%s", root, name);
	check(mkdir(path, 0700) == 0);
}

static void make_text(const char *name, const char *line, int count)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/%s", root, name);
	FILE *f = fopen(path, "w");
	check(f != NULL);
	for (int i = 1; i <= count; i++)
		fprintf(f, "%s %d\n", line, i);
	check(fclose(f) == 0);
}

static void make_link(const char *name, const char *to)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/%s", root, name);
	check(symlink(to, path) == 0);
}

static void make_file(const char *name, size_t size)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/%s", root, name);
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	check(fd >= 0 && ftruncate(fd, (off_t)size) == 0 && close(fd) == 0);
}

static void stand_in(const char *then);
static const char *opened(void);

static void start(const char *keymap)
{
	char err[256];
	tf_config_init(&cfg);
	if (keymap)
		check(tf_config_parse_string(&cfg, TF_CFG_KEYMAP, keymap,
		                             err, sizeof err) == 0);
	actions = tf_actions_new(&cfg, false, err, sizeof err);
	check(actions != NULL);
	const tam_tui_options_t options = {
		.rows = ROWS, .cols = COLS,
		.colors = TAM_TUI_COLORS_256, .chars = TAM_TUI_CHARS_UNICODE
	};
	tui = tam_tui_open(&options);
	check(tui != NULL);
	tf_ui_init(&ui, &cfg, root);
	tf_screen_open(&screen, &ui, tui, actions);
	settle();
}

static void stop(void)
{
	tf_ui_close(&ui);
	tam_tui_close(tui);
	tui = NULL;
	tam_tui_actions_free(actions);
	tf_config_free(&cfg);
}

#define LEFT 0
#define CENTER 1
#define RIGHT 2

/* Where things are. */
static void columns(void)
{
	start(NULL);
	check(column(0, "tam-file") == 1 && column(0, root) > 0);
	check(shown("g Guide  q Quit  Ctrl+E Commands") &&
	      shown("v" TAM_FILE_VERSION));
	/* The folder shown is chosen on the left, below "..". */
	check(strcmp(chosen(LEFT), strrchr(root, '/') + 1) == 0);
	check(tf_browser_get(&ui.browsers[LEFT], 0)->up && row_in(LEFT, "..") == 1);
	/* Its contents are in the center, below the column header. */
	check(row_in(CENTER, "Name") == 1);
	check(row_in(CENTER, "> alpha/") == 2 && !in(CENTER, ".."));
	check(in(CENTER, "notes.md") && in(CENTER, "to-file@"));
	check(!in(CENTER, "hidden") && shown("1/10   sort: name"));
	/* The chosen entry's details are on the right. */
	check(row_in(RIGHT, "alpha") == 1 && in(RIGHT, "Folder, changed today"));

	/* Only folders are on the left. */
	bytes("\r");
	check(at("alpha") && strcmp(chosen(LEFT), "alpha") == 0);
	check(in(LEFT, "> alpha/") && in(LEFT, "bravo/") && in(LEFT, "charlie/"));
	check(!in(LEFT, "notes.md") && !in(LEFT, "to-folder"));

	/* At the top the first row is "/", and names start with one. */
	bytes("\033p/dev\r");
	check(row_in(LEFT, "/") == 1 && in(LEFT, "> /dev/") && !in(LEFT, ".."));
	bytes("\005parent\r");
	check(strcmp(ui.folder, "/") == 0 && ui.lists[LEFT].current == 0);
	check(row_in(LEFT, "> / ") == 1 && in(CENTER, "> /dev/"));
	bytes("\005parent\r");
	check(strcmp(ui.folder, "/") == 0);

	/* A hidden folder has a row while it is the folder shown. */
	bytes("\033p");
	bytes(root);
	bytes("/.secret\r");
	check(at(".secret") && in(LEFT, "> .secret/") && in(CENTER, "Empty folder"));
	stop();
}

static void left_keys(void)
{
	start(NULL);
	bytes("\r\033[D");
	check(ui.active == LEFT && at("alpha"));
	/* The center follows the arrows. */
	bytes("j");
	check(at("bravo") && in(CENTER, "Empty folder"));
	bytes("j");
	check(at("charlie") && in(CENTER, "> deep/") && ui.active == LEFT);
	/* On ".." it shows the folder above, and Enter goes there. */
	bytes("\033[H");
	check(at("") && in(CENTER, "notes.md") && in(LEFT, "> .."));
	bytes("k");
	check(at("") && in(LEFT, "alpha/"));
	bytes("\r");
	check(at("") && ui.active == LEFT && !in(LEFT, "alpha/"));
	check(strcmp(chosen(LEFT), strrchr(root, '/') + 1) == 0);
	bytes("-");
	check(at("charlie") || at("alpha"));

	/* Enter on a folder moves on to its contents. */
	bytes("\033p");
	bytes(root);
	bytes("/alpha\r\r");
	check(ui.active == CENTER && at("alpha"));

	/* The left arrow comes to the left column, and there goes up a level
	 * at a time until "/", where it does nothing. */
	bytes("\033[D");
	check(ui.active == LEFT && at("alpha"));
	bytes("\033[D");
	check(ui.active == LEFT && at("") && strcmp(chosen(CENTER), "alpha") == 0);
	check(strcmp(chosen(LEFT), strrchr(root, '/') + 1) == 0);
	bytes("\033[D");
	check(strcmp(ui.folder, "/tmp") == 0 && in(LEFT, "> /tmp/"));
	bytes("\033[D");
	check(strcmp(ui.folder, "/") == 0 && ui.lists[LEFT].current == 0);
	bytes("\033[D\033[D");
	check(strcmp(ui.folder, "/") == 0 && ui.lists[LEFT].current == 0 &&
	      ui.active == LEFT && !ui.error);
	/* From ".." too it is one level, by the arrow and by the menu. */
	for (int i = 0; i < 2; i++) {
		bytes("\033p");
		bytes(root);
		bytes("/alpha\r\033[H");
		check(at("") && in(LEFT, "> .."));
		bytes(i ? "\005parent\r" : "\033[D");
		check(at("") && !in(LEFT, "> .."));
	}
	bytes("\033p");
	bytes(root);
	bytes("/alpha\r\r");

	/* Find on the left; Escape returns to the folder. */
	bytes("\033[D/cha");
	check(at("charlie") && !in(LEFT, "bravo/"));
	bytes("\033");
	check(at("alpha") && in(LEFT, "bravo/") && in(LEFT, "> alpha/"));
	/* Sorting keeps it too. */
	bytes("\005Change the sort order\r\005Change the sort order\r");
	check(at("alpha") && row_in(LEFT, "..") == 1);
	bytes("\005Change the sort order\r\005Change the sort order\r"
	      "\005Change the sort order\r\005Change the sort order\r");
	stop();
}

static void center_keys(void)
{
	start(NULL);
	bytes("\033[F");
	check(strcmp(chosen(CENTER), "to-nothing") == 0);
	bytes("\033[H");
	check(strcmp(chosen(CENTER), "alpha") == 0);
	bytes("\033[B\033[B\033[A");
	check(strcmp(chosen(CENTER), "bravo") == 0);
	bytes(" ");
	check(ui.lists[CENTER].current == 9);
	bytes("b");
	check(ui.lists[CENTER].current == 0);

	/* These are not keys here: Home, End and the arrows are. */
	bytes("GhlG");
	check(at("") && strcmp(chosen(CENTER), "alpha") == 0 && ui.active == CENTER);

	/* Into a folder and out: back on the folder that was left. */
	bytes("jj\r");
	check(at("charlie") && strcmp(chosen(LEFT), "charlie") == 0);
	bytes("\005parent\r");
	check(at("") && strcmp(chosen(CENTER), "charlie") == 0);
	bytes("-");
	check(at("charlie"));
	bytes("~");
	check(at(""));

	/* The right arrow opens a folder, or a link to one, and stays in the
	 * center. In an empty folder it does nothing. */
	bytes("\033[Hjj\033[C");
	check(at("charlie") && ui.active == CENTER && in(CENTER, "> deep/"));
	bytes("\033[C");
	check(at("charlie/deep") && ui.active == CENTER);
	bytes("\005parent\r\005parent\r");
	check(at("") && strcmp(chosen(CENTER), "charlie") == 0);
	bytes("k\033[C");
	check(at("bravo") && ui.active == CENTER && in(CENTER, "Empty folder"));
	bytes("\033[C");
	check(at("bravo") && ui.active == CENTER);
	bytes("\005parent\r\033[F");
	while (strcmp(chosen(CENTER), "to-folder") != 0 &&
	       ui.lists[CENTER].current > 0)
		bytes("k");
	bytes("\033[C");
	check(at("charlie") && ui.active == CENTER);
	/* On a link to nothing it goes to the right column. */
	bytes("-\033[F\033[C");
	check(at("") && ui.active == RIGHT && !ui.error);
	check(in(RIGHT, "to-nothing"));
	bytes("\033[D");
	/* Tab reaches the right column from a folder too. */
	bytes("\033[H\t");
	check(at("") && ui.active == RIGHT && in(RIGHT, "alpha"));
	bytes("\033[D");
	check(ui.active == CENTER && strcmp(chosen(CENTER), "alpha") == 0);

	/* A long folder scrolls. */
	bytes("\r\033[F");
	check(in(CENTER, "> file39") && !in(CENTER, "file00"));
	bytes("\r");
	check(strcmp(opened(), "alpha/file39") == 0);
	check(in(CENTER, "> file39"));
	bytes("\005parent\r");

	/* Sorting: natural order puts 2 before 10 (via Commands menu). */
	check(row_in(CENTER, "image10.png") < row_in(CENTER, "image2.png"));
	bytes("\005Change the sort order\r");
	check(shown("sort: natural"));
	check(row_in(CENTER, "image2.png") < row_in(CENTER, "image10.png"));
	bytes("a");
	check(shown("sort: name"));

	/* Find narrows as it is typed; Enter keeps it with the folder. */
	bytes("/im");
	check(shown("Find: im") && shown("1 of 2") && !in(CENTER, "bravo/"));
	bytes("\r");
	check(shown("find: im") && shown("1/2"));
	bytes("n");
	check(ui.lists[CENTER].current == 1);
	bytes("n");
	check(ui.lists[CENTER].current == 0);
	bytes("N");
	check(ui.lists[CENTER].current == 1);
	bytes("\006xyz");
	check(shown("no match"));
	bytes("\033");
	check(shown("find: im") && strcmp(chosen(CENTER), "image2.png") == 0);
	bytes("\006\177\177\177\r");
	check(in(CENTER, "bravo/"));
	bytes("n");
	check(shown("Nothing to find"));

	/* A path: a folder, a file in its folder, and nothing there. */
	bytes("\033p");
	bytes(root);
	bytes("/alpha/file07\r");
	check(at("alpha") && strcmp(chosen(CENTER), "file07") == 0);
	bytes("\033p/no/such/folder\r");
	check(at("alpha") && shown("No such file") && shown("[ Close ]"));
	bytes("\033");
	check(!shown("No such file"));
	bytes("~");

	/* Refresh shows a new file and keeps the row. */
	bytes("jj");
	make_file("aaa", 5);
	check(!in(CENTER, "aaa"));
	bytes("\025");
	check(in(CENTER, "aaa") && strcmp(chosen(CENTER), "charlie") == 0);

	/* Help, commands and both ways to quit. */
	/* g is the help at once, and closes it. */
	bytes("g");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_HELP);
	bytes("g");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_NONE);
	/* In a prompt g is text; Ctrl+G is the help, and the prompt stays. */
	bytes("/g");
	check(strcmp(tam_tui_prompt_text(tui), "g") == 0);
	bytes("\007");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_HELP && ui.prompt == TF_PROMPT_FIND);
	bytes("\033");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_PROMPT && ui.prompt == TF_PROMPT_FIND);
	check(strcmp(tam_tui_prompt_text(tui), "g") == 0);
	bytes("\033");
	check(ui.prompt == TF_PROMPT_NONE);
	bytes("\007");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_HELP);
	bytes("\033");
	bytes("\005");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_MENU);
	bytes("home\r");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_NONE && at(""));
	bytes("q");
	check(!ui.running);
	ui.running = true;
	bytes("\021");
	check(!ui.running);
	stop();
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/aaa", root);
	check(unlink(path) == 0);
}

static void right_column(void)
{
	start(NULL);
	hover(CENTER, "notes.md");
	check(row_in(RIGHT, "notes.md") == 1 && in(RIGHT, "KiB, changed today"));
	check(in(RIGHT, "rw-------") && in(RIGHT, "a line 1 "));
	/* It scrolls by wheel and by key, under the details. */
	hover(RIGHT, "a line 3 ");
	check(ui.active == RIGHT && shown("line 1 of 300"));
	int row = row_in(RIGHT, "a line 3 "), from, to;
	edges(RIGHT, &from, &to);
	mouse(WHEEL_DOWN, row, from + 3);
	check(!in(RIGHT, "a line 1 ") && in(RIGHT, "notes.md"));
	bytes("\033[F");
	check(in(RIGHT, "a line 300 ") && in(RIGHT, "KiB, changed"));
	bytes("\033[H");
	check(in(RIGHT, "a line 1 "));
	/* The keys go round the three columns. */
	bytes("\t");
	check(ui.active == LEFT);
	bytes("\033[Z");
	check(ui.active == RIGHT);
	bytes("\033[D");
	check(ui.active == CENTER);
	bytes("\033[C\033[C");
	check(ui.active == RIGHT && at("") && in(RIGHT, "notes.md"));

	/* What has no text to show says so. */
	hover(CENTER, "report.pdf");
	check(in(RIGHT, "82.0 KiB") && in(RIGHT, "Not text"));
	hover(CENTER, "image2.png");
	check(in(RIGHT, "Empty file"));

	/* A window with room for one column. */
	check(tam_tui_resize(tui, ROWS, 30) == 0);
	settle();
	check(ui.active == CENTER && !ui.open[LEFT] && !ui.open[RIGHT]);
	bytes("\t\033[D\033[C");
	check(ui.active == CENTER);
	stop();
}

/* Fred's rules for the pointer, 2026-12-26. */
static void pointer(void)
{
	start(NULL);
	/* Over a folder in the center: chosen. A click moves into it. */
	hover(CENTER, "charlie/");
	check(strcmp(chosen(CENTER), "charlie") == 0 && at(""));
	click(CENTER, "charlie/");
	check(at("charlie") && in(LEFT, "> charlie/") && in(LEFT, "alpha/"));
	check(in(CENTER, "deep/"));

	/* Over folders on the left: their contents. */
	hover(LEFT, "alpha/");
	check(at("alpha") && in(CENTER, "file00"));
	hover(LEFT, "charlie/");
	check(at("charlie") && in(CENTER, "deep/"));
	/* A click locks: the choice moves, the contents stay. */
	click(LEFT, "charlie/");
	check(ui.locked[LEFT] && shown("folder locked") && in(LEFT, ">*charlie/"));
	hover(LEFT, "alpha/");
	check(at("charlie") && in(LEFT, "> alpha/") && in(LEFT, "* charlie/"));
	/* A click on another folder locks that one. */
	click(LEFT, "alpha/");
	check(at("alpha") && ui.locked[LEFT]);
	hover(LEFT, "bravo/");
	check(at("alpha"));
	/* A click on the locked one unlocks it. */
	click(LEFT, "alpha/");
	check(!ui.locked[LEFT] && !shown("locked"));
	hover(LEFT, "bravo/");
	check(at("bravo"));
	/* One click on ".." goes up. */
	click(LEFT, "..");
	check(at("") && strcmp(chosen(LEFT), strrchr(root, '/') + 1) == 0);

	/* Over files: their contents. A click locks the file. */
	hover(CENTER, "notes.md");
	check(in(RIGHT, "a line 1 "));
	click(CENTER, "notes.md");
	check(ui.locked[CENTER] && shown("file locked") && in(CENTER, ">*notes.md"));
	hover(CENTER, "image2.png");
	check(in(CENTER, "> image2.png") && in(CENTER, "* notes.md"));
	check(in(RIGHT, "a line 1 "));
	hover(CENTER, "alpha/");
	check(in(CENTER, "> alpha/") && in(RIGHT, "a line 1 "));
	/* So the pointer can cross to the text, or over the left column. */
	hover(RIGHT, "a line 2 ");
	check(ui.active == RIGHT && in(RIGHT, "notes.md"));
	hover(LEFT, "..");
	check(at("") && in(RIGHT, "notes.md"));
	/* Passing over ".." chose nothing: unlocking goes nowhere. */
	hover(RIGHT, "a line 2 ");
	check(!in(LEFT, "> ..") && in(CENTER, ">*notes.md"));
	/* A click on another file locks that one, and again unlocks it. */
	click(CENTER, "report.pdf");
	check(ui.locked[CENTER] && in(RIGHT, "report.pdf"));
	hover(CENTER, "notes.md");
	check(in(RIGHT, "report.pdf"));
	click(CENTER, "report.pdf");
	check(!ui.locked[CENTER]);
	hover(CENTER, "notes.md");
	check(in(RIGHT, "a line 1 "));
	/* Escape unlocks too. */
	click(CENTER, "notes.md");
	hover(CENTER, "image2.png");
	bytes("\033");
	check(!ui.locked[CENTER] && in(RIGHT, "image2.png"));
	/* A click on a folder moves into it past a locked file. */
	click(CENTER, "notes.md");
	click(CENTER, "alpha/");
	check(at("alpha") && !ui.locked[CENTER]);
	bytes("\005parent\r");

	/* Links: where they go, and a click follows them. */
	hover(CENTER, "to-file@");
	check(in(RIGHT, "Link, changed") && in(RIGHT, "Goes to the file"));
	click(CENTER, "to-file@");
	check(at("charlie/deep") && in(LEFT, "> deep/"));
	check(strcmp(chosen(CENTER), "target") == 0 && in(RIGHT, "found 1"));
	bytes("-");
	check(at(""));
	hover(CENTER, "to-folder@");
	check(in(RIGHT, "Goes to the folder"));
	click(CENTER, "to-folder@");
	check(at("charlie") && in(LEFT, "> charlie/"));
	bytes("-");
	hover(CENTER, "to-nothing@");
	check(in(RIGHT, "Goes to something missing") && in(RIGHT, "nowhere"));
	click(CENTER, "to-nothing@");
	check(at("") && shown("No such file") && shown("[ Close ]"));
	click_on("[ Close ]", LEFT_CLICK);
	check(!shown("No such file"));

	/* Below the last row nothing is clicked. */
	mouse(LEFT_CLICK, ROWS - 2, 20);
	check(at("") && !ui.locked[LEFT] && !ui.locked[CENTER]);
	stop();
}

static void other_clicks(void)
{
	start(NULL);
	/* A right click opens the row's menu under its name. */
	int from, to, row = row_in(CENTER, "bravo/");
	edges(CENTER, &from, &to);
	mouse(RIGHT_CLICK, row, from + 3);
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_MENU && at(""));
	check(shown(" bravo ") && shown("Go to the parent folder"));
	/* The menu's Open opens; it is not a lock. */
	click_on("Open", LEFT_CLICK);
	check(at("bravo") && !ui.locked[LEFT]);
	bytes("\005parent\r");
	/* Without reports of the pointer, the first click chooses. */
	mouse(LEFT_CLICK, row_in(CENTER, "charlie/"), from + 3);
	check(at("") && strcmp(chosen(CENTER), "charlie") == 0);
	mouse(LEFT_CLICK, row_in(CENTER, "charlie/"), from + 3);
	check(at("charlie"));
	bytes("\005parent\r");
	mouse(LEFT_CLICK, row_in(CENTER, "notes.md"), from + 3);
	check(ui.locked[CENTER] && in(RIGHT, "a line 1 "));
	mouse(LEFT_CLICK, row_in(CENTER, "notes.md"), from + 3);
	check(!ui.locked[CENTER]);

	/* The hints and a prompt's words. */
	click_on("g Guide", LEFT_CLICK);
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_HELP);
	bytes("\033");
	bytes("/br");
	click_on("Esc Cancel", LEFT_CLICK);
	check(ui.prompt == TF_PROMPT_NONE && in(CENTER, "alpha/"));
	bytes("/br");
	click_on("Enter Keep", LEFT_CLICK);
	check(ui.prompt == TF_PROMPT_NONE && shown("find: br"));
	click_on("Ctrl+E Commands", LEFT_CLICK);
	bytes("quit");
	click_on("Quit", LEFT_CLICK);
	check(!ui.running);
	stop();
}

/* A stand-in for tam-open that records what it was given, then does what a
 * test asks. */
static void stand_in(const char *then)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s.bin/tam-open", root);
	FILE *f = fopen(path, "w");
	check(f != NULL);
	fprintf(f, "#!/bin/sh\n[ \"$1\" = -- ] && [ \"$TAM_OPEN_HOLD\" = 1 ] || exit 9\n"
	        "printf '%%s' \"$2\" >'%s.bin/given'\n%s\n", root, then);
	check(fclose(f) == 0 && chmod(path, 0700) == 0);
}

/* The path the stand-in was given, without the root; "" for none. It is
 * forgotten once read. */
static const char *opened(void)
{
	static char given[PATH_MAX];
	char path[PATH_MAX];
	size_t skip = strlen(root) + 1;
	snprintf(path, sizeof path, "%s.bin/given", root);
	FILE *f = fopen(path, "r");
	if (!f)
		return "";
	size_t n = fread(given, 1, sizeof given - 1, f);
	given[n] = '\0';
	check(fclose(f) == 0 && unlink(path) == 0);
	check(n > skip && strncmp(given, root, skip - 1) == 0);
	return given + skip;
}

static void opening(void)
{
	start(NULL);
	/* Enter, Ctrl+O and the menu open; the row and folder stay. */
	hover(CENTER, "notes.md");
	bytes("\r");
	check(strcmp(opened(), "notes.md") == 0);
	check(at("") && strcmp(chosen(CENTER), "notes.md") == 0);
	bytes("\017");
	check(strcmp(opened(), "notes.md") == 0);
	int from, to, row = row_in(CENTER, "report.pdf");
	edges(CENTER, &from, &to);
	mouse(RIGHT_CLICK, row, from + 3);
	click_on("Open", LEFT_CLICK);
	check(strcmp(opened(), "report.pdf") == 0);
	check(strcmp(chosen(CENTER), "report.pdf") == 0);

	/* A click locks and never opens. The lock is there after opening. */
	click(CENTER, "notes.md");
	check(ui.locked[CENTER] && !*opened());
	bytes("\r");
	check(strcmp(opened(), "notes.md") == 0);
	check(ui.locked[CENTER] && in(RIGHT, "a line 1 "));
	bytes("\033");

	/* A narrowed list stays narrowed. */
	bytes("/not\r\r");
	check(strcmp(opened(), "notes.md") == 0);
	check(shown("find: not") && !in(CENTER, "report.pdf"));
	bytes("/\177\177\177\r");

	/* Names that a shell or an option parser would misread. */
	make_file("-rf $HOME ;'", 1);
	bytes("\025");
	hover(CENTER, "-rf $HOME ;'");
	bytes("\r");
	check(strcmp(opened(), "-rf $HOME ;'") == 0);

	/* A link to a file opens here. One to a folder is followed, and one to
	 * nothing says so. */
	hover(CENTER, "to-file@");
	bytes("\r");
	check(strcmp(opened(), "to-file") == 0 && at(""));
	check(strcmp(chosen(CENTER), "to-file") == 0);
	hover(CENTER, "to-folder@");
	bytes("\r");
	check(!*opened() && at("charlie"));
	bytes("-");
	hover(CENTER, "to-nothing@");
	bytes("\r");
	check(!*opened() && shown("No such file"));
	bytes("\033");

	/* A refusal. */
	stand_in("exit 3");
	hover(CENTER, "notes.md");
	bytes("\r");
	check(strcmp(opened(), "notes.md") == 0 && shown("status 3"));
	check(strcmp(chosen(CENTER), "notes.md") == 0);
	bytes("\033");

	/* The locked file goes away, and another comes, while it is open. */
	char then[PATH_MAX * 2 + 32];
	snprintf(then, sizeof then, "rm -- \"$2\"; : >'%s/newcomer'", root);
	stand_in(then);
	make_file("passing", 1);
	bytes("\025");
	click(CENTER, "passing");
	check(ui.locked[CENTER]);
	bytes("\r");
	check(strcmp(opened(), "passing") == 0);
	check(!in(CENTER, "passing") && in(CENTER, "newcomer"));
	check(at("") && !ui.locked[CENTER] && *chosen(CENTER));

	/* No tam-open at all. */
	char *path = getenv("PATH");
	char *old = path ? strdup(path) : NULL;
	check(old != NULL && setenv("PATH", root, 1) == 0);
	hover(CENTER, "report.pdf"); /* the pointer may be on the row already */
	hover(CENTER, "notes.md");
	bytes("\r");
	check(shown("tam-open is not installed") && at(""));
	check(setenv("PATH", old, 1) == 0);
	free(old);
	stand_in("");
	stop();
}

/* A folder that cannot be read still shows where it is, and the way out. */
static void unreadable(void)
{
	if (geteuid() == 0)
		return;
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/bravo", root);
	check(chmod(path, 0) == 0);
	start(NULL);
	bytes("j\r");
	check(at("bravo") && in(CENTER, "Permission denied") && in(LEFT, ".."));
	click(LEFT, "..");
	check(at(""));
	stop();
	check(chmod(path, 0700) == 0);
}

static void table_and_sort(void)
{
	start(NULL);
	/* Widen so all four columns (Name, Size, Created, Updated) fit. */
	check(tam_tui_resize(tui, ROWS, 120) == 0);
	settle();
	/* Read cells directly at width 120 via tam_tui_hit / row search. */
	tam_tui_hit_t hit;
	int size_col = -1, created_col = -1, updated_col = -1, name_col = -1;
	for (int c = 0; c < 120; c++) {
		if (!tam_tui_hit(tui, 1, c, &hit) ||
		    hit.kind != TAM_TUI_HIT_ACTION)
			continue;
		if (strcmp(hit.action, "sort-name") == 0 && name_col < 0)
			name_col = c;
		else if (strcmp(hit.action, "sort-size") == 0 && size_col < 0)
			size_col = c;
		else if (strcmp(hit.action, "sort-created") == 0 &&
		         created_col < 0)
			created_col = c;
		else if (strcmp(hit.action, "sort-updated") == 0 &&
		         updated_col < 0)
			updated_col = c;
	}
	check(name_col >= 0 && size_col > name_col &&
	      created_col > size_col && updated_col > created_col);

	/* Verify non-file labels and file sizes appear in the center pane. */
	char line[120 * 4 + 1];
	bool saw_dir = false, saw_link = false, saw_broken = false,
	     saw_kib = false;
	for (int r = 2; r < ROWS - 1; r++) {
		size_t len = 0;
		line[0] = '\0';
		for (int c = 0; c < 120; c++) {
			tam_tui_cell_t cell;
			if (!tam_tui_cell(tui, r, c, &cell))
				break;
			len += (size_t)snprintf(line + len, sizeof line - len,
			                        "%s", cell.text);
			if (len >= sizeof line)
				break;
		}
		if (strstr(line, "alpha/") && strstr(line, "<dir>"))
			saw_dir = true;
		if (strstr(line, "to-file@") && strstr(line, "<link>"))
			saw_link = true;
		if (strstr(line, "to-nothing@") && strstr(line, "<broken>"))
			saw_broken = true;
		if (strstr(line, "report.pdf") && strstr(line, "82.0 KiB"))
			saw_kib = true;
	}
	check(saw_dir && saw_link && saw_broken && saw_kib);

	/* Click Size header: 3-way toggle (asc -> desc -> default Name asc). */
	mouse(LEFT_CLICK, 1, size_col);
	check(ui.browsers[CENTER].sort_mode == TF_SORT_SIZE &&
	      !ui.browsers[CENTER].sort_desc);
	check(strcmp(tf_browser_get(&ui.browsers[CENTER], 0)->name, "alpha") == 0);
	check(strcmp(tf_browser_get(&ui.browsers[CENTER], 3)->name,
	             "image10.png") == 0);

	mouse(LEFT_CLICK, 1, size_col);
	check(ui.browsers[CENTER].sort_mode == TF_SORT_SIZE &&
	      ui.browsers[CENTER].sort_desc);
	check(strcmp(tf_browser_get(&ui.browsers[CENTER], 3)->name,
	             "report.pdf") == 0);

	mouse(LEFT_CLICK, 1, size_col);
	check(ui.browsers[CENTER].sort_mode == TF_SORT_NAME &&
	      !ui.browsers[CENTER].sort_desc);

	/* Plain keys a/s/c/u use the same 3-way toggle; Ctrl+S is unbound. */
	bytes("\023");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_NAME &&
	      !ui.browsers[CENTER].sort_desc);
	bytes("s");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_SIZE &&
	      !ui.browsers[CENTER].sort_desc);
	bytes("s");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_SIZE &&
	      ui.browsers[CENTER].sort_desc);
	bytes("s");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_NAME &&
	      !ui.browsers[CENTER].sort_desc);

	bytes("c");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_CREATED &&
	      !ui.browsers[CENTER].sort_desc);
	bytes("c");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_CREATED &&
	      ui.browsers[CENTER].sort_desc);
	bytes("c");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_NAME &&
	      !ui.browsers[CENTER].sort_desc);

	bytes("u");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_MTIME &&
	      !ui.browsers[CENTER].sort_desc);
	bytes("u");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_MTIME &&
	      ui.browsers[CENTER].sort_desc);
	bytes("u");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_NAME &&
	      !ui.browsers[CENTER].sort_desc);

	/* Click Created and Updated headers. */
	mouse(LEFT_CLICK, 1, created_col);
	check(ui.browsers[CENTER].sort_mode == TF_SORT_CREATED &&
	      !ui.browsers[CENTER].sort_desc);
	mouse(LEFT_CLICK, 1, updated_col);
	check(ui.browsers[CENTER].sort_mode == TF_SORT_MTIME &&
	      !ui.browsers[CENTER].sort_desc);

	/* Name header / key 'a': ascending -> descending -> ascending. */
	mouse(LEFT_CLICK, 1, name_col);
	check(ui.browsers[CENTER].sort_mode == TF_SORT_NAME &&
	      !ui.browsers[CENTER].sort_desc);
	bytes("a");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_NAME &&
	      ui.browsers[CENTER].sort_desc);
	bytes("a");
	check(ui.browsers[CENTER].sort_mode == TF_SORT_NAME &&
	      !ui.browsers[CENTER].sort_desc);

	stop();
}

/* Wait for the copy or move under way, as the program's loop does. */
static void finish_job(void)
{
	while (ui.job.pid > 0)
		tf_ui_job_step(&ui);
	settle();
}

static bool there(const char *name)
{
	char p[PATH_MAX];
	struct stat st;
	snprintf(p, sizeof p, "%s/%s", root, name);
	return lstat(p, &st) == 0;
}

static off_t size_of(const char *name)
{
	char p[PATH_MAX];
	struct stat st;
	snprintf(p, sizeof p, "%s/%s", root, name);
	return lstat(p, &st) == 0 ? st.st_size : -1;
}

static void visit(const char *name)
{
	char p[PATH_MAX + 2];
	snprintf(p, sizeof p, "%s/%s\r", root, name);
	bytes("\033p");
	for (int i = 0; i < 400; i++)
		bytes("\177");
	bytes(p);
}

#define COPY "\003"
#define CUT "\030"
#define PASTE "\026"
#define RENAME "\033OQ"

static void file_actions(void)
{
	make_dir("work");
	make_dir("work/from");
	make_dir("work/to");
	make_text("work/from/one", "one", 1);
	make_text("work/from/two", "two", 3);
	make_text("work/to/two", "other", 1);
	start(NULL);

	/* Copy and paste; the source stays. */
	visit("work/from");
	hover(CENTER, "one");
	bytes(COPY);
	check(shown("Copied one"));
	bytes(PASTE);
	check(shown("already in that folder"));
	visit("work/to");
	bytes(PASTE);
	check(ui.job.pid > 0 && shown("Copying"));
	finish_job();
	check(shown("Copied one") && there("work/to/one"));
	check(there("work/from/one") && strcmp(chosen(CENTER), "one") == 0);

	/* A file is there: No leaves it, Yes replaces it. */
	visit("work/from");
	hover(CENTER, "two");
	bytes(COPY);
	visit("work/to");
	off_t old = size_of("work/to/two");
	bytes(PASTE);
	check(shown("Replace two?") && ui.job.pid == 0);
	bytes("\r"); /* No is marked */
	check(size_of("work/to/two") == old && ui.job.pid == 0);
	bytes(PASTE);
	bytes("y");
	finish_job();
	check(size_of("work/to/two") == size_of("work/from/two"));

	/* Cut and paste moves, and is then spent. */
	hover(CENTER, "one");
	bytes(CUT);
	visit("work");
	bytes(PASTE);
	finish_job();
	check(there("work/one") && !there("work/to/one"));
	bytes(PASTE);
	check(shown("Nothing to paste"));

	/* Rename, from the prompt that starts with the old name. */
	hover(CENTER, "one");
	bytes(RENAME);
	check(shown("Rename: one"));
	bytes("-new\r");
	check(there("work/one-new") && !there("work/one"));
	check(strcmp(chosen(CENTER), "one-new") == 0);
	bytes(RENAME);
	bytes("/x\r");
	check(shown("cannot be empty") && there("work/one-new"));
	bytes("\033");
	bytes(RENAME);
	for (int i = 0; i < 20; i++)
		bytes("\177");
	bytes("from\r");
	check(shown("folder is never replaced") && there("work/one-new"));
	bytes("\033");

	/* Renaming the folder on show goes with it. */
	visit("work/to");
	bytes("\033[Z"); /* to the left column */
	hover(LEFT, "to/");
	bytes(RENAME);
	bytes("o\r");
	check(there("work/too/two") && at("work/too"));

	/* Paste from a right click goes into the folder clicked. */
	make_dir("work/from/sub");
	visit("work/from");
	bytes("\025");
	hover(CENTER, "two");
	bytes(COPY);
	int from, to, row = row_in(CENTER, "sub/");
	edges(CENTER, &from, &to);
	mouse(RIGHT_CLICK, row, from + 3);
	click_on("Paste", LEFT_CLICK);
	finish_job();
	check(there("work/from/sub/two") && shown("Copied two into sub"));
	check(at("work/from"));
	/* A menu closed by Escape names no folder for a later Ctrl+V. */
	row = row_in(CENTER, "sub/");
	mouse(RIGHT_CLICK, row, from + 3);
	bytes("\033");
	bytes(PASTE);
	check(shown("already in that folder") && ui.job.pid == 0);
	/* On a file, it is the folder on show. */
	visit("work");
	row = row_in(CENTER, "one-new");
	edges(CENTER, &from, &to);
	mouse(RIGHT_CLICK, row, from + 3);
	click_on("Paste", LEFT_CLICK);
	finish_job();
	check(there("work/two"));

	/* While a job runs: one at a time, and quitting asks. */
	visit("work/from");
	hover(CENTER, "two");
	bytes(COPY);
	visit("work");
	bytes(PASTE);
	check(ui.job.pid > 0);
	bytes(PASTE);
	check(shown("Wait for the copy"));
	bytes("q");
	check(shown("and quit?") && ui.running);
	bytes("n");
	check(ui.running);
	bytes("\033");
	check(shown("Stop the copy or move?"));
	bytes("y");
	finish_job();
	check(there("work/from/two"));
	stop();
}

#define DELETE "\033[3~"
#define UNDO "\032"

static void compost(void)
{
	char xdg[PATH_MAX];
	snprintf(xdg, sizeof xdg, "%s.xdg", root);
	check(mkdir(xdg, 0700) == 0 || errno == EEXIST);
	check(setenv("XDG_DATA_HOME", xdg, 1) == 0);

	make_dir("garden");
	make_text("garden/leaf.txt", "green leaf", 1);
	make_text("garden/twig.txt", "small twig", 1);

	start(NULL);
	visit("garden");
	hover(CENTER, "leaf.txt");
	/* Delete moves directly to Compost without asking. */
	bytes(DELETE);
	check(!there("garden/leaf.txt"));
	check(shown("Moved leaf.txt to Compost"));

	/* Ctrl+Z restores the most recently composted item immediately. */
	bytes(UNDO);
	check(there("garden/leaf.txt"));
	check(shown("Restored leaf.txt"));

	/* Move both to Compost, open Compost via menu, see From: metadata, restore. */
	hover(CENTER, "leaf.txt");
	bytes(DELETE);
	check(!there("garden/leaf.txt"));

	bytes("\005"); /* Ctrl+E Commands */
	check(shown("Open Compost"));
	click_on("Open Compost", LEFT_CLICK);
	check(shown("leaf.txt"));
	hover(CENTER, "leaf.txt");
	check(shown("From:") && shown("Composted:"));

	/* Name clash on restore: create a new leaf.txt, then restore asks first. */
	make_text("garden/leaf.txt", "replacement", 1);
	bytes(UNDO);
	check(shown("Replace leaf.txt?"));
	bytes("n");
	check(there("garden/leaf.txt") && shown("leaf.txt"));

	bytes(UNDO);
	check(shown("Replace leaf.txt?"));
	bytes("y");
	check(shown("Restored leaf.txt"));
	check(shown("Empty folder"));
	stop();

	char cmd[PATH_MAX * 2];
	snprintf(cmd, sizeof cmd, "rm -rf -- '%s'", xdg);
	check(system(cmd) == 0);
}

static void rebound(void)
{
	start("[bindings]\nquit=Ctrl+X\nsort=j\n");
	bytes("j");
	check(shown("sort: natural") && ui.lists[CENTER].current == 0);
	bytes("\021");
	check(ui.running);
	bytes("\030");
	check(!ui.running);
	stop();
}

int main(void)
{
	check(mkdtemp(root) != NULL);
	make_dir("alpha");
	make_dir("bravo");
	make_dir("charlie");
	make_dir("charlie/deep");
	make_dir(".secret");
	(void)umask(077);
	make_text("charlie/deep/target", "found", 1);
	make_text("notes.md", "a line", 300);
	make_file("image10.png", 0);
	make_file("image2.png", 0);
	make_file("report.pdf", 84000);
	make_file(".hidden", 1);
	make_link("to-file", "charlie/deep/target");
	make_link("to-folder", "charlie");
	make_link("to-nothing", "nowhere");
	for (int i = 0; i < 40; i++) {
		char name[32];
		snprintf(name, sizeof name, "alpha/file%02d", i);
		make_file(name, 0);
	}
	check(setenv("HOME", root, 1) == 0);
	/* Beside the root, not in it: the lists show everything there. */
	char bin[PATH_MAX], search[PATH_MAX * 2];
	snprintf(bin, sizeof bin, "%s.bin", root);
	check(mkdir(bin, 0700) == 0);
	snprintf(search, sizeof search, "%s:/usr/local/bin:/usr/bin:/bin", bin);
	check(setenv("PATH", search, 1) == 0);
	stand_in("");

	columns();
	left_keys();
	center_keys();
	right_column();
	pointer();
	other_clicks();
	opening();
	unreadable();
	table_and_sort();
	rebound();
	file_actions();
	compost();

	char command[PATH_MAX * 2];
	snprintf(command, sizeof command, "rm -rf -- '%s' '%s.bin'", root, root);
	check(system(command) == 0);
	puts("test_ui: ok");
	return 0;
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Every task by keyboard and every control by mouse: terminal bytes go
 * into a screen drawn in memory, and the checks read its cells.
 */
#include "ui.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define ROWS 20
#define COLS 80

static struct tf_ui ui;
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
	check_at(tf_ui_draw(&ui) == 0, __LINE__, "draw");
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
	char seq[32];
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

/* The current pane's row under the cursor. */
static const char *current(void)
{
	const struct tf_browser_entry *e = tf_browser_get(
		ui.active ? &ui.current_browser : &ui.parent_browser,
		ui.lists[ui.active].current);
	return e ? e->name : "";
}

static bool at(const char *rel)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s%s%s", root, *rel ? "/" : "", rel);
	return strcmp(ui.current_browser.path, path) == 0;
}

static void make_dir(const char *name)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/%s", root, name);
	check(mkdir(path, 0700) == 0);
}

static void make_file(const char *name, size_t size)
{
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/%s", root, name);
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	check(fd >= 0 && ftruncate(fd, (off_t)size) == 0 && close(fd) == 0);
}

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
	tf_ui_init(&ui, tui, actions, &cfg, root);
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

static void keyboard(void)
{
	start(NULL);
	/* What is on the screen. */
	check(column(0, "tam-file") == 1 && column(0, root) > 0);
	check(shown("> alpha/") && shown("bravo/") && shown("image2.png"));
	check(row_of("../") == 1 && row_of("> alpha/") == 2);
	check(!shown("/alpha/"));
	check(!shown(".hidden"));
	check(shown("1/6   sort: name"));
	check(shown("Ctrl+G Help") && shown("Ctrl+E Commands") &&
	      shown("v" TAM_FILE_VERSION));
	/* The parent pane stands on the directory shown. */
	check(strcmp(tf_browser_get(&ui.parent_browser,
	             ui.lists[0].current)->name, strrchr(root, '/') + 1) == 0);

	/* Moving. */
	bytes("j");
	check(strcmp(current(), "bravo") == 0);
	bytes("k");
	check(strcmp(current(), "alpha") == 0);
	bytes("\033[B\033[B");
	check(ui.lists[1].current == 3);
	bytes("\033[A");
	check(ui.lists[1].current == 2);
	bytes("G");
	check(ui.lists[1].current == 6);
	bytes("gg");
	check(ui.lists[1].current == 0);
	check(shown("> ../") && shown("0/6   sort: name"));
	bytes("\033[F");
	check(ui.lists[1].current == 6);
	bytes("\033[H");
	check(ui.lists[1].current == 0);
	bytes(" ");
	check(ui.lists[1].current == 6);
	bytes("b");
	check(ui.lists[1].current == 0);
	bytes("\033[6~");
	check(ui.lists[1].current == 6);
	bytes("\033[5~");
	check(ui.lists[1].current == 0);

	/* Panes. */
	bytes("\033[D");
	check(ui.active == 0);
	bytes("\033[C");
	check(ui.active == 1);
	bytes("\t");
	check(ui.active == 0);
	bytes("\033[Z");
	check(ui.active == 1);

	/* Into and out of directories, and back. */
	bytes("jl");
	check(at("alpha") && shown("file00") && shown("1/40"));
	bytes("h");
	check(at(""));
	bytes("-");
	check(at("alpha"));
	bytes("-");
	check(at(""));
	bytes("\r");
	check(at("alpha"));
	bytes("\017"); /* Ctrl+O on a file says what it cannot do */
	check(shown("Opening files is not available yet"));
	bytes("~");
	check(at(""));

	/* A long list scrolls with the cursor. */
	bytes("\r");
	bytes("G");
	check(shown("> file39") && !shown("file00"));
	bytes("gg");
	check(shown("> ../") && shown("file00") && !shown("file39"));
	bytes("\033[6~");
	check(ui.lists[1].current == ROWS - 3);
	bytes("h");

	/* Sorting: natural order puts 2 before 10. */
	check(row_of("image10.png") < row_of("image2.png"));
	bytes("\023");
	check(shown("sort: natural"));
	check(row_of("image2.png") < row_of("image10.png"));
	bytes("\023\023\023\023");
	check(shown("sort: name"));

	/* Find narrows as it is typed; Enter keeps it. */
	bytes("/im");
	check(shown("Find: im") && shown("1 of 2") && shown("Enter Keep"));
	check(!shown("bravo/"));
	bytes("\r");
	check(shown("find: im") && shown("1/2"));
	bytes("n");
	check(ui.lists[1].current == 1);
	bytes("n");
	check(ui.lists[1].current == 0);
	bytes("N");
	check(ui.lists[1].current == 1);
	/* It is kept for the folder; Escape restores what was there. */
	bytes("\020");
	bytes(root);
	bytes("/bravo\r");
	bytes("h");
	check(at("") && shown("find: im") && !shown("bravo/"));
	bytes("\006xyz");
	check(shown("Find: xyz") || shown("Find: imxyz"));
	check(shown("no match"));
	bytes("\033");
	check(ui.prompt == TF_PROMPT_NONE);
	/* Erasing the text ends the narrowing. */
	bytes("\006");
	bytes("\177\177\177\177\r");
	check(shown("bravo/"));
	bytes("n");
	check(shown("Nothing to find"));

	/* A path. */
	bytes("\020");
	check(shown("Path: "));
	bytes(root);
	bytes("/bravo\r");
	check(at("bravo") && ui.prompt == TF_PROMPT_NONE);
	bytes("\020nowhere\033");
	check(at("bravo"));
	bytes("\020/no/such/directory\r");
	check(shown("Cannot read this directory") && shown("[ Close ]"));
	bytes("\033");
	check(!shown("Cannot read this directory"));
	bytes("~");

	/* Refresh shows a new file; redraw and Escape keep the screen. */
	make_file("zulu", 5);
	check(!shown("zulu"));
	bytes("\025");
	check(shown("zulu") && shown("Directory view refreshed"));
	bytes("\014");
	check(shown("zulu"));
	bytes("\033");
	check(ui.running);

	/* The preview, then a window too narrow for side panes. */
	bytes("G");
	check(shown("5 bytes, changed today"));
	check(tam_tui_resize(tui, ROWS, 30) == 0);
	settle();
	check(shown("> zulu") && !shown("changed today") && shown("../"));
	check(tam_tui_resize(tui, ROWS, COLS) == 0);
	settle();

	/* Help and the commands. */
	bytes("\007");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_HELP && shown("Help"));
	bytes("\033");
	bytes("\005");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_MENU && shown("Commands"));
	bytes("home\r");
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_NONE && at(""));

	/* Both ways to quit. */
	bytes("q");
	check(!ui.running);
	ui.running = true;
	bytes("\021");
	check(!ui.running);
	stop();
	char path[PATH_MAX];
	snprintf(path, sizeof path, "%s/zulu", root);
	check(unlink(path) == 0);
}

/* ".." opens the folder above, however the list looks. */
static void up_row(void)
{
	start(NULL);
	char above[PATH_MAX], shut[PATH_MAX];
	snprintf(above, sizeof above, "%s", root);
	*strrchr(above, '/') = '\0';

	/* By key: up to it, and Enter or l. */
	bytes("\r");
	check(at("alpha") && shown("> file00"));
	bytes("k");
	check(strcmp(current(), "..") == 0);
	bytes("\r");
	check(at("") && shown("> alpha/"));
	bytes("ggl");
	check(strcmp(ui.current_browser.path, above) == 0);
	/* Entries of "/" say so, in the parent pane too; others do not. */
	if (strcmp(ui.parent_browser.path, "/") == 0)
		check(column(row_of("/dev/"), "/dev/") == 2);
	bytes("-");
	check(at(""));

	/* By mouse: a click moves to it, the next opens it. */
	bytes("\r");
	click_on("../", LEFT_CLICK);
	check(at("alpha") && strcmp(current(), "..") == 0);
	click_on("../", LEFT_CLICK);
	check(at(""));

	/* In an empty folder it is the only row, so Enter goes back up. */
	bytes("j\r");
	check(at("bravo") && shown("> ../") && shown("0/0"));
	bytes("\r");
	check(at(""));

	/* First in every order; a narrowed list leaves it out. */
	for (int i = 0; i < TF_SORT_COUNT; i++) {
		check(strcmp(tf_browser_get(&ui.current_browser, 0)->name,
		             "..") == 0);
		bytes("\023");
		check(strcmp(current(), "..") != 0);
	}
	bytes("/.");
	check(!shown("../") && shown("image2.png"));
	bytes("\033");
	check(shown("../") && shown("> alpha/"));

	/* A folder that cannot be read still has the way out. */
	snprintf(shut, sizeof shut, "%s/bravo", root);
	if (geteuid() != 0) {
		check(chmod(shut, 0) == 0);
		bytes("j\r\033");
		check(at("bravo") && shown("> ../") &&
		      shown("Permission denied"));
		bytes("\r");
		check(at(""));
		check(chmod(shut, 0700) == 0);
	}

	/* The top of the tree has nothing above it. */
	bytes("\020/\r");
	check(strcmp(ui.current_browser.path, "/") == 0 && !shown("../"));
	check(shown("/dev/") && !shown(" dev/"));
	/* So the parent pane is empty, and nothing moves into it. */
	int line = column(1, "\342\224\202");
	check(line > 0);
	for (int r = 1; r < ROWS - 1; r++)
		for (int c = 0; c < line; c++) {
			tam_tui_cell_t cell;
			check(tam_tui_cell(tui, r, c, &cell) &&
			      strcmp(cell.text, " ") == 0);
		}
	bytes("\033[D");
	check(ui.active == 1);
	bytes("\t");
	check(ui.active == 1);
	bytes("\033[Z");
	check(ui.active == 1);
	mouse(LEFT_CLICK, 3, 2);
	check(ui.active == 1 && strcmp(ui.current_browser.path, "/") == 0);
	/* One folder down it is back; going up from it leaves it again. */
	bytes("\020/dev\r\033[D");
	check(ui.active == 0 && column(row_of("> /dev/"), "> /dev/") == 0);
	bytes("h");
	check(ui.active == 1 && strcmp(ui.current_browser.path, "/") == 0);
	stop();
}

static void with_mouse(void)
{
	start(NULL);
	/* A click moves; a click on the current row opens it. */
	click_on("bravo/", LEFT_CLICK);
	check(strcmp(current(), "bravo") == 0 && at(""));
	click_on("bravo/", LEFT_CLICK);
	check(at("bravo"));
	/* The parent pane: the first click moves there, the next opens. */
	click_on("alpha/", LEFT_CLICK);
	check(ui.active == 0 && at("bravo"));
	click_on("alpha/", LEFT_CLICK);
	check(at("alpha"));

	/* The wheel scrolls the list under the pointer. */
	int row = row_of("file05"), col = column(row, "file05");
	mouse(WHEEL_DOWN, row, col);
	check(!shown("file00") && shown("file03"));
	mouse(WHEEL_UP, row, col);
	check(shown("file00"));

	/* A right click opens the row's menu under its name. */
	click_on("file04", RIGHT_CLICK);
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_MENU);
	check(strcmp(current(), "file04") == 0);
	check(row_of(" file04 ") >= 0 && shown("Go to the parent directory"));
	click_on("Go to the parent directory", LEFT_CLICK);
	check(at(""));

	/* A click outside a box closes it. */
	click_on("bravo/", RIGHT_CLICK);
	mouse(LEFT_CLICK, ROWS - 2, 0);
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_NONE && at(""));

	/* The hints. */
	click_on("Ctrl+G Help", LEFT_CLICK);
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_HELP);
	row = row_of("Move up");
	col = column(row, "Move up");
	for (int i = 0; i < 20 && !shown("Quit"); i++)
		mouse(WHEEL_DOWN, row, col);
	check(shown("Quit"));
	mouse(LEFT_CLICK, ROWS - 1, 0);
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_NONE);

	click_on("Ctrl+E Commands", LEFT_CLICK);
	check(tam_tui_modal(tui) == TAM_TUI_MODAL_MENU);
	row = row_of("Type to narrow");
	for (int i = 0; i < 20 && !shown("Quit"); i++)
		mouse(WHEEL_DOWN, row, column(row, "Type to narrow"));
	check(shown("Quit"));

	/* A prompt's two words, and a paste by right click. */
	bytes("\033");
	bytes("/br");
	click_on("Esc Cancel", LEFT_CLICK);
	check(ui.prompt == TF_PROMPT_NONE && shown("alpha/"));
	bytes("/br");
	click_on("Enter Keep", LEFT_CLICK);
	check(ui.prompt == TF_PROMPT_NONE && shown("find: br"));
	bytes("/");
	bytes("\001\030"); /* select all and cut */
	row = row_of("Find:");
	mouse(RIGHT_CLICK, row, column(row, "Find:") + 6);
	check(shown("Find: br"));
	click_on("Enter Keep", LEFT_CLICK);

	/* The button beside an error. */
	bytes("\020/no/such/directory\r");
	click_on("[ Close ]", LEFT_CLICK);
	check(!shown("Cannot read this directory"));
	bytes("~");

	/* Quit from the commands. */
	click_on("Ctrl+E Commands", LEFT_CLICK);
	bytes("quit");
	click_on("Ctrl+Q", LEFT_CLICK);
	check(!ui.running);
	stop();
}

static void rebound(void)
{
	start("[bindings]\nquit=Ctrl+X\nsort=j\n");
	bytes("j");
	check(shown("sort: natural") && strcmp(current(), "alpha") == 0);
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
	make_file("image10.png", 10);
	make_file("image2.png", 2);
	make_file("notes.md", 2150);
	make_file("report.pdf", 84000);
	make_file(".hidden", 1);
	for (int i = 0; i < 40; i++) {
		char name[32];
		snprintf(name, sizeof name, "alpha/file%02d", i);
		make_file(name, 0);
	}
	check(setenv("HOME", root, 1) == 0);

	keyboard();
	up_row();
	with_mouse();
	rebound();

	char command[PATH_MAX + 16];
	snprintf(command, sizeof command, "rm -rf -- '%s'", root);
	check(system(command) == 0);
	puts("test_ui: ok");
	return 0;
}

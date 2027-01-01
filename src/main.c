/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-file: a pure C17 file manager, as text in a terminal or in a window.
 *
 * Exit status: 0 done, 1 a config or runtime error, 2 a usage error.
 */
#include "config.h"
#include "screen.h"
#include "window.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>
#include <tam_ui.h>
#include <tam_uni.h>
#include <tam_tty.h>
#if TAM_VERSION_MAJOR == 0 && TAM_VERSION_MINOR < 64
#error "tam-file needs libtam 0.64.0 or later"
#endif
#include <sys/epoll.h>
#include <unistd.h>

#ifndef TAM_FILE_VERSION
#define TAM_FILE_VERSION "unknown"
#endif

static void usage(FILE *fp)
{
	fprintf(fp,
		"usage: tam-file [--gui | --tui] [-c FILE] [--config-dir DIR] [DIR]\n"
		"\n"
		"Typed in tam-last, it opens a window. In tam-balm, on the console or\n"
		"over SSH it is text in the terminal.\n"
		"\n"
		"Options:\n"
		"  --gui             open a window\n"
		"  --tui             use text; or set tam-file = tui in\n"
		"                    ~/.config/tamlinux/interface.ini\n"
		"  -c, --config FILE use FILE instead of\n"
		"                    $XDG_CONFIG_HOME/tamlinux/tam-file/"
		"tam-file.ini\n"
		"  --config-dir DIR  load all three INI files from DIR\n"
		"  --binds           print the keys in effect, tab-separated\n"
		"  --version         print the version\n"
		"  -h, --help        print this help\n"
			"\n"
			"Folders are on the left, the chosen folder's contents in the\n"
			"center and the chosen file on the right. The pointer and the\n"
			"arrow keys choose; a click on a folder on the left or a file in\n"
			"the center locks it, and another click unlocks it. Ctrl+C\n"
			"copies, Ctrl+X cuts, Ctrl+V pastes, F2 renames, Delete moves\n"
			"to Compost and Ctrl+Z restores.\n");
}

static int parse_args(int argc, char **argv, const char **config_file,
                      const char **config_dir, const char **startup_dir,
                      bool *binds, tam_ui_t *ask)
{
	*config_file = NULL;
	*config_dir = NULL;
	*startup_dir = NULL;
	*binds = false;
	bool have_dir = false;
	for (int i = 1; i < argc; i++) {
		const char *arg = argv[i];
		if (strcmp(arg, "--version") == 0 || strcmp(arg, "-h") == 0 ||
		    strcmp(arg, "--help") == 0)
			continue;
		if (tam_ui_option(arg, ask))
			continue;
		if (strcmp(arg, "--binds") == 0) {
			*binds = true;
			continue;
		}
		if (strcmp(arg, "-c") == 0 || strcmp(arg, "--config") == 0) {
			if (++i >= argc) {
				fprintf(stderr, "tam-file: %s needs a file\n", arg);
				return -1;
			}
			*config_file = argv[i];
			continue;
		}
		if (strcmp(arg, "--config-dir") == 0) {
			if (++i >= argc) {
				fprintf(stderr,
				        "tam-file: --config-dir needs a directory\n");
				return -1;
			}
			*config_dir = argv[i];
			continue;
		}
		if (arg[0] == '-' && arg[1] != '\0') {
			fprintf(stderr, "tam-file: unknown option '%s'\n", arg);
			return -1;
		}
		if (have_dir) {
			fprintf(stderr, "tam-file: only one directory is allowed\n");
			return -1;
		}
		*startup_dir = arg;
		have_dir = true;
	}
	return 0;
}

/* One event, then the screen it leaves, before any more input: clicks and
 * questions are read against what is shown. */
static void reload_keys(struct tf_ui *ui, tam_tui_actions_t *actions)
{
	char err[256];
	if (tam_tui_actions_reload(actions, err, sizeof err) < 0)
		tf_ui_message(ui, err, true);
	else
		tf_ui_message(ui, "Keys reloaded", false);
}

static void handle(struct tf_screen *screen, tam_tui_actions_t *actions,
                   const tam_tui_event_t *ev)
{
	struct tf_ui *ui = screen->ui;
	if (ev->type == TAM_TUI_EVENT_ACTION &&
	    strcmp(ev->action, "reload-keys") == 0)
		reload_keys(ui, actions);
	else
		tf_screen_event(screen, ev);
	if (ui->running)
		(void)tf_screen_draw(screen);
}

/* The terminal watches one descriptor besides itself: an epoll set holding
 * the key files' watch and the job under way. */
static void add_watch(int set, int fd)
{
	struct epoll_event event = { .events = EPOLLIN, .data.fd = fd };
	if (set >= 0 && fd >= 0)
		(void)epoll_ctl(set, EPOLL_CTL_ADD, fd, &event);
}

static int run(struct tf_screen *screen, tam_tty_t *tty, tam_tui_actions_t *actions,
               int keys_fd, int set)
{
	struct tf_ui *ui = screen->ui;
	unsigned char buf[512];
	while (ui->running) {
		/* Closing a job's pipe takes it out of the set; adding one that
		 * is there already does nothing. */
		add_watch(set, tf_ui_job_fd(ui));
		bool loading = tf_ui_loading(ui);
		/* 50 ms is how a lone Escape is told from a key sequence. */
		int timeout = tam_tui_waiting(screen->tui) ? 50 : loading ? 0 : -1;
		int n = tam_tty_read(tty, buf, sizeof buf, timeout);
		tam_tui_event_t ev;
		if (n == 0) {
			if (timeout == 50)
				while (ui->running &&
				       tam_tui_timeout(screen->tui, &ev) == 1)
					handle(screen, actions, &ev);
			if (loading) {
				tf_ui_step(ui);
				(void)tf_screen_draw(screen);
			}
			continue;
		}
		if (n == TAM_TTY_EOF)
			break;
		if (n == TAM_TTY_WOKEN) {
			if (keys_fd >= 0 &&
			    tam_tui_keys_signaled(actions, keys_fd))
				reload_keys(ui, actions);
			tf_ui_job_step(ui);
			(void)tf_screen_draw(screen);
			continue;
		}
		if (n == TAM_TTY_RESIZED) {
			int rows, cols;
			(void)tam_tty_size(tty, &rows, &cols);
			(void)tam_tui_resize(screen->tui, rows, cols);
			(void)tf_screen_draw(screen);
			continue;
		}
		if (n < 0) {
			if (errno == EINTR)
				continue;
			fprintf(stderr, "tam-file: terminal read: %s\n",
			        strerror(errno));
			return 1;
		}
		size_t off = 0;
		while (off < (size_t)n && ui->running) {
			int took = tam_tui_feed(screen->tui, buf + off,
			                        (size_t)n - off);
			if (took <= 0)
				break;
			off += (size_t)took;
			while (ui->running && tam_tui_next(screen->tui, &ev) == 1)
				handle(screen, actions, &ev);
		}
		if (tf_ui_loading(ui)) {
			tf_ui_step(ui);
			(void)tf_screen_draw(screen);
		}
	}
	return 0;
}

static bool early_exit(int argc, char **argv)
{
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--version") == 0) {
			printf("%s\n", TAM_FILE_VERSION);
			return true;
		}
		if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
			usage(stdout);
			return true;
		}
	}
	return false;
}

int main(int argc, char **argv)
{
	if (early_exit(argc, argv))
		return 0;
	const char *config_file = NULL;
	const char *config_dir_override = NULL;
	const char *startup_dir = NULL;
	bool binds = false;
	tam_ui_t ask = TAM_UI_AUTO;
	if (parse_args(argc, argv, &config_file, &config_dir_override,
	               &startup_dir, &binds, &ask) < 0) {
		usage(stderr);
		return 2;
	}
	if (tam_install_guard("tam-file") != 0)
		return 1;
	(void)tam_locale_init();

	struct tf_config cfg;
	tf_config_init(&cfg);
	char *xdg_config_dir = config_dir_override ? NULL :
		tam_xdg_path(TAM_XDG_CONFIG, "tam-file", NULL, false);
	const char *config_dir = config_dir_override ? config_dir_override :
		xdg_config_dir;
	char err[256] = { 0 };
	if (!config_dir || tf_config_load(&cfg, config_dir, config_file,
	                                  config_file != NULL,
	                                  err, sizeof err) < 0) {
		if (!*err)
			snprintf(err, sizeof err, "cannot find the config directory");
		fprintf(stderr, "tam-file: %s\n", err);
		free(xdg_config_dir);
		tf_config_free(&cfg);
		return 1;
	}
	free(xdg_config_dir);

	char key_err[256];
	tam_tui_actions_t *actions = tf_actions_new(&cfg, true, key_err,
	                                            sizeof key_err);
	if (!actions) {
		fprintf(stderr, "tam-file: %s\n", key_err);
		tf_config_free(&cfg);
		return 1;
	}
	if (binds) {
		if (*key_err)
			fprintf(stderr, "tam-file: %s\n", key_err);
		int failed = tf_binds_print(actions, stdout) < 0 ||
		             fflush(stdout) != 0;
		tam_tui_actions_free(actions);
		tf_config_free(&cfg);
		return failed;
	}

	char cwd[PATH_MAX];
	if (!startup_dir && !cfg.startup_dir) {
		if (!getcwd(cwd, sizeof cwd)) {
			fprintf(stderr, "tam-file: cannot find the current directory: %s\n",
			        strerror(errno));
			tam_tui_actions_free(actions);
			tf_config_free(&cfg);
			return 1;
		}
		startup_dir = cwd;
	} else if (!startup_dir) {
		startup_dir = cfg.startup_dir;
	}

	char why[256] = "";
	const tam_ui_where_t where = {
		.program = "tam-file", .ask = ask,
		.in_tty = isatty(STDIN_FILENO) != 0,
		.out_tty = isatty(STDOUT_FILENO) != 0
	};
	tam_ui_t face = tam_ui_choose(&where, NULL, why, sizeof why);
	if (*why && !*key_err)
		snprintf(key_err, sizeof key_err, "%s", why);
	if (face == TAM_UI_GUI) {
		int code = tf_window_run(&cfg, actions, startup_dir, key_err, why,
		                         sizeof why);
		if (code != TF_NO_WINDOW) {
			tf_config_free(&cfg);
			return code;
		}
		/* Text will do when there is a terminal for it. */
		if (!where.in_tty || !where.out_tty) {
			fprintf(stderr, "tam-file: cannot open a window: %s\n", why);
			tam_tui_actions_free(actions);
			tf_config_free(&cfg);
			return 1;
		}
		if (!*key_err)
			snprintf(key_err, sizeof key_err,
			         "Cannot open a window: %.220s", why);
	}

	tam_tty_t tty;
	tam_tui_t *tui = NULL;
	if (tam_tty_open(&tty, STDIN_FILENO, STDOUT_FILENO) == 0) {
		if (tty.interactive)
			(void)tam_tty_watch_resize(&tty);
		const tam_tui_options_t options = { .tty = &tty };
		tui = tam_tui_open(&options);
	}
	if (!tui) {
		fprintf(stderr, "tam-file: cannot open the terminal\n");
		tam_tui_actions_free(actions);
		tf_config_free(&cfg);
		return 1;
	}

	static struct tf_ui ui;
	static struct tf_screen screen;
	tf_ui_init(&ui, &cfg, startup_dir);
	tf_screen_open(&screen, &ui, tui, actions);
	if (*key_err)
		tf_ui_message(&ui, key_err, true);
	tf_ui_step(&ui);
	(void)tf_screen_draw(&screen);
	/* Without a watch, Commands still has Reload keys. */
	int keys_fd = tam_tui_keys_watch(actions);
	int set = epoll_create1(EPOLL_CLOEXEC);
	add_watch(set, keys_fd);
	tam_tty_watch_fd(&tty, set);
	int status = run(&screen, &tty, actions, keys_fd, set);
	tam_tty_watch_fd(&tty, -1);
	if (set >= 0)
		close(set);
	if (keys_fd >= 0)
		close(keys_fd);

	tf_screen_close(&screen);
	tf_ui_close(&ui);
	tam_tui_close(tui);
	tam_tui_actions_free(actions);
	tf_config_free(&cfg);
	return status;
}

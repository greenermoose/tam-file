/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-file: a pure C17 terminal file manager, PH01 shell.
 *
 * Exit status: 0 done, 1 a config or runtime error, 2 a usage error.
 */
#include "binds.h"
#include "config.h"
#include "ui.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>
#include <tam_uni.h>
/* Built and tested against libtam 0.20.7 (libtam work/W36). */
#if TAM_VERSION_MAJOR == 0 && (TAM_VERSION_MINOR < 20 || \
    (TAM_VERSION_MINOR == 20 && TAM_VERSION_PATCH < 7))
#error "tam-file needs libtam 0.20.7 or later"
#endif
#include <unistd.h>

#ifndef TAM_FILE_VERSION
#define TAM_FILE_VERSION "unknown"
#endif

static void usage(FILE *fp)
{
	fprintf(fp,
		"usage: tam-file [-c FILE] [--config-dir DIR] [DIR]\n"
		"\n"
		"Options:\n"
		"  -c, --config FILE use FILE instead of\n"
		"                    $XDG_CONFIG_HOME/tamlinux/tam-file/"
		"tam-file.ini\n"
		"  --config-dir DIR  load all three INI files from DIR\n"
		"  --binds           print the keys in effect, tab-separated\n"
		"  --version         print the version\n"
		"  -h, --help        print this help\n"
			"\n"
			"Directory browsing is incremental. Ctrl+S cycles sorting;\n"
			"Ctrl+F filters entries. Openers and file operations arrive\n"
			"in later versions.\n");
}

static int parse_args(int argc, char **argv, const char **config_file,
                      const char **config_dir, const char **startup_dir,
                      bool *binds)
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
	if (parse_args(argc, argv, &config_file, &config_dir_override,
	               &startup_dir, &binds) < 0) {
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

	if (binds) {
		tf_binds_print(&cfg, stdout);
		tf_config_free(&cfg);
		return fflush(stdout) == 0 ? 0 : 1;
	}

	char cwd[PATH_MAX];
	if (!startup_dir && !cfg.startup_dir) {
		if (!getcwd(cwd, sizeof cwd)) {
			fprintf(stderr, "tam-file: cannot find the current directory: %s\n",
			        strerror(errno));
			tf_config_free(&cfg);
			return 1;
		}
		startup_dir = cwd;
	} else if (!startup_dir) {
		startup_dir = cfg.startup_dir;
	}

	tam_tty_t tty;
	if (tam_tty_open(&tty, STDIN_FILENO, STDOUT_FILENO) < 0) {
		fprintf(stderr, "tam-file: cannot open the terminal\n");
		tf_config_free(&cfg);
		return 1;
	}
	(void)tam_tty_install_restore(&tty);
	if (tty.interactive)
		(void)tam_tty_watch_resize(&tty);
	(void)tam_tty_alt_screen(&tty, true);
	(void)tam_tty_raw(&tty, true);
	(void)tam_tty_cursor_visible(&tty, false);

	struct tf_ui ui;
	tf_ui_init(&ui, &tty, &cfg, startup_dir);
	tf_ui_step(&ui);

	tam_key_parser_t keys;
	tam_key_init(&keys);
	unsigned char buf[512];
	bool need_draw = true;
	bool clear_screen = true;
	int status = 0;

	while (ui.running) {
		bool before_complete = ui.parent_browser.complete &&
		                       ui.current_browser.complete;
		if (!before_complete) {
			tf_ui_step(&ui);
			need_draw = true;
		}
		if (need_draw) {
			tf_ui_draw(&ui, clear_screen);
			need_draw = false;
			clear_screen = false;
		}
		int timeout = tam_key_pending(&keys) > 0 ? 50 : -1;
		int n = tam_tty_read(&tty, buf, sizeof buf, timeout);
		if (n == 0) {
			tam_key_event_t ev;
			while (tam_key_timeout(&keys, &ev) == 1) {
				tf_ui_key(&ui, &ev);
				need_draw = true;
				if (!ui.running)
					break;
			}
			continue;
		}
		if (n == TAM_TTY_EOF)
			break;
		if (n == TAM_TTY_RESIZED) {
			tf_ui_resize(&ui);
			need_draw = true;
			clear_screen = true;
			continue;
		}
		if (n < 0) {
			if (errno != EINTR) {
				fprintf(stderr, "tam-file: terminal read: %s\n",
				        strerror(errno));
				status = 1;
				break;
			}
			continue;
		}

		size_t off = 0;
		while (off < (size_t)n && ui.running) {
			int took = tam_key_feed(&keys, buf + off, (size_t)n - off);
			if (took <= 0)
				break;
			off += (size_t)took;
			tam_key_event_t ev;
			while (tam_key_next(&keys, &ev) == 1) {
				tf_ui_key(&ui, &ev);
				need_draw = true;
				if (!ui.running)
					break;
			}
		}
	}

	(void)tam_tty_cursor_visible(&tty, true);
	(void)tam_tty_alt_screen(&tty, false);
	tam_tty_close(&tty);
	tf_browser_cancel(&ui.parent_browser);
	tf_browser_cancel(&ui.current_browser);
	tf_config_free(&cfg);
	return status;
}

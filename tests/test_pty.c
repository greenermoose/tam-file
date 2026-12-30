/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The built program in a pseudo-terminal: keys and mouse reports in, the
 * screen's bytes out, a new window size, a file opened by another program,
 * and the terminal put back.
 */
#define _XOPEN_SOURCE 700

#include <tam_tui.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

static int master = -1;
static pid_t child;
static char seen[1 << 18];
static size_t seen_len;

static void fail(const char *what)
{
	fprintf(stderr, "test_pty: %s\n", what);
	for (size_t i = 0; i < seen_len; i++)
		fputc(seen[i] == 27 ? '^' : seen[i], stderr);
	fputc('\n', stderr);
	if (child > 0)
		kill(child, SIGKILL);
	exit(1);
}

/* Read until `want` has arrived. The limit only ends a failed run. */
static void expect(const char *want)
{
	for (;;) {
		if (strstr(seen, want))
			return;
		struct pollfd p = { .fd = master, .events = POLLIN };
		if (poll(&p, 1, 10000) <= 0)
			fail(want);
		if (seen_len + 4096 >= sizeof seen)
			fail("too much output");
		ssize_t n = read(master, seen + seen_len,
		                 sizeof seen - 1 - seen_len);
		if (n <= 0)
			fail(want);
		for (ssize_t i = 0; i < n; i++)
			if (seen[seen_len + i] == '\0')
				seen[seen_len + i] = ' ';
		seen_len += (size_t)n;
		seen[seen_len] = '\0';
	}
}

static void forget(void)
{
	seen_len = 0;
	seen[0] = '\0';
}

static void type(const char *bytes)
{
	forget();
	if (write(master, bytes, strlen(bytes)) != (ssize_t)strlen(bytes))
		fail("write");
}

/* A stand-in for tam-open: it says so and waits for a line. */
static void stand_in(const char *dir)
{
	char path[PATH_MAX], search[PATH_MAX + 64];
	snprintf(path, sizeof path, "%s/.bin", dir);
	if (mkdir(path, 0700) != 0)
		fail("mkdir");
	snprintf(search, sizeof search, "%s:/usr/local/bin:/usr/bin:/bin", path);
	setenv("PATH", search, 1);
	snprintf(path, sizeof path, "%s/.bin/tam-open", dir);
	FILE *f = fopen(path, "w");
	if (!f || fputs("#!/bin/sh\necho \"OPENED ${2##*/}\"\nread -r line\n"
	                "echo \"READ $line\"\n", f) < 0 ||
	    fclose(f) != 0 || chmod(path, 0700) != 0)
		fail("cannot write the stand-in");
}

int main(int argc, char **argv)
{
	if (argc != 2)
		return 2;
	char dir[] = "/tmp/tam-file-pty-XXXXXX";
	if (!mkdtemp(dir))
		return 1;
	char path[PATH_MAX], inner[PATH_MAX], config[PATH_MAX];
	snprintf(path, sizeof path, "%s/AAAA", dir);
	if (mkdir(path, 0700) != 0)
		return 1;
	snprintf(path, sizeof path, "%s/QQQQ", dir);
	if (mkdir(path, 0700) != 0)
		return 1;
	snprintf(inner, sizeof inner, "%s/QQQQ/ZEBRA", dir);
	int fd = open(inner, O_WRONLY | O_CREAT, 0600);
	if (fd < 0 || close(fd) != 0)
		return 1;
	snprintf(config, sizeof config, "%s/.config", dir);
	stand_in(dir);
	setenv("XDG_CONFIG_HOME", config, 1);
	setenv("XDG_RUNTIME_DIR", dir, 1);
	setenv("TERM", "xterm-256color", 1);
	setenv("LC_ALL", "C.UTF-8", 1);

	master = posix_openpt(O_RDWR | O_NOCTTY);
	if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0)
		fail("cannot open a pseudo-terminal");
	int slave = open(ptsname(master), O_RDWR | O_NOCTTY);
	struct winsize size = { .ws_row = 20, .ws_col = 80 };
	struct termios before, after;
	if (slave < 0 || ioctl(slave, TIOCSWINSZ, &size) != 0 ||
	    tcgetattr(slave, &before) != 0)
		fail("cannot set up the terminal");

	child = fork();
	if (child == 0) {
		setsid();
		int tty = open(ptsname(master), O_RDWR);
		if (tty < 0)
			_exit(127);
		(void)ioctl(tty, TIOCSCTTY, 0);
		dup2(tty, 0);
		dup2(tty, 1);
		dup2(tty, 2);
		close(master);
		execl(argv[1], argv[1], dir, (char *)NULL);
		_exit(127);
	}

	expect("Ctrl+E Commands");
	expect("\033[?1049h");
	expect("\033[?1000h");
	expect("\033[?1003h");
	expect("QQQQ/");
	/* The pointer chooses QQQQ in the center (row 4 below the header) and
	 * a click moves into it; then a click on ".." on the left goes up. */
	type("\033[<35;25;4M");
	expect("> QQQQ/");
	type("\033[<0;25;4M\033[<0;25;4m");
	expect("ZEBRA");
	type("\033[<35;5;2M");
	expect("> ..");
	type("\033[<0;5;2M\033[<0;5;2m");
	expect("tam-file-pty");
	type("\t");
	expect("> AAAA/");
	/* A lone Escape, which the program tells from a sequence. */
	type("/QQ");
	expect("Find:");
	type("\033");
	expect("sort:");

	/* Opening a file. The other program gets the terminal as a shell would
	 * give it, and the window changes size while it runs. */
	type("\033[<35;25;4M");
	expect("> QQQQ/");
	type("\r");
	expect("> ZEBRA");
	type("\r");
	expect("\033[?1003l");
	expect("\033[?1049l");
	expect("OPENED ZEBRA");
	struct termios lent;
	if (tcgetattr(slave, &lent) != 0 || lent.c_lflag != before.c_lflag ||
	    lent.c_iflag != before.c_iflag || lent.c_oflag != before.c_oflag)
		fail("the terminal was not lent as it was found");
	size.ws_row = 24;
	if (ioctl(slave, TIOCSWINSZ, &size) != 0 || kill(child, SIGWINCH) != 0)
		fail("cannot resize");
	type("a line\n");
	expect("READ a line");
	expect("\033[?1049h");
	expect("\033[?1003h");
	expect("\033[24;"); /* the new bottom row */
	expect("> ZEBRA");
	/* Ctrl+C ends the other program only. */
	type("\r");
	expect("OPENED ZEBRA");
	type("\003");
	expect("\033[?1049h");
	expect("status 130");
	expect("> ZEBRA");
	type("\014"); /* any action takes the message away */
	expect("Ctrl+E Commands");

	forget();
	size.ws_col = 100;
	if (ioctl(slave, TIOCSWINSZ, &size) != 0 || kill(child, SIGWINCH) != 0)
		fail("cannot resize");
	expect("Ctrl+E Commands");

	/* Copy a file into another folder: the end of the job wakes the
	 * program without a key. */
	type("\003");
	expect("Copied ZEBRA");
	char into[PATH_MAX + 16];
	snprintf(into, sizeof into, "\033p\025%s/AAAA\r", dir);
	type(into);
	expect("Empty folder");
	type("\026");
	expect("> ZEBRA"); /* the pasted file, chosen */
	snprintf(inner, sizeof inner, "%s/AAAA/ZEBRA", dir);
	if (access(inner, F_OK) != 0)
		fail("nothing was pasted");

	/* A running tam-file takes a new key when told to reload. */
	char file[PATH_MAX + 64];
	snprintf(file, sizeof file, "%s/tamlinux", config);
	(void)mkdir(config, 0700);
	(void)mkdir(file, 0700);
	snprintf(file, sizeof file, "%s/tamlinux/keys", config);
	(void)mkdir(file, 0700);
	snprintf(file, sizeof file, "%s/tamlinux/keys/tam-file.keys", config);
	FILE *keys = fopen(file, "w");
	if (!keys || fputs("include standard\nunbind any q\nbind tam-file z quit\n",
	                   keys) < 0 || fclose(keys) != 0)
		fail("cannot write a key file");
	forget();
	if (tam_tui_keys_signal("tam-file") != 0)
		fail("cannot signal a reload");
	expect("reloaded");

	type("z");
	expect("\033[?1049l");
	expect("\033[?1003l");
	expect("\033[?1000l");
	int status = 0;
	if (waitpid(child, &status, 0) != child || !WIFEXITED(status) ||
	    WEXITSTATUS(status) != 0)
		fail("did not exit cleanly");
	if (tcgetattr(slave, &after) != 0 ||
	    before.c_lflag != after.c_lflag ||
	    before.c_iflag != after.c_iflag ||
	    before.c_oflag != after.c_oflag)
		fail("the terminal was not put back");

	close(slave);
	close(master);
	char command[PATH_MAX + 16];
	snprintf(command, sizeof command, "rm -rf -- '%s'", dir);
	if (system(command) != 0)
		return 1;
	puts("test_pty: ok");
	return 0;
}

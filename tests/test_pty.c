/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The built program in a pseudo-terminal: keys and mouse reports in, the
 * screen's bytes out, a new window size, and the terminal put back.
 */
#define _XOPEN_SOURCE 700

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
	setenv("XDG_CONFIG_HOME", config, 1);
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
	/* The pointer chooses QQQQ in the center and a click moves into it;
	 * then a click on ".." on the left goes up again. */
	type("\033[<35;25;3M");
	expect("> QQQQ/");
	type("\033[<0;25;3M\033[<0;25;3m");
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

	forget();
	size.ws_col = 100;
	if (ioctl(slave, TIOCSWINSZ, &size) != 0 || kill(child, SIGWINCH) != 0)
		fail("cannot resize");
	expect("Ctrl+E Commands");

	type("q");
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

/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The right column: what it says of each kind of file, and what it never
 * reads. */
#include "preview.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static struct tf_preview p;
static char dir[] = "/tmp/tam-file-preview-XXXXXX";

#define check(ok) check_at((ok), __LINE__, #ok)

static void check_at(bool ok, int line, const char *what)
{
	if (ok)
		return;
	fprintf(stderr, "test_preview: line %d: %s\n  %s | %s | %s | %s\n",
	        line, what, p.about, p.permissions, p.note, p.place);
	exit(1);
}

static void path_of(const char *name, char out[PATH_MAX])
{
	snprintf(out, PATH_MAX, "%s/%s", dir, name);
}

static void make(const char *name, const char *text, size_t len, int times)
{
	char path[PATH_MAX];
	path_of(name, path);
	FILE *f = fopen(path, "w");
	check(f != NULL);
	for (int i = 0; i < times; i++)
		check(fwrite(text, 1, len, f) == len);
	check(fclose(f) == 0);
}

static void show(const char *where, const char *name)
{
	tf_preview_show(&p, where, name);
	while (p.loading)
		tf_preview_step(&p);
}

static bool line_is(size_t i, const char *want)
{
	size_t len;
	const char *s = tf_preview_line(&p, i, &len);
	return len == strlen(want) && memcmp(s, want, len) == 0;
}

int main(void)
{
	char path[PATH_MAX];
	check(mkdtemp(dir) != NULL);

	/* Lines, with and without an end, and those of other systems. */
	make("text", "one\r\n\ntwo\n", 10, 1);
	show(dir, "text");
	check(tf_preview_count(&p) == 3 && line_is(0, "one") && line_is(1, "") &&
	      line_is(2, "two") && strcmp(p.about, "10 bytes, changed today") == 0);
	make("open", "a\nb", 3, 1);
	show(dir, "open");
	check(tf_preview_count(&p) == 2 && line_is(1, "b") && !p.more);
	make("newline", "\n", 1, 1);
	show(dir, "newline");
	check(tf_preview_count(&p) == 1 && line_is(0, ""));

	/* Exactly the limit, and past it. */
	make("limit", "0123456789abcde\n", 16, TF_PREVIEW_MAX / 16);
	show(dir, "limit");
	check(tf_preview_count(&p) == TF_PREVIEW_MAX / 16 && !p.more);
	make("large", "0123456789abcde\n", 16, TF_PREVIEW_MAX / 16 + 100);
	show(dir, "large");
	check(tf_preview_count(&p) == TF_PREVIEW_MAX / 16 + 1);
	check(line_is(TF_PREVIEW_MAX / 16, "(the first 1 MiB is shown)"));
	/* Moving on while it is read closes it. */
	tf_preview_show(&p, dir, "large");
	tf_preview_step(&p);
	check(p.loading);
	show(dir, "open");
	check(tf_preview_count(&p) == 2);

	/* A zero byte late in a file still says that it is not text. */
	make("binary", "0123456789abcde\n", 16, 8192);
	path_of("binary", path);
	FILE *f = fopen(path, "a");
	check(f && fputc('\0', f) == 0 && fclose(f) == 0);
	show(dir, "binary");
	check(tf_preview_count(&p) == 0 && strstr(p.note, "Not text") && !p.error);
	make("empty", "", 0, 1);
	show(dir, "empty");
	check(strcmp(p.note, "Empty file") == 0);

	/* A pipe nobody writes to must not stop the program. */
	path_of("pipe", path);
	check(mkfifo(path, 0600) == 0);
	show(dir, "pipe");
	check(strncmp(p.about, "Pipe, ", 6) == 0 && tf_preview_count(&p) == 0);
	/* Nor is a device or a file of the kernel's read. */
	show("/dev", "zero");
	check(strncmp(p.about, "Device, ", 8) == 0 && tf_preview_count(&p) == 0);
	if (access("/proc/uptime", R_OK) == 0) {
		show("/proc", "uptime");
		check(strstr(p.note, "kernel") && tf_preview_count(&p) == 0);
	}

	/* Folders, links and what is gone or closed to us. */
	show("/", "usr");
	check(strncmp(p.about, "Folder, ", 8) == 0 && !*p.note);
	path_of("good", path);
	check(symlink("text", path) == 0);
	show(dir, "good");
	path_of("text", path);
	check(!*p.note && strstr(p.place, "/text") && tf_preview_count(&p) == 0);
	check(strcmp(p.permissions, "rwx rwx rwx") == 0 && *p.user && *p.group);
	path_of("round", path);
	check(symlink("round", path) == 0);
	show(dir, "round");
	check(p.error && strcmp(p.place, "round") == 0);
	show(dir, "gone");
	check(p.error && strstr(p.note, "No such file"));
	if (geteuid() != 0) {
		path_of("text", path);
		check(chmod(path, 0) == 0);
		show(dir, "text");
		check(p.error && strstr(p.note, "denied") &&
		      strcmp(p.permissions, "--- --- ---") == 0);
	}
	tf_preview_close(&p);
	check(!*p.path && tf_preview_count(&p) == 0);

	static const char *const names[] = { "text", "open", "newline", "limit",
		"large", "binary", "empty", "pipe", "good", "round" };
	for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
		path_of(names[i], path);
		check(unlink(path) == 0);
	}
	check(rmdir(dir) == 0);
	puts("test_preview: ok");
	return 0;
}

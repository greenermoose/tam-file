/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Unit tests for the incremental recursive finder. */
#define _DEFAULT_SOURCE
#include "find.h"

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int checks, failed;
#define check(ok) check_at((ok), __LINE__, #ok)

static void check_at(bool ok, int line, const char *expr)
{
	checks++;
	if (!ok) {
		failed++;
		fprintf(stderr, "test_find: line %d: %s\n", line, expr);
	}
}

static void mk_dir(const char *path)
{
	if (mkdir(path, 0700) != 0) {
		perror(path);
		exit(2);
	}
}

static void mk_file(const char *path)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0) {
		perror(path);
		exit(2);
	}
	close(fd);
}

static void rm_rf(const char *root)
{
	char cmd[PATH_MAX + 32];
	snprintf(cmd, sizeof cmd, "rm -rf '%s'", root);
	(void)system(cmd);
}

static void drain(struct tf_find *f)
{
	while (f->loading)
		(void)tf_find_step(f, 8);
}

int main(void)
{
	char root[] = "/tmp/tam-file-find-XXXXXX";
	if (!mkdtemp(root))
		return 2;

	char d1[PATH_MAX], d2[PATH_MAX], hidden[PATH_MAX];
	char f1[PATH_MAX], f2[PATH_MAX], f3[PATH_MAX], fh[PATH_MAX], linkp[PATH_MAX];
	snprintf(d1, sizeof d1, "%s/src", root);
	snprintf(d2, sizeof d2, "%s/docs", root);
	snprintf(hidden, sizeof hidden, "%s/.hidden", root);
	snprintf(f1, sizeof f1, "%s/src/Main.c", root);
	snprintf(f2, sizeof f2, "%s/src/helper.h", root);
	snprintf(f3, sizeof f3, "%s/docs/readme.md", root);
	snprintf(fh, sizeof fh, "%s/.hidden/Main.c", root);
	snprintf(linkp, sizeof linkp, "%s/src/loop", root);

	mk_dir(d1);
	mk_dir(d2);
	mk_dir(hidden);
	mk_file(f1);
	mk_file(f2);
	mk_file(f3);
	mk_file(fh);
	check(symlink(root, linkp) == 0); /* symlink cycle guard */

	struct tf_find f;
	tf_find_init(&f);

	/* Literal case-insensitive search, hidden skipped */
	check(tf_find_start(&f, root, "main", false, false) == 0);
	drain(&f);
	check(f.complete && !f.truncated && f.error[0] == '\0');
	check(f.count == 1);
	check(strcmp(tf_find_get(&f, 0)->rel, "src/Main.c") == 0);

	/* Hidden included when requested */
	check(tf_find_start(&f, root, "main", false, true) == 0);
	drain(&f);
	check(f.count == 2);

	/* Scoped to docs subfolder finds nothing for .c */
	check(tf_find_start(&f, d2, ".c", false, false) == 0);
	drain(&f);
	check(f.count == 0);

	/* Relative path matching when query includes '/' */
	check(tf_find_start(&f, root, "docs/read", false, false) == 0);
	drain(&f);
	check(f.count == 1);
	check(strcmp(tf_find_get(&f, 0)->path, f3) == 0);

	/* Regex mode valid */
	check(tf_find_start(&f, root, "\\.(c|h)$", true, false) == 0);
	drain(&f);
	check(f.error[0] == '\0');
	check(f.count == 2);

	check(tf_find_start(&f, root, "main", true, false) == 0);
	drain(&f);
	check(f.count == 1);
	check(tf_find_start(&f, root, ".*main.*", true, false) == 0);
	drain(&f);
	check(f.count == 1);
	check(tf_find_start(&f, root, "*main*", true, false) == -1);
	check(f.error[0] != '\0');
	check(tf_find_start(&f, root, "*main*", false, false) == 0);
	drain(&f);
	check(f.count == 0);
	check(tf_find_start(&f, f3, "read", false, false) == 0);
	drain(&f);
	check(f.complete && f.error[0] != '\0' && f.count == 0);

	/* Regex mode invalid reports error cleanly */
	check(tf_find_start(&f, root, "[", true, false) == -1);
	check(f.complete && f.error[0] != '\0');
	check(f.count == 0);

	/* Truncation cap at TF_FIND_MAX_RESULTS */
	char many[PATH_MAX];
	snprintf(many, sizeof many, "%s/many", root);
	mk_dir(many);
	for (int i = 0; i < TF_FIND_MAX_RESULTS + 20; i++) {
		char p[PATH_MAX + 32];
		snprintf(p, sizeof p, "%s/item_%04d.txt", many, i);
		mk_file(p);
	}
	check(tf_find_start(&f, many, "item_", false, false) == 0);
	drain(&f);
	check(f.truncated);
	check(f.count == TF_FIND_MAX_RESULTS);

	/* Clear resets cleanly */
	tf_find_clear(&f);
	check(f.count == 0 && !f.loading && f.error[0] == '\0');

	tf_find_free(&f);
	rm_rf(root);

	printf("test_find: %d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}

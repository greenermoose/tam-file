/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Compost (FreeDesktop Trash) delete and restore: round-trips, special
 * characters, name clashes in Compost and on restore, missing parent folders,
 * cross-filesystem moves, interruption safety, and refusals.
 */
#define _GNU_SOURCE
#include "trash.h"

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <tam.h>
#include <unistd.h>

static char root[PATH_MAX], xdg[PATH_MAX], other[PATH_MAX];

static void path(char out[PATH_MAX], const char *base, const char *rel)
{
	assert(snprintf(out, PATH_MAX, "%s/%s", base, rel) < PATH_MAX);
}

static void shell(const char *fmt, const char *a, const char *b)
{
	char cmd[PATH_MAX * 3];
	snprintf(cmd, sizeof cmd, fmt, a, b);
	assert(system(cmd) == 0);
}

static void write_text(const char *file, const char *text)
{
	FILE *f = fopen(file, "w");
	assert(f);
	assert(fputs(text, f) != EOF);
	assert(fclose(f) == 0);
}

static bool exists(const char *p)
{
	struct stat st;
	return lstat(p, &st) == 0;
}

static bool has_text(const char *file, const char *want)
{
	size_t len = 0;
	char *data = tam_fs_read(file, 65536, &len);
	bool ok = data && len == strlen(want) && memcmp(data, want, len) == 0;
	free(data);
	return ok;
}

static const char *base_name(const char *p)
{
	const char *s = strrchr(p, '/');
	return s ? s + 1 : p;
}

static void reset_compost(void)
{
	shell("rm -rf -- '%s'/Trash%s", xdg, "");
}

static void round_trip(void)
{
	char file[PATH_MAX], trash_dir[PATH_MAX], why[256];
	struct tf_op op;
	struct tf_result r;

	reset_compost();
	path(file, root, "hello.txt");
	write_text(file, "fresh compost\n");
	assert(chmod(file, 0640) == 0);

	assert(tf_trash_prepare(file, &op, why, sizeof why));
	assert(op.kind == TF_OP_TRASH && op.move && !op.replace);
	tf_op_run(&op, NULL, &r);
	assert(r.status == TF_DONE);
	assert(!exists(file));
	assert(exists(op.to) && exists(op.info));

	/* Verify .trashinfo format and parsed metadata. */
	assert(tf_trash_dir(trash_dir, why, sizeof why));
	struct tf_trash_info info;
	assert(tf_trash_read_info(trash_dir, base_name(op.to), &info, why,
	                          sizeof why));
	assert(strcmp(info.path, file) == 0);
	assert(strlen(info.deleted) == 19 && info.deleted[10] == 'T');

	char *raw = tam_fs_read(op.info, 4096, NULL);
	assert(raw && strstr(raw, "[Trash Info]\nPath=") &&
	       strstr(raw, "\nDeletionDate="));
	free(raw);

	/* Restore and verify name, place, contents, mode, and .trashinfo cleanup. */
	struct tf_op restore;
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	assert(restore.kind == TF_OP_RESTORE && strcmp(restore.to, file) == 0);
	tf_op_run(&restore, NULL, &r);
	assert(r.status == TF_DONE);
	assert(has_text(file, "fresh compost\n"));
	struct stat st;
	assert(stat(file, &st) == 0 && (st.st_mode & 0777) == 0640);
	assert(!exists(op.to) && !exists(op.info));
	assert(unlink(file) == 0);
}

static void folders_and_symlinks(void)
{
	char dir[PATH_MAX], nested[PATH_MAX], lnk[PATH_MAX], broken[PATH_MAX];
	char trash_dir[PATH_MAX], why[256];
	struct tf_op op, restore;
	struct tf_result r;

	reset_compost();
	path(dir, root, "tree");
	path(nested, root, "tree/sub");
	assert(mkdir(dir, 0700) == 0 && mkdir(nested, 0700) == 0);
	char leaf[PATH_MAX];
	path(leaf, root, "tree/sub/item");
	write_text(leaf, "inside");
	path(lnk, root, "tree/link");
	assert(symlink("sub/item", lnk) == 0);

	assert(tf_trash_prepare(dir, &op, why, sizeof why));
	tf_op_run(&op, NULL, &r);
	assert(r.status == TF_DONE && !exists(dir));

	assert(tf_trash_dir(trash_dir, why, sizeof why));
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	tf_op_run(&restore, NULL, &r);
	assert(r.status == TF_DONE && has_text(leaf, "inside"));
	struct stat st;
	assert(lstat(lnk, &st) == 0 && S_ISLNK(st.st_mode));
	shell("rm -rf -- '%s'%s", dir, "");

	/* Broken symlink moves to Compost as a symlink and restores as one. */
	path(broken, root, "dangling");
	assert(symlink("no-such-target", broken) == 0);
	assert(tf_trash_prepare(broken, &op, why, sizeof why));
	tf_op_run(&op, NULL, &r);
	assert(r.status == TF_DONE && !exists(broken));
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	tf_op_run(&restore, NULL, &r);
	assert(r.status == TF_DONE && lstat(broken, &st) == 0 &&
	       S_ISLNK(st.st_mode));
	assert(unlink(broken) == 0);
}

static void special_names(void)
{
	char file[PATH_MAX], trash_dir[PATH_MAX], why[256];
	struct tf_op op, restore;
	struct tf_result r;

	reset_compost();
	path(file, root, "caf\xc3\xa9 50% #1?.txt");
	write_text(file, "encoded");
	assert(tf_trash_prepare(file, &op, why, sizeof why));
	tf_op_run(&op, NULL, &r);
	assert(r.status == TF_DONE && !exists(file));

	char *raw = tam_fs_read(op.info, 4096, NULL);
	assert(raw && strstr(raw, "%C3%A9%2050%25%20%231%3F.txt"));
	free(raw);

	assert(tf_trash_dir(trash_dir, why, sizeof why));
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	assert(strcmp(restore.to, file) == 0);
	tf_op_run(&restore, NULL, &r);
	assert(r.status == TF_DONE && has_text(file, "encoded"));
	assert(unlink(file) == 0);

	/* Long filename near NAME_MAX still fits .trashinfo. */
	char longname[NAME_MAX + 1];
	memset(longname, 'x', 250);
	longname[250] = '\0';
	path(file, root, longname);
	write_text(file, "long");
	assert(tf_trash_prepare(file, &op, why, sizeof why));
	tf_op_run(&op, NULL, &r);
	assert(r.status == TF_DONE && !exists(file));
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	assert(strcmp(restore.to, file) == 0);
	tf_op_run(&restore, NULL, &r);
	assert(r.status == TF_DONE && has_text(file, "long"));
	assert(unlink(file) == 0);
}

static void name_clashes(void)
{
	char dir_a[PATH_MAX], dir_b[PATH_MAX], a[PATH_MAX], b[PATH_MAX];
	char trash_dir[PATH_MAX], why[256];
	struct tf_op op1, op2, res1, res2;
	struct tf_result r;

	reset_compost();
	path(dir_a, root, "clash_a");
	path(dir_b, root, "clash_b");
	assert(mkdir(dir_a, 0700) == 0 && mkdir(dir_b, 0700) == 0);
	path(a, dir_a, "note.txt");
	path(b, dir_b, "note.txt");
	write_text(a, "from A");
	write_text(b, "from B");

	/* Two files with the same name coexist in Compost. */
	assert(tf_trash_prepare(a, &op1, why, sizeof why));
	tf_op_run(&op1, NULL, &r);
	assert(r.status == TF_DONE);
	assert(tf_trash_prepare(b, &op2, why, sizeof why));
	tf_op_run(&op2, NULL, &r);
	assert(r.status == TF_DONE);
	assert(strcmp(op1.to, op2.to) != 0);
	assert(strcmp(base_name(op1.to), "note.txt") == 0);
	assert(strcmp(base_name(op2.to), "note.txt.2") == 0);

	/* Both restore to their own folders with their original name. */
	assert(tf_trash_dir(trash_dir, why, sizeof why));
	assert(tf_trash_restore_prepare(trash_dir, base_name(op1.to), &res1,
	                                why, sizeof why));
	assert(tf_trash_restore_prepare(trash_dir, base_name(op2.to), &res2,
	                                why, sizeof why));
	tf_op_run(&res1, NULL, &r);
	assert(r.status == TF_DONE && has_text(a, "from A"));
	tf_op_run(&res2, NULL, &r);
	assert(r.status == TF_DONE && has_text(b, "from B"));

	/* Name clash on restore: never overwrite without replace = true. */
	assert(tf_trash_prepare(a, &op1, why, sizeof why));
	tf_op_run(&op1, NULL, &r);
	assert(r.status == TF_DONE);
	write_text(a, "newer A");
	assert(tf_trash_restore_prepare(trash_dir, base_name(op1.to), &res1,
	                                why, sizeof why));
	assert(tf_op_check(&res1, why, sizeof why) == TF_CHECK_EXISTS);
	tf_op_run(&res1, NULL, &r);
	assert(r.status == TF_FAILED);
	assert(has_text(a, "newer A") && exists(op1.to) && exists(op1.info));

	res1.replace = true;
	assert(tf_op_check(&res1, why, sizeof why) == TF_CHECK_OK);
	tf_op_run(&res1, NULL, &r);
	assert(r.status == TF_DONE && has_text(a, "from A") && !exists(op1.info));

	/* Folder clash on restore is always refused. */
	assert(tf_trash_prepare(b, &op2, why, sizeof why));
	tf_op_run(&op2, NULL, &r);
	assert(r.status == TF_DONE);
	assert(mkdir(b, 0700) == 0);
	assert(tf_trash_restore_prepare(trash_dir, base_name(op2.to), &res2,
	                                why, sizeof why));
	res2.replace = true;
	assert(tf_op_check(&res2, why, sizeof why) == TF_CHECK_REFUSED);
	assert(exists(op2.to) && exists(op2.info));

	shell("rm -rf -- '%s' '%s'", dir_a, dir_b);
}

static void missing_parent_restore(void)
{
	char top[PATH_MAX], sub[PATH_MAX], leaf[PATH_MAX];
	char trash_dir[PATH_MAX], why[256];
	struct tf_op op, restore;
	struct tf_result r;

	reset_compost();
	path(top, root, "gone");
	path(sub, root, "gone/deep");
	path(leaf, root, "gone/deep/doc.txt");
	assert(mkdir(top, 0700) == 0 && mkdir(sub, 0700) == 0);
	write_text(leaf, "nested");

	assert(tf_trash_prepare(leaf, &op, why, sizeof why));
	tf_op_run(&op, NULL, &r);
	assert(r.status == TF_DONE);
	shell("rm -rf -- '%s'%s", top, "");
	assert(!exists(top));

	assert(tf_trash_dir(trash_dir, why, sizeof why));
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	assert(tf_op_check(&restore, why, sizeof why) == TF_CHECK_OK);
	tf_op_run(&restore, NULL, &r);
	assert(r.status == TF_DONE && has_text(leaf, "nested") &&
	       !exists(op.info));

	/* A regular file blocking the missing parent is refused. */
	assert(tf_trash_prepare(leaf, &op, why, sizeof why));
	tf_op_run(&op, NULL, &r);
	assert(r.status == TF_DONE);
	shell("rm -rf -- '%s'%s", top, "");
	write_text(top, "blocking file");
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	assert(tf_op_check(&restore, why, sizeof why) == TF_CHECK_REFUSED);
	assert(unlink(top) == 0);
}

struct cancel_at {
	enum tf_stage stage;
	bool asked;
};

static void on_stage(void *ctx, enum tf_stage stage)
{
	struct cancel_at *c = ctx;
	if (stage == c->stage)
		c->asked = true;
}

static bool is_cancelled(void *ctx)
{
	return ((struct cancel_at *)ctx)->asked;
}

static void cross_filesystem(const char *base, bool force)
{
	char file[PATH_MAX], trash_dir[PATH_MAX], why[256];
	struct tf_op op, restore;
	struct tf_result r;
	const struct tf_hooks hooks = { .force_copy = force };

	reset_compost();
	path(file, base, "xdev.txt");
	write_text(file, "across filesystems");

	assert(tf_trash_prepare(file, &op, why, sizeof why));
	tf_op_run(&op, &hooks, &r);
	assert(r.status == TF_DONE && !exists(file) && exists(op.to) &&
	       exists(op.info));

	assert(tf_trash_dir(trash_dir, why, sizeof why));
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	tf_op_run(&restore, &hooks, &r);
	assert(r.status == TF_DONE && has_text(file, "across filesystems") &&
	       !exists(op.to) && !exists(op.info));

	/* Cancelling a cross-FS move to Compost cleans up .trashinfo and keeps source. */
	struct cancel_at c = { .stage = TF_STAGE_COPY, .asked = false };
	const struct tf_hooks ch = {
		.stage = on_stage, .cancelled = is_cancelled, .ctx = &c,
		.force_copy = true
	};
	assert(tf_trash_prepare(file, &op, why, sizeof why));
	tf_op_run(&op, &ch, &r);
	assert(r.status == TF_CANCELLED);
	assert(has_text(file, "across filesystems"));
	assert(!exists(op.to) && !exists(op.info));

	/* Cancelling a cross-FS restore keeps both Compost file and .trashinfo. */
	assert(tf_trash_prepare(file, &op, why, sizeof why));
	tf_op_run(&op, &hooks, &r);
	assert(r.status == TF_DONE);
	c.asked = false;
	assert(tf_trash_restore_prepare(trash_dir, base_name(op.to), &restore,
	                                why, sizeof why));
	tf_op_run(&restore, &ch, &r);
	assert(r.status == TF_CANCELLED);
	assert(!exists(file) && exists(op.to) && exists(op.info));
	reset_compost();
}

static void refusals(void)
{
	char trash_dir[PATH_MAX], files_dir[PATH_MAX], inside[PATH_MAX], why[256];
	struct tf_op op;

	reset_compost();
	assert(tf_trash_ensure(trash_dir, why, sizeof why));
	assert(tf_trash_files_dir(files_dir, why, sizeof why));
	assert(tf_trash_is_files_dir(files_dir));
	assert(!tf_trash_is_files_dir(root));

	/* Cannot compost /, Trash itself, an ancestor of Trash, or items in Trash. */
	assert(!tf_trash_prepare("/", &op, why, sizeof why));
	assert(!tf_trash_prepare(trash_dir, &op, why, sizeof why));
	assert(!tf_trash_prepare(xdg, &op, why, sizeof why));
	path(inside, files_dir, "already");
	write_text(inside, "x");
	assert(!tf_trash_prepare(inside, &op, why, sizeof why));
	assert(strstr(why, "Compost") != NULL);
}

int main(void)
{
	char a[] = "/tmp/tam-file-trash-XXXXXX";
	char x[] = "/tmp/tam-file-xdg-XXXXXX";
	char b[] = "/dev/shm/tam-file-trash-XXXXXX";
	assert(mkdtemp(a) && mkdtemp(x));
	snprintf(root, sizeof root, "%s", a);
	snprintf(xdg, sizeof xdg, "%s", x);
	assert(setenv("XDG_DATA_HOME", xdg, 1) == 0);

	round_trip();
	folders_and_symlinks();
	special_names();
	name_clashes();
	missing_parent_restore();
	cross_filesystem(root, true);

	struct stat s1, s2;
	if (mkdtemp(b) && stat(xdg, &s1) == 0 && stat(b, &s2) == 0 &&
	    s1.st_dev != s2.st_dev) {
		snprintf(other, sizeof other, "%s", b);
		cross_filesystem(other, false);
		shell("rm -rf -- '%s'%s", other, "");
	} else {
		puts("test_trash: one filesystem only; no real move across");
	}
	refusals();

	shell("rm -rf -- '%s' '%s'", root, xdg);
	puts("test_trash: ok");
	return 0;
}

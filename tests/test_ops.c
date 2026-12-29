/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copy and move under trouble. Whatever stops a job (a kill, a cancel, a
 * full disk, a file that appears) the source is whole or the copy is.
 */
#define _GNU_SOURCE
#include "ops.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define BIG ((size_t)9 << 20) /* more than two blocks */

static char root[PATH_MAX], other[PATH_MAX];

static void path(char out[PATH_MAX], const char *base, const char *rel)
{
	assert(snprintf(out, PATH_MAX, "%s/%s", base, rel) < PATH_MAX);
}

static void shell(const char *fmt, const char *a, const char *b)
{
	char command[PATH_MAX * 3];
	snprintf(command, sizeof command, fmt, a, b);
	assert(system(command) == 0);
}

static void put(const char *file, size_t size, char byte)
{
	FILE *f = fopen(file, "w");
	assert(f);
	for (size_t i = 0; i < size; i++)
		assert(fputc(byte + (int)(i % 7), f) != EOF);
	assert(fclose(f) == 0);
}

/* A tree with each kind of entry, and a reference copy of it. */
static void make_source(const char *base)
{
	char p[PATH_MAX];
	shell("rm -rf -- '%s'/src '%s'/ref", base, base);
	shell("rm -rf -- '%s'/dst%s", base, "");
	path(p, base, "src");
	assert(mkdir(p, 0700) == 0);
	path(p, base, "src/inner");
	assert(mkdir(p, 0700) == 0);
	path(p, base, "src/inner/big");
	put(p, BIG, 'a');
	path(p, base, "src/small");
	put(p, 10, 'k');
	assert(chmod(p, 0640) == 0);
	path(p, base, "src/link");
	assert(symlink("nowhere", p) == 0);
	path(p, base, "src/inner/closed");
	assert(mkdir(p, 0700) == 0);
	shell("cp -a '%s'/src '%s'/ref", base, base);
}

static bool whole(const char *tree, const char *ref)
{
	char command[PATH_MAX * 3];
	struct stat st;
	if (lstat(tree, &st) != 0)
		return false;
	snprintf(command, sizeof command,
	         "diff -r --no-dereference -- '%s' '%s' >/dev/null 2>&1",
	         tree, ref);
	return system(command) == 0;
}

static bool exists(const char *p)
{
	struct stat st;
	return lstat(p, &st) == 0;
}

static bool no_part(const char *dir)
{
	char command[PATH_MAX * 2];
	snprintf(command, sizeof command,
	         "test -z \"$(find '%s' -name '.tam-file-part-*')\"", dir);
	return system(command) == 0;
}

static struct tf_op job_of(bool move, const char *to_base)
{
	struct tf_op op = { .move = move };
	path(op.from, root, "src");
	path(op.to, to_base, "dst");
	return op;
}

struct trouble {
	enum tf_stage stage;
	int after; /* times the stage is passed first */
	bool kill;
	bool asked;
	bool reached;
};

static void on_stage(void *ctx, enum tf_stage stage)
{
	struct trouble *t = ctx;
	if (stage != t->stage || t->after-- != 0)
		return;
	t->reached = true;
	if (t->kill)
		(void)raise(SIGKILL);
	t->asked = true;
}

static bool cancelled(void *ctx)
{
	return ((struct trouble *)ctx)->asked;
}

/* Stop a job at every stage, several times into each, both ways. */
static void stopped(bool move, const char *to_base, bool force)
{
	char ref[PATH_MAX], dst[PATH_MAX], src[PATH_MAX];
	path(ref, root, "ref");
	path(src, root, "src");
	path(dst, to_base, "dst");
	for (int stage = 0; stage < TF_STAGE_COUNT; stage++) {
		for (int after = 0;; after++) {
			bool reached = false;
			for (int killed = 0; killed < 2; killed++) {
				make_source(root);
				shell("rm -rf -- '%s' '%s'/.tam-file-part-*", dst,
				      to_base);
				struct tf_op op = job_of(move, to_base);
				struct trouble t = { .stage = stage,
				                     .after = after,
				                     .kill = killed };
				const struct tf_hooks hooks = {
					.stage = on_stage, .cancelled = cancelled,
					.ctx = &t, .force_copy = force,
				};
				struct tf_result r;
				if (killed) {
					pid_t pid = fork();
					assert(pid >= 0);
					if (pid == 0) {
						tf_op_run(&op, &hooks, &r);
						_exit(t.reached ? 1 : 0);
					}
					int status;
					assert(waitpid(pid, &status, 0) == pid);
					reached = WIFSIGNALED(status);
				} else {
					tf_op_run(&op, &hooks, &r);
					reached = t.reached;
					assert(no_part(to_base));
					if (r.status == TF_CANCELLED)
						assert(whole(src, ref) && !exists(dst));
				}
				assert(whole(src, ref) || whole(dst, ref));
				/* A name is never a partial copy. */
				assert(!exists(dst) || whole(dst, ref));
			}
			if (!reached)
				break;
		}
	}
}

static void plain(const char *to_base, bool force)
{
	char ref[PATH_MAX], dst[PATH_MAX], src[PATH_MAX], p[PATH_MAX];
	struct stat st;
	struct tf_result r;
	const struct tf_hooks hooks = { .force_copy = force };
	path(ref, root, "ref");
	path(src, root, "src");
	path(dst, to_base, "dst");
	for (int move = 0; move < 2; move++) {
		make_source(root);
		shell("rm -rf -- '%s'%s", dst, "");
		struct tf_op op = job_of(move, to_base);
		tf_op_run(&op, &hooks, &r);
		assert(r.status == TF_DONE);
		assert(whole(dst, ref) && no_part(to_base));
		assert(move ? !exists(src) : whole(src, ref));
		path(p, dst, "small");
		assert(stat(p, &st) == 0 && (st.st_mode & 0777) == 0640);
		path(p, dst, "link");
		assert(lstat(p, &st) == 0 && S_ISLNK(st.st_mode));
	}
	shell("rm -rf -- '%s'%s", dst, "");
}

static void refusals(void)
{
	char ref[PATH_MAX], src[PATH_MAX], why[256];
	struct tf_result r;
	path(ref, root, "ref");
	path(src, root, "src");
	make_source(root);

	struct tf_op op = { .move = true };
	path(op.from, root, "src");
	path(op.to, root, "src/inner/src");
	assert(tf_op_check(&op, why, sizeof why) == TF_CHECK_REFUSED);
	path(op.to, root, "src");
	assert(tf_op_check(&op, why, sizeof why) == TF_CHECK_REFUSED);
	path(op.to, root, "ref"); /* a folder is there */
	op.replace = true;
	assert(tf_op_check(&op, why, sizeof why) == TF_CHECK_REFUSED);

	/* A file is replaced only with a yes. */
	struct tf_op file = { 0 };
	path(file.from, root, "src/small");
	path(file.to, root, "src/inner/big");
	for (int move = 0; move < 2; move++) {
		file.move = move;
		assert(tf_op_check(&file, why, sizeof why) == TF_CHECK_EXISTS);
		tf_op_run(&file, NULL, &r);
		assert(r.status == TF_FAILED && whole(src, ref));
	}
	file.replace = true;
	file.move = false;
	tf_op_run(&file, NULL, &r);
	assert(r.status == TF_DONE && whole(file.to, file.from));
}

/* Something appears at the destination while the copy is being made. */
static char late[PATH_MAX];

static void appear(void *ctx, enum tf_stage stage)
{
	(void)ctx;
	if (stage == TF_STAGE_PLACE)
		put(late, 3, 'z');
}

static void arrive(void *ctx, enum tf_stage stage)
{
	(void)ctx;
	if (stage == TF_STAGE_PLACED)
		put(late, 3, 'z');
}

static void races(void)
{
	char ref[PATH_MAX], src[PATH_MAX], dst[PATH_MAX];
	struct tf_result r;
	path(ref, root, "ref");
	path(src, root, "src");
	path(dst, root, "dst");

	make_source(root);
	struct tf_op op = job_of(true, root);
	path(late, root, "dst");
	const struct tf_hooks first = { .stage = appear, .force_copy = true };
	tf_op_run(&op, &first, &r);
	assert(r.status == TF_FAILED && whole(src, ref) && no_part(root));
	struct stat st;
	assert(stat(dst, &st) == 0 && st.st_size == 3);
	assert(unlink(dst) == 0);

	/* A file added to the source after the copy is not removed with it. */
	path(late, root, "src/inner/new");
	const struct tf_hooks second = { .stage = arrive, .force_copy = true };
	tf_op_run(&op, &second, &r);
	assert(r.status == TF_INCOMPLETE && exists(late) && whole(dst, ref));
	shell("rm -rf -- '%s'%s", dst, "");
}

/* A write that fails part way, as on a full disk. */
static void limited(bool move)
{
	char ref[PATH_MAX], src[PATH_MAX], dst[PATH_MAX];
	path(ref, root, "ref");
	path(src, root, "src");
	path(dst, root, "dst");
	make_source(root);
	pid_t pid = fork();
	assert(pid >= 0);
	if (pid == 0) {
		const struct rlimit limit = { 1 << 20, 1 << 20 };
		(void)signal(SIGXFSZ, SIG_IGN);
		assert(setrlimit(RLIMIT_FSIZE, &limit) == 0);
		struct tf_op op = job_of(move, root);
		const struct tf_hooks hooks = { .force_copy = true };
		struct tf_result r;
		tf_op_run(&op, &hooks, &r);
		_exit(r.status == TF_FAILED && r.error == EFBIG ? 0 : 1);
	}
	int status;
	assert(waitpid(pid, &status, 0) == pid);
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	assert(whole(src, ref) && !exists(dst) && no_part(root));
}

static bool map_line(const char *file, const char *line)
{
	int fd = open(file, O_WRONLY);
	bool ok = fd >= 0 && write(fd, line, strlen(line)) == (ssize_t)strlen(line);
	if (fd >= 0)
		close(fd);
	return ok;
}

/* A namespace of our own, as ourselves, where we may mount. */
static bool own_mounts(void)
{
	char uid[64], gid[64];
	snprintf(uid, sizeof uid, "%u %u 1", getuid(), getuid());
	snprintf(gid, sizeof gid, "%u %u 1", getgid(), getgid());
	return unshare(CLONE_NEWUSER | CLONE_NEWNS) == 0 &&
	       map_line("/proc/self/setgroups", "deny") &&
	       map_line("/proc/self/uid_map", uid) &&
	       map_line("/proc/self/gid_map", gid);
}

/* A real full disk: a tiny tmpfs in a namespace of our own. */
static void full_disk(void)
{
	char ref[PATH_MAX], src[PATH_MAX], small[PATH_MAX];
	path(ref, root, "ref");
	path(src, root, "src");
	path(small, root, "tiny");
	make_source(root);
	assert(mkdir(small, 0700) == 0 || errno == EEXIST);
	pid_t pid = fork();
	assert(pid >= 0);
	if (pid == 0) {
		if (!own_mounts() ||
		    mount("none", small, "tmpfs", 0, "size=1m") != 0)
			_exit(77);
		for (int move = 0; move < 2; move++) {
			struct tf_op op = job_of(move, small);
			struct tf_result r;
			tf_op_run(&op, NULL, &r);
			if (r.status != TF_FAILED || r.error != ENOSPC ||
			    !whole(src, ref) || exists(op.to) || !no_part(small))
				_exit(1);
		}
		_exit(0);
	}
	int status;
	assert(waitpid(pid, &status, 0) == pid && WIFEXITED(status));
	if (WEXITSTATUS(status) == 77)
		puts("test_ops: no private mounts here; full disk not tried");
	else
		assert(WEXITSTATUS(status) == 0);
}

static void in_a_child(void)
{
	char ref[PATH_MAX], dst[PATH_MAX];
	path(ref, root, "ref");
	path(dst, root, "dst");
	make_source(root);
	struct tf_op op = job_of(false, root);
	struct tf_job job;
	struct tf_result r;
	assert(tf_job_start(&job, &op) == 0);
	while (!tf_job_read(&job, &r))
		;
	assert(r.status == TF_DONE && job.pid == 0 && whole(dst, ref));
	shell("rm -rf -- '%s'%s", dst, "");
	assert(tf_job_start(&job, &op) == 0);
	tf_job_stop(&job, &r);
	assert(r.status == TF_CANCELLED || r.status == TF_DONE);
	assert(!exists(dst) || whole(dst, ref));
	assert(no_part(root));
	shell("rm -rf -- '%s'%s", dst, "");
}

int main(void)
{
	char a[] = "/tmp/tam-file-ops-XXXXXX";
	char b[] = "/dev/shm/tam-file-ops-XXXXXX";
	assert(mkdtemp(a));
	snprintf(root, sizeof root, "%s", a);
	struct stat one, two;
	bool across = mkdtemp(b) && stat(a, &one) == 0 && stat(b, &two) == 0 &&
	              one.st_dev != two.st_dev;
	snprintf(other, sizeof other, "%s", b);

	plain(root, false);
	plain(root, true);
	stopped(false, root, false);
	stopped(true, root, true);
	refusals();
	races();
	limited(false);
	limited(true);
	full_disk();
	in_a_child();
	if (across) {
		plain(other, false);
		stopped(true, other, false);
		shell("rm -rf -- '%s'%s", other, "");
	} else {
		puts("test_ops: one filesystem only; no real move across");
	}
	shell("rm -rf -- '%s'%s", root, "");
	puts("test_ops: ok");
	return 0;
}

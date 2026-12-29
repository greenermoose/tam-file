/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _GNU_SOURCE
#include "ops.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fs.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <sys/xattr.h>
#include <tam.h>
#include <unistd.h>

#define BLOCK ((size_t)4 << 20)
#define DEPTH_MAX 256
#define PART ".tam-file-part-"

struct work {
	const struct tf_hooks *hooks;
	struct tf_result *result;
	uint64_t done, total;
};

/* ---- Small things ---------------------------------------------------- */

static void note(struct tf_result *r, int error, const char *what)
{
	/* The first trouble is the one to report. */
	if (r->status != TF_DONE)
		return;
	r->status = error == ECANCELED ? TF_CANCELLED : TF_FAILED;
	r->error = error;
	snprintf(r->what, sizeof r->what, "%.*s",
	         (int)sizeof r->what - 1, what);
}

static int fail(struct work *w, const char *what)
{
	note(w->result, errno, what);
	return -1;
}

/* Pass a stage, and stop there if asked to. */
static int at(struct work *w, enum tf_stage stage)
{
	const struct tf_hooks *h = w->hooks;
	if (h && h->stage)
		h->stage(h->ctx, stage);
	if (h && h->cancelled && h->cancelled(h->ctx)) {
		errno = ECANCELED;
		return fail(w, "");
	}
	return 0;
}

static void advance(struct work *w, uint64_t bytes)
{
	w->done += bytes;
	if (w->hooks && w->hooks->progress)
		w->hooks->progress(w->hooks->ctx, w->done, w->total);
}

/* The folder of an absolute path, and its last name. */
static int split(const char *path, char dir[PATH_MAX], const char **name)
{
	const char *slash = strrchr(path, '/');
	if (!slash || !slash[1] || strlen(path) >= PATH_MAX) {
		errno = EINVAL;
		return -1;
	}
	size_t len = slash == path ? 1 : (size_t)(slash - path);
	memcpy(dir, path, len);
	dir[len] = '\0';
	*name = slash + 1;
	return 0;
}

static int open_dir(int at_fd, const char *name)
{
	return openat(at_fd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW |
	              O_CLOEXEC);
}

/* Rename that never replaces unless told to. */
static int place(int from_fd, const char *from, int to_fd, const char *to,
                 bool replace)
{
	if (replace)
		return renameat(from_fd, from, to_fd, to);
	if (syscall(SYS_renameat2, from_fd, from, to_fd, to,
	            RENAME_NOREPLACE) == 0)
		return 0;
	if (errno != EINVAL && errno != ENOSYS)
		return -1;
	/* A filesystem without the flag: look, then rename. */
	struct stat st;
	if (fstatat(to_fd, to, &st, AT_SYMLINK_NOFOLLOW) == 0) {
		errno = EEXIST;
		return -1;
	}
	if (errno != ENOENT)
		return -1;
	return renameat(from_fd, from, to_fd, to);
}

/* Some filesystems keep no modes, times or attributes: that is no failure. */
static bool unsupported(int error)
{
	return error == EPERM || error == ENOTSUP || error == ENOSYS ||
	       error == EACCES;
}

/* ---- Looking first --------------------------------------------------- */

enum tf_check tf_op_check(const struct tf_op *op, char *why, size_t cap)
{
	struct stat from, to, parent;
	char dir[PATH_MAX], from_dir[PATH_MAX];
	const char *name, *from_name;
	why[0] = '\0';
	if (split(op->from, from_dir, &from_name) < 0 ||
	    split(op->to, dir, &name) < 0 || strcmp(name, ".") == 0 ||
	    strcmp(name, "..") == 0 || strlen(name) > NAME_MAX) {
		snprintf(why, cap, "That is not a usable name");
		return TF_CHECK_REFUSED;
	}
	if (lstat(op->from, &from) != 0) {
		snprintf(why, cap, "%s: %s", from_name, strerror(errno));
		return TF_CHECK_REFUSED;
	}
	bool is_move = op->move || op->kind != TF_OP_COPY;
	if (!S_ISREG(from.st_mode) && !S_ISDIR(from.st_mode) &&
	    !S_ISLNK(from.st_mode) && !is_move) {
		snprintf(why, cap, "%s is not a file, folder or link",
		         from_name);
		return TF_CHECK_REFUSED;
	}
	bool missing_parent = false;
	if (stat(dir, &parent) != 0) {
		if (op->kind == TF_OP_RESTORE && errno == ENOENT) {
			/* Walk up to the nearest existing ancestor; restore recreates
			 * missing folders when it runs. */
			char probe[PATH_MAX];
			snprintf(probe, sizeof probe, "%s", dir);
			while (stat(probe, &parent) != 0) {
				if (errno != ENOENT || strcmp(probe, "/") == 0) {
					snprintf(why, cap, "Cannot restore into %s: %s",
					         dir, strerror(errno));
					return TF_CHECK_REFUSED;
				}
				char *slash = strrchr(probe, '/');
				if (slash && slash != probe)
					*slash = '\0';
				else
					snprintf(probe, sizeof probe, "/");
			}
			if (!S_ISDIR(parent.st_mode)) {
				snprintf(why, cap, "A file blocks the folder to restore into");
				return TF_CHECK_REFUSED;
			}
			missing_parent = true;
		} else {
			snprintf(why, cap, "The destination folder is gone");
			return TF_CHECK_REFUSED;
		}
	} else if (!S_ISDIR(parent.st_mode)) {
		snprintf(why, cap, "The destination folder is gone");
		return TF_CHECK_REFUSED;
	}
	if (S_ISDIR(from.st_mode) && !missing_parent) {
		char real_from[PATH_MAX], real_dir[PATH_MAX];
		if (!realpath(op->from, real_from) || !realpath(dir, real_dir)) {
			snprintf(why, cap, "%s: %s", from_name, strerror(errno));
			return TF_CHECK_REFUSED;
		}
		size_t len = strlen(real_from);
		if (strncmp(real_dir, real_from, len) == 0 &&
		    (real_dir[len] == '\0' || real_dir[len] == '/')) {
			snprintf(why, cap, "A folder cannot go inside itself");
			return TF_CHECK_REFUSED;
		}
	}
	if (missing_parent)
		return TF_CHECK_OK;
	if (lstat(op->to, &to) != 0) {
		if (errno == ENOENT)
			return TF_CHECK_OK;
		snprintf(why, cap, "%s: %s", name, strerror(errno));
		return TF_CHECK_REFUSED;
	}
	if (to.st_dev == from.st_dev && to.st_ino == from.st_ino) {
		snprintf(why, cap, "%s is already there", from_name);
		return TF_CHECK_REFUSED;
	}
	if (S_ISDIR(to.st_mode) || S_ISDIR(from.st_mode)) {
		snprintf(why, cap, "%s exists; a folder is never replaced "
		         "or used to replace", name);
		return TF_CHECK_REFUSED;
	}
	snprintf(why, cap, "%s", name);
	return op->replace ? TF_CHECK_OK : TF_CHECK_EXISTS;
}

/* ---- Copying --------------------------------------------------------- */

static int copy_data(struct work *w, int in, int out, uint64_t size,
                     const char *name)
{
	if (ioctl(out, FICLONE, in) == 0) {
		advance(w, size);
		return 0;
	}
	bool plain = false;
	char *buf = NULL;
	for (;;) {
		if (at(w, TF_STAGE_COPY) < 0)
			break;
		ssize_t n;
		if (!plain) {
			n = copy_file_range(in, NULL, out, NULL, BLOCK, 0);
			if (n < 0 && (errno == ENOSYS || errno == EXDEV ||
			              errno == EINVAL || errno == EOPNOTSUPP ||
			              errno == EPERM)) {
				plain = true;
				continue;
			}
		} else {
			if (!buf && !(buf = malloc(BLOCK))) {
				(void)fail(w, name);
				break;
			}
			n = read(in, buf, BLOCK);
			for (ssize_t off = 0; n > 0 && off < n;) {
				ssize_t m = write(out, buf + off, (size_t)(n - off));
				if (m < 0 && errno == EINTR)
					continue;
				if (m < 0) {
					n = -1;
					break;
				}
				off += m;
			}
		}
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0) {
			(void)fail(w, name);
			break;
		}
		if (n == 0) {
			free(buf);
			return 0;
		}
		advance(w, (uint64_t)n);
	}
	free(buf);
	return -1;
}

/* Extended attributes, which hold access lists and the user's own notes. */
static int copy_attributes(struct work *w, int in, int out, const char *name)
{
	ssize_t len = flistxattr(in, NULL, 0);
	if (len <= 0)
		return len < 0 && !unsupported(errno) ? fail(w, name) : 0;
	char *names = malloc((size_t)len);
	char *value = malloc(XATTR_SIZE_MAX);
	int result = 0;
	if (!names || !value || (len = flistxattr(in, names, (size_t)len)) < 0)
		result = fail(w, name);
	for (char *p = names; result == 0 && p < names + len;
	     p += strlen(p) + 1) {
		ssize_t n = fgetxattr(in, p, value, XATTR_SIZE_MAX);
		if (n < 0 || fsetxattr(out, p, value, (size_t)n, 0) != 0)
			if (!unsupported(errno))
				result = fail(w, name);
	}
	free(names);
	free(value);
	return result;
}

/* Mode, times and attributes, then on to the disk. */
static int finish(struct work *w, int in, int out, const struct stat *st,
                  const char *name)
{
	mode_t mode = st->st_mode & 07777;
	if (st->st_uid != geteuid())
		mode &= (mode_t)~(S_ISUID | S_ISGID);
	if (copy_attributes(w, in, out, name) < 0)
		return -1;
	if (fchmod(out, mode) != 0 && !unsupported(errno))
		return fail(w, name);
	const struct timespec times[2] = { st->st_atim, st->st_mtim };
	if (futimens(out, times) != 0 && !unsupported(errno))
		return fail(w, name);
	if (fsync(out) != 0)
		return fail(w, name);
	return 0;
}

static int copy_entry(struct work *w, int from_fd, const char *from,
                      int to_fd, const char *to, dev_t device, int depth);

static int copy_folder(struct work *w, int in, int out, dev_t device,
                       int depth, const char *name)
{
	int fd = fcntl(in, F_DUPFD_CLOEXEC, 0);
	DIR *dir = fd < 0 ? NULL : fdopendir(fd);
	if (!dir) {
		if (fd >= 0)
			close(fd);
		return fail(w, name);
	}
	int result = 0;
	struct dirent *de;
	while (result == 0 && (errno = 0, de = readdir(dir)) != NULL) {
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
			continue;
		result = copy_entry(w, in, de->d_name, out, de->d_name, device,
		                    depth + 1);
	}
	if (result == 0 && errno != 0)
		result = fail(w, name);
	closedir(dir);
	return result;
}

/* Make `to` under `to_fd`, which must not exist, a copy of `from`. */
static int copy_entry(struct work *w, int from_fd, const char *from,
                      int to_fd, const char *to, dev_t device, int depth)
{
	struct stat st, after;
	if (at(w, TF_STAGE_COPY) < 0)
		return -1;
	if (fstatat(from_fd, from, &st, AT_SYMLINK_NOFOLLOW) != 0)
		return fail(w, from);
	if (S_ISLNK(st.st_mode)) {
		char target[PATH_MAX];
		ssize_t n = readlinkat(from_fd, from, target, sizeof target - 1);
		if (n < 0)
			return fail(w, from);
		target[n] = '\0';
		if (symlinkat(target, to_fd, to) != 0)
			return fail(w, from);
		const struct timespec times[2] = { st.st_atim, st.st_mtim };
		(void)utimensat(to_fd, to, times, AT_SYMLINK_NOFOLLOW);
		advance(w, 0);
		return 0;
	}
	bool folder = S_ISDIR(st.st_mode);
	if (!folder && !S_ISREG(st.st_mode)) {
		errno = EINVAL;
		return fail(w, from);
	}
	if (folder && (st.st_dev != device || depth > DEPTH_MAX)) {
		errno = st.st_dev != device ? EXDEV : ELOOP;
		return fail(w, from);
	}
	int in = openat(from_fd, from, O_RDONLY | O_NOFOLLOW | O_CLOEXEC |
	                O_NONBLOCK | (folder ? O_DIRECTORY : 0));
	if (in < 0)
		return fail(w, from);
	int out = -1;
	if (folder) {
		if (mkdirat(to_fd, to, 0700) == 0)
			out = open_dir(to_fd, to);
	} else {
		out = openat(to_fd, to, O_WRONLY | O_CREAT | O_EXCL |
		             O_CLOEXEC, 0600);
	}
	int result = out < 0 ? fail(w, from) : 0;
	if (result == 0)
		result = folder ?
			copy_folder(w, in, out, device, depth, from) :
			copy_data(w, in, out, (uint64_t)st.st_size, from);
	/* A file written to meanwhile has no copy worth keeping. */
	if (result == 0 && !folder &&
	    (fstat(in, &after) != 0 || !tam_fs_unchanged(&st, &after))) {
		errno = EBUSY;
		result = fail(w, from);
	}
	if (result == 0)
		result = finish(w, in, out, &st, from);
	if (out >= 0 && close(out) != 0 && result == 0)
		result = fail(w, from);
	close(in);
	return result;
}

/* A part may hold folders that are already read-only: open them up first. */
static void unlock_part(int at_fd, const char *name, int depth)
{
	struct stat st;
	if (depth > DEPTH_MAX ||
	    fstatat(at_fd, name, &st, AT_SYMLINK_NOFOLLOW) != 0 ||
	    !S_ISDIR(st.st_mode))
		return;
	(void)fchmodat(at_fd, name, 0700, 0);
	int fd = open_dir(at_fd, name);
	DIR *dir = fd < 0 ? NULL : fdopendir(fd);
	if (!dir) {
		if (fd >= 0)
			close(fd);
		return;
	}
	struct dirent *de;
	while ((de = readdir(dir)) != NULL)
		if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0)
			unlock_part(fd, de->d_name, depth + 1);
	closedir(dir);
}

struct sizes {
	uint64_t total;
	struct work *work;
};

static int add_size(const tam_walk_entry_t *entry, void *user)
{
	struct sizes *s = user;
	if (S_ISREG(entry->st->st_mode))
		s->total += (uint64_t)entry->st->st_size;
	const struct tf_hooks *h = s->work->hooks;
	return h && h->cancelled && h->cancelled(h->ctx) ? -2 :
		TAM_WALK_CONTINUE;
}

/* ---- Removing a moved source ----------------------------------------- */

static bool same_data(int a, int b)
{
	static char one[1 << 16], two[1 << 16];
	for (;;) {
		ssize_t n;
		do
			n = read(a, one, sizeof one);
		while (n < 0 && errno == EINTR);
		if (n < 0)
			return false;
		ssize_t got = 0;
		while (got < n || n == 0) {
			ssize_t m = read(b, two + got,
			                 n == 0 ? 1 : (size_t)(n - got));
			if (m < 0 && errno == EINTR)
				continue;
			if (n == 0)
				return m == 0;
			if (m <= 0)
				return false;
			got += m;
		}
		if (memcmp(one, two, (size_t)n) != 0)
			return false;
	}
}

/* Keep this one, and say which. */
static int keep(struct work *w, const char *name, int error)
{
	if (w->result->status == TF_DONE) {
		w->result->status = TF_INCOMPLETE;
		w->result->error = error;
		snprintf(w->result->what, sizeof w->result->what, "%s", name);
	}
	return -1;
}

/*
 * Remove `from` once `to` is seen to hold the same. Anything that differs,
 * or has no copy (it arrived since), stays, and so do the folders above it.
 * 0 when gone; -1 when something was kept; -2 to stop altogether.
 */
static int prune(struct work *w, int from_fd, const char *from, int to_fd,
                 const char *to, int depth)
{
	struct stat st, copy, after;
	const struct tf_hooks *h = w->hooks;
	if (h && h->stage)
		h->stage(h->ctx, TF_STAGE_PRUNE);
	if (h && h->cancelled && h->cancelled(h->ctx)) {
		(void)keep(w, from, ECANCELED);
		return -2;
	}
	if (fstatat(from_fd, from, &st, AT_SYMLINK_NOFOLLOW) != 0)
		return keep(w, from, errno);
	if (fstatat(to_fd, to, &copy, AT_SYMLINK_NOFOLLOW) != 0 ||
	    (st.st_mode & S_IFMT) != (copy.st_mode & S_IFMT))
		return keep(w, from, 0);
	if (S_ISLNK(st.st_mode)) {
		char a[PATH_MAX], b[PATH_MAX];
		ssize_t n = readlinkat(from_fd, from, a, sizeof a);
		if (n < 0 || readlinkat(to_fd, to, b, sizeof b) != n ||
		    memcmp(a, b, (size_t)n) != 0)
			return keep(w, from, 0);
		return unlinkat(from_fd, from, 0) == 0 ? 0 :
			keep(w, from, errno);
	}
	if (S_ISREG(st.st_mode)) {
		int a = openat(from_fd, from, O_RDONLY | O_NOFOLLOW |
		               O_CLOEXEC | O_NONBLOCK);
		int b = openat(to_fd, to, O_RDONLY | O_NOFOLLOW | O_CLOEXEC |
		               O_NONBLOCK);
		bool same = a >= 0 && b >= 0 && st.st_size == copy.st_size &&
		            same_data(a, b) && fstat(a, &after) == 0 &&
		            tam_fs_unchanged(&st, &after);
		if (a >= 0)
			close(a);
		if (b >= 0)
			close(b);
		if (!same)
			return keep(w, from, 0);
		return unlinkat(from_fd, from, 0) == 0 ? 0 :
			keep(w, from, errno);
	}
	if (!S_ISDIR(st.st_mode) || depth > DEPTH_MAX)
		return keep(w, from, 0);
	int a = open_dir(from_fd, from), b = open_dir(to_fd, to);
	int list = a < 0 ? -1 : fcntl(a, F_DUPFD_CLOEXEC, 0);
	DIR *dir = list < 0 || b < 0 ? NULL : fdopendir(list);
	int result = 0;
	if (!dir) {
		result = keep(w, from, errno);
		if (list >= 0)
			close(list);
	} else {
		struct dirent *de;
		while (result != -2 && (de = readdir(dir)) != NULL) {
			if (strcmp(de->d_name, ".") == 0 ||
			    strcmp(de->d_name, "..") == 0)
				continue;
			int r = prune(w, a, de->d_name, b, de->d_name, depth + 1);
			if (r != 0)
				result = r;
		}
		closedir(dir);
	}
	if (a >= 0)
		close(a);
	if (b >= 0)
		close(b);
	if (result == 0 && unlinkat(from_fd, from, AT_REMOVEDIR) != 0)
		return keep(w, from, errno);
	return result;
}

/* ---- The job --------------------------------------------------------- */

static void copy_to_place(struct work *w, const struct tf_op *op, int from_fd,
                          const char *from, int to_fd, const char *to,
                          const struct stat *st)
{
	static unsigned serial;
	char part[64];
	struct stat taken;
	do
		snprintf(part, sizeof part, PART "%ld-%u", (long)getpid(),
		         serial++);
	while (fstatat(to_fd, part, &taken, AT_SYMLINK_NOFOLLOW) == 0);

	struct sizes sizes = { 0, w };
	if (at(w, TF_STAGE_SCAN) < 0)
		return;
	if (S_ISDIR(st->st_mode)) {
		int r = tam_fs_walk(op->from, TAM_WALK_ONE_DEVICE, add_size,
		                    &sizes);
		if (r != 0) {
			if (r == -2)
				errno = ECANCELED;
			(void)fail(w, from);
			return;
		}
	} else if (S_ISREG(st->st_mode)) {
		sizes.total = (uint64_t)st->st_size;
	}
	w->total = sizes.total;

	bool placed = false;
	if (copy_entry(w, from_fd, from, to_fd, part, st->st_dev, 0) == 0 &&
	    at(w, TF_STAGE_PLACE) == 0) {
		if (place(to_fd, part, to_fd, to, op->replace) == 0)
			placed = true;
		else
			(void)fail(w, to);
	}
	if (!placed) {
		unlock_part(to_fd, part, 0);
		(void)tam_fs_remove_tree(to_fd, part);
		return;
	}
	bool synced = fsync(to_fd) == 0;
	if (!synced) {
		int error = errno;
		(void)keep(w, to, error); /* the source stays, to be safe */
	}
	bool is_move = op->move || op->kind != TF_OP_COPY;
	if (!is_move || !synced)
		return;
	if (w->hooks && w->hooks->stage)
		w->hooks->stage(w->hooks->ctx, TF_STAGE_PLACED);
	(void)prune(w, from_fd, from, to_fd, to, 0);
	(void)fsync(from_fd);
}

void tf_op_run(const struct tf_op *op, const struct tf_hooks *hooks,
               struct tf_result *result)
{
	struct work w = { .hooks = hooks, .result = result };
	memset(result, 0, sizeof *result);
	char why[sizeof result->what];
	if (tf_op_check(op, why, sizeof why) != TF_CHECK_OK) {
		/* It changed since the person was asked. */
		note(result, EEXIST, why);
		if (op->kind == TF_OP_TRASH && op->info[0])
			(void)unlink(op->info);
		return;
	}
	char from_dir[PATH_MAX], to_dir[PATH_MAX];
	const char *from, *to;
	struct stat st;
	if (split(op->from, from_dir, &from) < 0 ||
	    split(op->to, to_dir, &to) < 0) {
		(void)fail(&w, op->from);
		return;
	}
	if (op->kind == TF_OP_RESTORE) {
		struct stat dst_parent;
		if (stat(to_dir, &dst_parent) != 0 && errno == ENOENT)
			(void)tam_fs_mkdir_p(to_dir, 0755);
	}
	bool is_move = op->move || op->kind != TF_OP_COPY;
	int from_fd = open(from_dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	int to_fd = open(to_dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (from_fd < 0 || to_fd < 0 ||
	    fstatat(from_fd, from, &st, AT_SYMLINK_NOFOLLOW) != 0) {
		(void)fail(&w, from);
	} else if (is_move && !(hooks && hooks->force_copy)) {
		if (place(from_fd, from, to_fd, to, op->replace) == 0) {
			(void)fsync(to_fd);
			(void)fsync(from_fd);
		} else if (errno == EXDEV) {
			copy_to_place(&w, op, from_fd, from, to_fd, to, &st);
		} else {
			(void)fail(&w, from);
		}
	} else {
		copy_to_place(&w, op, from_fd, from, to_fd, to, &st);
	}
	if (from_fd >= 0)
		close(from_fd);
	if (to_fd >= 0)
		close(to_fd);
	if (op->info[0]) {
		if (op->kind == TF_OP_TRASH &&
		    (result->status == TF_FAILED ||
		     result->status == TF_CANCELLED)) {
			(void)unlink(op->info);
		} else if (op->kind == TF_OP_RESTORE &&
		           result->status == TF_DONE) {
			(void)unlink(op->info);
			char info_dir[PATH_MAX];
			const char *info_name;
			if (split(op->info, info_dir, &info_name) == 0)
				(void)tam_fs_sync_dir(info_dir);
		}
	}
}

/* ---- In a child process ---------------------------------------------- */

/* One write of at most PIPE_BUF bytes, so a message arrives whole. */
struct news {
	bool ended;
	uint64_t done, total;
	struct tf_result result;
};
_Static_assert(sizeof(struct news) <= PIPE_BUF, "a message arrives whole");

static volatile sig_atomic_t stop_asked;

static void ask_stop(int signo)
{
	(void)signo;
	stop_asked = 1;
}

static bool child_cancelled(void *ctx)
{
	(void)ctx;
	return stop_asked != 0;
}

struct reporter {
	int fd;
	int percent;
};

static void send(int fd, const struct news *news)
{
	while (write(fd, news, sizeof *news) < 0 && errno == EINTR)
		;
}

static void report(void *ctx, uint64_t done, uint64_t total)
{
	struct reporter *r = ctx;
	int percent = total ? (int)((double)done * 100 / (double)total) : 0;
	if (percent == r->percent)
		return;
	r->percent = percent;
	struct news news;
	memset(&news, 0, sizeof news);
	news.done = done;
	news.total = total;
	send(r->fd, &news);
}

int tf_job_start(struct tf_job *job, const struct tf_op *op)
{
	int fds[2];
	if (pipe2(fds, O_CLOEXEC) != 0)
		return -1;
	(void)fcntl(fds[0], F_SETFL, O_NONBLOCK);
	/* Held until the child can answer it. */
	sigset_t block, before;
	sigemptyset(&block);
	sigaddset(&block, SIGTERM);
	sigaddset(&block, SIGHUP);
	(void)sigprocmask(SIG_BLOCK, &block, &before);
	pid_t parent = getpid();
	pid_t pid = fork();
	if (pid == 0) {
		close(fds[0]);
		struct sigaction act = { .sa_handler = ask_stop };
		(void)sigaction(SIGTERM, &act, NULL);
		(void)sigaction(SIGHUP, &act, NULL);
		(void)signal(SIGPIPE, SIG_IGN);
		(void)signal(SIGWINCH, SIG_IGN);
		/* Ctrl+C in a program opened meanwhile is not for this job. */
		(void)signal(SIGINT, SIG_IGN);
		(void)signal(SIGQUIT, SIG_IGN);
		/* If tam-file dies, stop and clean up. */
		(void)prctl(PR_SET_PDEATHSIG, SIGTERM);
		if (getppid() != parent)
			stop_asked = 1;
		(void)sigprocmask(SIG_SETMASK, &before, NULL);
		struct reporter reporter = { fds[1], -1 };
		const struct tf_hooks hooks = {
			.progress = report, .cancelled = child_cancelled,
			.ctx = &reporter,
		};
		struct news news;
		memset(&news, 0, sizeof news);
		news.ended = true;
		tf_op_run(op, &hooks, &news.result);
		send(fds[1], &news);
		_exit(0);
	}
	int error = errno;
	(void)sigprocmask(SIG_SETMASK, &before, NULL);
	close(fds[1]);
	if (pid < 0) {
		close(fds[0]);
		errno = error;
		return -1;
	}
	memset(job, 0, sizeof *job);
	job->pid = pid;
	job->fd = fds[0];
	job->op = *op;
	return 0;
}

static void reap(struct tf_job *job)
{
	close(job->fd);
	while (waitpid(job->pid, NULL, 0) < 0 && errno == EINTR)
		;
	job->pid = 0;
	job->fd = -1;
}

bool tf_job_read(struct tf_job *job, struct tf_result *result)
{
	struct news news;
	while (job->pid > 0) {
		ssize_t n = read(job->fd, &news, sizeof news);
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0 && errno == EAGAIN)
			return false;
		if (n == (ssize_t)sizeof news && !news.ended) {
			job->done = news.done;
			job->total = news.total;
			continue;
		}
		if (n == (ssize_t)sizeof news) {
			*result = news.result;
		} else {
			memset(result, 0, sizeof *result);
			result->status = TF_FAILED;
			snprintf(result->what, sizeof result->what,
			         "the job ended early; check both places");
		}
		reap(job);
		return true;
	}
	return false;
}

void tf_job_cancel(const struct tf_job *job)
{
	if (job->pid > 0)
		(void)kill(job->pid, SIGTERM);
}

void tf_job_stop(struct tf_job *job, struct tf_result *result)
{
	memset(result, 0, sizeof *result);
	if (job->pid <= 0)
		return;
	tf_job_cancel(job);
	(void)fcntl(job->fd, F_SETFL, 0);
	while (!tf_job_read(job, result))
		;
}

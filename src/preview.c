/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "preview.h"

#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <time.h>
#include <unistd.h>

#define PART (64 * 1024)

static const char more_line[] = "(the first 1 MiB is shown)";

static void describe_size(const struct stat *st, char *out, size_t cap)
{
	static const char *const units[] = { "KiB", "MiB", "GiB", "TiB" };
	if (st->st_size < 1024) {
		snprintf(out, cap, "%lld bytes", (long long)st->st_size);
		return;
	}
	double value = (double)st->st_size;
	int unit = -1;
	do {
		value /= 1024;
		unit++;
	} while (value >= 1024 && unit < 3);
	snprintf(out, cap, "%.1f %s", value, units[unit]);
}

static void describe_date(time_t mtime, char *out, size_t cap)
{
	time_t now = time(NULL);
	struct tm then_tm, now_tm;
	out[0] = '\0';
	if (!localtime_r(&mtime, &then_tm) || !localtime_r(&now, &now_tm))
		return;
	double age = difftime(now, mtime);
	if (then_tm.tm_year == now_tm.tm_year &&
	    then_tm.tm_yday == now_tm.tm_yday)
		snprintf(out, cap, "today");
	else
		(void)strftime(out, cap, age >= 0 && age < 6 * 86400 ?
		               "%A" : "%Y-%m-%d", &then_tm);
}

static const char *kind_name(mode_t mode)
{
	return S_ISDIR(mode) ? "Folder" : S_ISLNK(mode) ? "Link" :
	       S_ISCHR(mode) || S_ISBLK(mode) ? "Device" :
	       S_ISFIFO(mode) ? "Pipe" : S_ISSOCK(mode) ? "Socket" : "File";
}

static void describe(struct tf_preview *p, const struct stat *st)
{
	char what[32], when[32];
	if (S_ISREG(st->st_mode))
		describe_size(st, what, sizeof what);
	else
		snprintf(what, sizeof what, "%s", kind_name(st->st_mode));
	describe_date(st->st_mtime, when, sizeof when);
	snprintf(p->about, sizeof p->about, "%s, changed %s", what, when);

	char mode[] = "rwx rwx rwx";
	for (int i = 0; i < 9; i++)
		if (!(st->st_mode & (0400u >> i)))
			mode[i + i / 3] = '-';
	if (st->st_mode & S_ISUID)
		mode[2] = mode[2] == 'x' ? 's' : 'S';
	if (st->st_mode & S_ISGID)
		mode[6] = mode[6] == 'x' ? 's' : 'S';
	if (st->st_mode & S_ISVTX)
		mode[10] = mode[10] == 'x' ? 't' : 'T';
	memcpy(p->permissions, mode, sizeof mode);
	const struct passwd *pw = getpwuid(st->st_uid);
	if (pw)
		snprintf(p->user, sizeof p->user, "%s", pw->pw_name);
	else
		snprintf(p->user, sizeof p->user, "%lu", (unsigned long)st->st_uid);
	const struct group *gr = getgrgid(st->st_gid);
	if (gr)
		snprintf(p->group, sizeof p->group, "%s", gr->gr_name);
	else
		snprintf(p->group, sizeof p->group, "%lu", (unsigned long)st->st_gid);
}

static void say(struct tf_preview *p, const char *note, bool error)
{
	snprintf(p->note, sizeof p->note, "%s", note);
	p->error = error;
}

void tf_preview_close(struct tf_preview *p)
{
	if (p->loading)
		close(p->fd);
	free(p->text);
	free(p->lines);
	memset(p, 0, sizeof *p);
}

/* Reading a file of the kernel's own can wake hardware or use up what is in
 * it, which looking around must never do. */
static bool of_the_kernel(int fd)
{
	static const unsigned long types[] = {
		0x9fa0, 0x62656572, 0x64626720, 0x74726163, 0x73636673, 0xcafe4a11
	};
	struct statfs fs;
	if (fstatfs(fd, &fs) != 0)
		return false;
	for (size_t i = 0; i < sizeof types / sizeof types[0]; i++)
		if ((unsigned long)fs.f_type == types[i])
			return true;
	return false;
}

static void open_file(struct tf_preview *p)
{
	/* The name can stand for something else by now: never wait on a pipe or
	 * follow a link. */
	int fd = open(p->path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_NOCTTY |
	              O_CLOEXEC);
	struct stat st;
	if (fd < 0) {
		say(p, strerror(errno), true);
		return;
	}
	if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) {
		say(p, "This is no longer a file", true);
	} else if (of_the_kernel(fd)) {
		say(p, "Made by the kernel as it is read: not shown", false);
	} else if (st.st_size == 0) {
		say(p, "Empty file", false);
	} else {
		p->capacity = TF_PREVIEW_MAX < st.st_size ? TF_PREVIEW_MAX :
		              (size_t)st.st_size;
		p->text = malloc(p->capacity);
		if (p->text) {
			p->fd = fd;
			p->more = st.st_size > TF_PREVIEW_MAX;
			p->loading = true;
			return;
		}
		say(p, "Out of memory", true);
	}
	close(fd);
}

static void describe_link(struct tf_preview *p)
{
	char to[PATH_MAX];
	ssize_t n = readlink(p->path, to, sizeof to - 1);
	if (n < 0) {
		say(p, strerror(errno), true);
		return;
	}
	to[n] = '\0';
	struct stat st;
	if (stat(p->path, &st) != 0) {
		int error = errno;
		say(p, error == ENOENT ? "Target is missing" :
		    strerror(error), true);
		snprintf(p->place, sizeof p->place, "%s", to);
		return;
	}
	char real[PATH_MAX];
	snprintf(p->place, sizeof p->place, "%s",
	         realpath(p->path, real) ? real : to);
}

void tf_preview_show(struct tf_preview *p, const char *dir, const char *name)
{
	tf_preview_close(p);
	size_t len = strlen(dir);
	const char *sep = len && dir[len - 1] == '/' ? "" : "/";
	if (snprintf(p->path, sizeof p->path, "%s%s%s", dir, sep, name) >=
	    (int)sizeof p->path) {
		p->path[0] = '\0';
		return;
	}
	snprintf(p->name, sizeof p->name, "%s", name);
	struct stat st;
	if (lstat(p->path, &st) != 0) {
		say(p, strerror(errno), true);
		return;
	}
	describe(p, &st);
	if (S_ISLNK(st.st_mode))
		describe_link(p);
	else if (S_ISREG(st.st_mode))
		open_file(p);
}

static bool add_line(struct tf_preview *p, size_t start)
{
	if (p->line_count == p->line_capacity) {
		size_t next = p->line_capacity ? p->line_capacity * 2 : 256;
		size_t *lines = realloc(p->lines, next * sizeof *lines);
		if (!lines)
			return false;
		p->lines = lines;
		p->line_capacity = next;
	}
	p->lines[p->line_count++] = start;
	return true;
}

/* Show no text, only `note`. */
static void give_up(struct tf_preview *p, const char *note, bool error)
{
	p->len = p->line_count = 0;
	p->more = false;
	say(p, note, error);
}

void tf_preview_step(struct tf_preview *p)
{
	if (!p->loading)
		return;
	/* A file that has grown since is cut at the size it had. */
	size_t room = p->capacity - p->len;
	ssize_t n = room ? read(p->fd, p->text + p->len,
	                        room < PART ? room : PART) : 0;
	if (n < 0 && errno == EINTR)
		return;
	if (n <= 0) {
		int error = errno;
		close(p->fd);
		p->loading = false;
		if (n < 0)
			give_up(p, strerror(error), true);
		else
			p->more = p->more && p->len == p->capacity;
		return;
	}
	size_t from = p->len;
	p->len += (size_t)n;
	bool ok = true;
	if (memchr(p->text + from, '\0', (size_t)n)) {
		close(p->fd);
		p->loading = false;
		give_up(p, "Not text: contents not shown", false);
		return;
	}
	if (from == 0)
		ok = add_line(p, 0);
	for (size_t i = from; ok && i < p->len; i++)
		if (p->text[i] == '\n')
			ok = add_line(p, i + 1);
	if (!ok) {
		close(p->fd);
		p->loading = false;
		give_up(p, "Out of memory", true);
	}
}

/* A newline at the end closes the last line and starts no other. */
static size_t text_lines(const struct tf_preview *p)
{
	size_t n = p->line_count;
	return n && p->lines[n - 1] == p->len ? n - 1 : n;
}

size_t tf_preview_count(const struct tf_preview *p)
{
	return text_lines(p) + (p->more && !p->loading ? 1 : 0);
}

const char *tf_preview_line(const struct tf_preview *p, size_t index,
                            size_t *len)
{
	if (index >= text_lines(p)) {
		*len = p->more ? sizeof more_line - 1 : 0;
		return more_line;
	}
	size_t start = p->lines[index];
	size_t end = index + 1 < p->line_count ? p->lines[index + 1] : p->len;
	if (end > start && p->text[end - 1] == '\n')
		end--;
	if (end > start && p->text[end - 1] == '\r')
		end--;
	*len = end - start;
	return p->text + start;
}

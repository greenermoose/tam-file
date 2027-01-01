/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _DEFAULT_SOURCE
#include "find.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <unistd.h>

static int ascii_fold(unsigned char c)
{
	return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c;
}

static bool substr_match(const char *haystack, const char *needle)
{
	size_t hlen = strlen(haystack);
	size_t nlen = strlen(needle);
	if (nlen == 0)
		return true;
	if (nlen > hlen)
		return false;
	for (size_t i = 0; i + nlen <= hlen; i++) {
		size_t j = 0;
		while (j < nlen &&
		       ascii_fold((unsigned char)haystack[i + j]) ==
		       ascii_fold((unsigned char)needle[j]))
			j++;
		if (j == nlen)
			return true;
	}
	return false;
}

static bool is_kernel_magic(unsigned long f_type)
{
	/* procfs, sysfs, debugfs, tracefs, securityfs, efivarfs */
	static const unsigned long types[] = {
		0x9fa0, 0x62656572, 0x64626720, 0x74726163, 0x73636673, 0xcafe4a11
	};
	for (size_t i = 0; i < sizeof types / sizeof types[0]; i++)
		if (f_type == types[i])
			return true;
	return false;
}

static bool is_kernel_path(const char *path)
{
	static const char *const prefixes[] = { "/proc", "/sys", "/dev" };
	for (size_t i = 0; i < sizeof prefixes / sizeof prefixes[0]; i++) {
		size_t len = strlen(prefixes[i]);
		if (strncmp(path, prefixes[i], len) == 0 &&
		    (path[len] == '\0' || path[len] == '/'))
			return true;
	}
	struct statfs fs;
	return statfs(path, &fs) == 0 && is_kernel_magic((unsigned long)fs.f_type);
}

static bool is_kernel_dir_fd(int dfd, const char *name, const char *full)
{
	static const char *const prefixes[] = { "/proc", "/sys", "/dev" };
	for (size_t i = 0; i < sizeof prefixes / sizeof prefixes[0]; i++) {
		size_t len = strlen(prefixes[i]);
		if (strncmp(full, prefixes[i], len) == 0 &&
		    (full[len] == '\0' || full[len] == '/'))
			return true;
	}
	int fd = openat(dfd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW |
	                O_NONBLOCK | O_CLOEXEC);
	if (fd < 0)
		return false;
	struct statfs fs;
	bool kernel = fstatfs(fd, &fs) == 0 &&
	              is_kernel_magic((unsigned long)fs.f_type);
	close(fd);
	return kernel;
}

static enum tf_entry_kind kind_from_mode(mode_t mode)
{
	if (S_ISLNK(mode))
		return TF_ENTRY_SYMLINK;
	if (S_ISDIR(mode))
		return TF_ENTRY_DIRECTORY;
	if (S_ISREG(mode))
		return TF_ENTRY_FILE;
	if (S_ISFIFO(mode))
		return TF_ENTRY_FIFO;
	if (S_ISSOCK(mode))
		return TF_ENTRY_SOCKET;
	if (S_ISCHR(mode) || S_ISBLK(mode))
		return TF_ENTRY_DEVICE;
	return TF_ENTRY_OTHER;
}

static void free_hits(struct tf_find *f)
{
	for (size_t i = 0; i < f->count; i++) {
		free(f->hits[i].path);
		free(f->hits[i].rel);
	}
	free(f->hits);
	f->hits = NULL;
	f->count = 0;
	f->cap = 0;
}

static void free_stack(struct tf_find *f)
{
	for (size_t i = 0; i < f->stack_count; i++) {
		if (f->stack[i].stream)
			closedir((DIR *)f->stack[i].stream);
		free(f->stack[i].dir);
	}
	free(f->stack);
	f->stack = NULL;
	f->stack_count = 0;
	f->stack_cap = 0;
}

void tf_find_init(struct tf_find *f)
{
	memset(f, 0, sizeof *f);
}

void tf_find_clear(struct tf_find *f)
{
	if (!f)
		return;
	free_hits(f);
	free_stack(f);
	if (f->regex_ok) {
		regfree(&f->compiled);
		f->regex_ok = false;
	}
	f->root[0] = '\0';
	f->pattern[0] = '\0';
	f->error[0] = '\0';
	f->loading = false;
	f->complete = false;
	f->truncated = false;
}

void tf_find_free(struct tf_find *f)
{
	tf_find_clear(f);
}

static bool push_dir(struct tf_find *f, const char *dir_path)
{
	if (f->stack_count == f->stack_cap) {
		size_t next = f->stack_cap ? f->stack_cap * 2 : 32;
		struct tf_find_frame *arr =
			realloc(f->stack, next * sizeof *arr);
		if (!arr)
			return false;
		f->stack = arr;
		f->stack_cap = next;
	}
	char *copy = strdup(dir_path);
	if (!copy)
		return false;
	f->stack[f->stack_count].dir = copy;
	f->stack[f->stack_count].stream = NULL;
	f->stack_count++;
	return true;
}

static bool push_hit(struct tf_find *f, const char *path, const char *rel,
                     enum tf_entry_kind kind, bool broken)
{
	if (f->count >= TF_FIND_MAX_RESULTS) {
		f->truncated = true;
		return false;
	}
	if (f->count == f->cap) {
		size_t next = f->cap ? f->cap * 2 : 32;
		if (next > TF_FIND_MAX_RESULTS)
			next = TF_FIND_MAX_RESULTS;
		struct tf_find_hit *arr =
			realloc(f->hits, next * sizeof *arr);
		if (!arr)
			return false;
		f->hits = arr;
		f->cap = next;
	}
	char *pc = strdup(path);
	char *rc = strdup(rel);
	if (!pc || !rc) {
		free(pc);
		free(rc);
		return false;
	}
	f->hits[f->count++] = (struct tf_find_hit){
		.path = pc, .rel = rc, .kind = kind, .broken_link = broken
	};
	return true;
}

static const char *relative_of(const char *root, const char *full)
{
	size_t rlen = strlen(root);
	if (rlen == 1 && root[0] == '/')
		return full[0] == '/' ? full + 1 : full;
	if (strncmp(full, root, rlen) == 0 && full[rlen] == '/')
		return full + rlen + 1;
	return full;
}

static bool matches(struct tf_find *f, const char *target)
{
	if (f->regex)
		return f->regex_ok && regexec(&f->compiled, target, 0, NULL, 0) == 0;
	return substr_match(target, f->pattern);
}

int tf_find_start(struct tf_find *f, const char *root_dir,
                  const char *pattern, bool regex, bool show_hidden)
{
	tf_find_clear(f);
	if (!root_dir || !*root_dir || !pattern || !*pattern)
		return 0;
	snprintf(f->root, sizeof f->root, "%s", root_dir);
	snprintf(f->pattern, sizeof f->pattern, "%s", pattern);
	f->regex = regex;
	f->show_hidden = show_hidden;
	f->match_rel = strchr(pattern, '/') != NULL;
	f->skip_kernel = !is_kernel_path(root_dir);
	if (regex) {
		int rc = regcomp(&f->compiled, pattern,
		                 REG_EXTENDED | REG_ICASE | REG_NOSUB);
		if (rc != 0) {
			char msg[128];
			regerror(rc, &f->compiled, msg, sizeof msg);
			snprintf(f->error, sizeof f->error, "Invalid regex: %s", msg);
			f->complete = true;
			return -1;
		}
		f->regex_ok = true;
	}
	if (!push_dir(f, root_dir)) {
		snprintf(f->error, sizeof f->error, "out of memory");
		f->complete = true;
		return -1;
	}
	f->loading = true;
	return 0;
}

bool tf_find_step(struct tf_find *f, size_t budget_entries)
{
	if (!f || !f->loading)
		return false;
	if (budget_entries == 0)
		budget_entries = 256;
	size_t used = 0;
	while (used < budget_entries && f->stack_count > 0 && !f->truncated) {
		struct tf_find_frame *top = &f->stack[f->stack_count - 1];
		if (!top->stream) {
			DIR *dir = opendir(top->dir);
			if (!dir) {
				if (f->stack_count == 1)
					snprintf(f->error, sizeof f->error,
					         "Cannot search folder: %s", strerror(errno));
				free(top->dir);
				f->stack_count--;
				used++;
				continue;
			}
			top->stream = dir;
		}
		DIR *dir = (DIR *)top->stream;
		int dfd = dirfd(dir);
		errno = 0;
		struct dirent *item = readdir(dir);
		if (!item) {
			if (errno && f->stack_count == 1)
				snprintf(f->error, sizeof f->error,
				         "Cannot read folder: %s", strerror(errno));
			closedir(dir);
			free(top->dir);
			f->stack_count--;
			continue;
		}
		used++;
		if (strcmp(item->d_name, ".") == 0 ||
		    strcmp(item->d_name, "..") == 0)
			continue;
		if (!f->show_hidden && item->d_name[0] == '.')
			continue;
		bool root_top = strcmp(top->dir, "/") == 0;
		char full[PATH_MAX];
		int n = snprintf(full, sizeof full, "%s%s%s", top->dir,
		                 root_top ? "" : "/", item->d_name);
		if (n < 0 || n >= PATH_MAX)
			continue;
		struct stat st;
		if (fstatat(dfd >= 0 ? dfd : AT_FDCWD,
		            dfd >= 0 ? item->d_name : full,
		            &st, AT_SYMLINK_NOFOLLOW) != 0)
			continue;
		enum tf_entry_kind kind = kind_from_mode(st.st_mode);
		bool broken = false;
		if (kind == TF_ENTRY_SYMLINK) {
			struct stat target;
			broken = fstatat(dfd >= 0 ? dfd : AT_FDCWD,
			                 dfd >= 0 ? item->d_name : full,
			                 &target, 0) != 0;
		}
		const char *rel = relative_of(f->root, full);
		if (matches(f, f->match_rel ? rel : item->d_name)) {
			if (!push_hit(f, full, rel, kind, broken))
				break;
		}
		if (kind == TF_ENTRY_DIRECTORY) {
			if (f->skip_kernel && dfd >= 0 &&
			    is_kernel_dir_fd(dfd, item->d_name, full))
				continue;
			(void)push_dir(f, full);
		}
	}
	if (f->stack_count == 0 || f->truncated) {
		free_stack(f);
		f->loading = false;
		f->complete = true;
	}
	return used > 0;
}

const struct tf_find_hit *tf_find_get(const struct tf_find *f, size_t index)
{
	if (!f || index >= f->count)
		return NULL;
	return &f->hits[index];
}

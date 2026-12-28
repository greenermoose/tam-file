/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _DEFAULT_SOURCE
#include "browser.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>
#ifdef __linux__
#include <linux/stat.h>
#endif

struct entry_meta {
	enum tf_entry_kind kind;
	off_t size;
	time_t btime;
	time_t mtime;
	dev_t device;
	ino_t inode;
	bool has_btime;
	bool broken_link;
};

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

static bool stat_entry(int dirfd, const char *name, struct entry_meta *out)
{
	memset(out, 0, sizeof *out);
	mode_t mode = 0;
	bool got = false;
#if defined(__linux__) && defined(SYS_statx) && defined(STATX_BTIME)
	struct statx stx;
	memset(&stx, 0, sizeof stx);
	if (syscall(SYS_statx, dirfd, name, AT_SYMLINK_NOFOLLOW,
	            STATX_BASIC_STATS | STATX_BTIME, &stx) == 0) {
		mode = stx.stx_mode;
		out->size = (off_t)stx.stx_size;
		out->mtime = (time_t)stx.stx_mtime.tv_sec;
		if (stx.stx_mask & STATX_BTIME) {
			out->btime = (time_t)stx.stx_btime.tv_sec;
			out->has_btime = true;
		}
		out->device = ((dev_t)stx.stx_dev_major << 8) |
		              (dev_t)stx.stx_dev_minor;
		out->inode = (ino_t)stx.stx_ino;
		got = true;
	} else if (errno != ENOSYS && errno != EPERM) {
		return false;
	}
#endif
	if (!got) {
		struct stat st;
		if (fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) != 0)
			return false;
		mode = st.st_mode;
		out->size = st.st_size;
		out->mtime = st.st_mtime;
		out->device = st.st_dev;
		out->inode = st.st_ino;
	}
	out->kind = kind_from_mode(mode);
	if (out->kind == TF_ENTRY_SYMLINK) {
		struct stat target;
		out->broken_link = fstatat(dirfd, name, &target, 0) != 0;
	}
	return true;
}

static void entry_free(struct tf_browser_entry *entry)
{
	free(entry->name);
	entry->name = NULL;
}

static void visible_free(struct tf_browser *browser)
{
	free(browser->visible);
	browser->visible = NULL;
	browser->visible_count = 0;
	browser->visible_capacity = 0;
}

void tf_browser_cancel(struct tf_browser *browser)
{
	if (!browser)
		return;
	if (browser->stream)
		closedir((DIR *)browser->stream);
	for (size_t i = 0; i < browser->count; i++)
		entry_free(&browser->entries[i]);
	free(browser->entries);
	visible_free(browser);
	free(browser->path);
	memset(browser, 0, sizeof *browser);
}

bool tf_browser_sort_default_desc(enum tf_sort_mode mode)
{
	return mode == TF_SORT_SIZE || mode == TF_SORT_CREATED ||
	       mode == TF_SORT_MTIME;
}

int tf_browser_start(struct tf_browser *browser, const char *path,
                     bool show_hidden)
{
	if (!browser || !path)
		return -1;
	tf_browser_cancel(browser);
	browser->path = strdup(path);
	if (!browser->path)
		return -1;
	browser->show_hidden = show_hidden;
	browser->sort_mode = TF_SORT_NAME;
	browser->sort_desc = false;
	DIR *dir = opendir(path);
	if (!dir) {
		browser->failed = true;
		snprintf(browser->error, sizeof browser->error,
		         "%s", strerror(errno));
		browser->complete = true;
		return -1;
	}
	browser->stream = dir;
	return 0;
}

static bool append_entry(struct tf_browser *browser, const char *name,
                         const struct entry_meta *meta)
{
	if (browser->count == browser->capacity) {
		size_t next = browser->capacity ? browser->capacity * 2 : 64;
		struct tf_browser_entry *entries =
			realloc(browser->entries, next * sizeof *entries);
		if (!entries)
			return false;
		browser->entries = entries;
		browser->capacity = next;
	}
	struct tf_browser_entry *entry = &browser->entries[browser->count];
	memset(entry, 0, sizeof *entry);
	entry->name = strdup(name);
	if (!entry->name)
		return false;
	entry->kind = meta->kind;
	entry->size = meta->size;
	entry->btime = meta->btime;
	entry->mtime = meta->mtime;
	entry->device = meta->device;
	entry->inode = meta->inode;
	entry->has_btime = meta->has_btime;
	entry->broken_link = meta->broken_link;
	browser->count++;
	return true;
}

bool tf_browser_step(struct tf_browser *browser, size_t batch)
{
	if (!browser || browser->complete)
		return false;
	DIR *dir = (DIR *)browser->stream;
	if (!dir) {
		browser->failed = true;
		snprintf(browser->error, sizeof browser->error,
		         "directory stream unavailable");
		browser->complete = true;
		return false;
	}
	if (batch == 0)
		batch = 64;
	int dfd = dirfd(dir);

	for (size_t read_count = 0; read_count < batch;) {
		errno = 0;
		struct dirent *item = readdir(dir);
		if (!item) {
			if (errno != 0) {
				browser->failed = true;
				snprintf(browser->error, sizeof browser->error,
				         "%s", strerror(errno));
			}
			closedir(dir);
			browser->stream = NULL;
			browser->complete = true;
			tf_browser_sort(browser);
			return true;
		}
		read_count++;
		if (strcmp(item->d_name, ".") == 0 ||
		    strcmp(item->d_name, "..") == 0)
			continue;
		if (!browser->show_hidden && item->d_name[0] == '.') {
			browser->skipped_hidden = true;
			continue;
		}

		struct entry_meta meta;
		if (dfd >= 0) {
			(void)stat_entry(dfd, item->d_name, &meta);
		} else {
			char full[PATH_MAX];
			if (snprintf(full, sizeof full, "%s/%s",
			             browser->path, item->d_name) >= (int)sizeof full) {
				browser->failed = true;
				snprintf(browser->error, sizeof browser->error,
				         "path too long");
				continue;
			}
			(void)stat_entry(AT_FDCWD, full, &meta);
		}
		if (browser->dirs_only && meta.kind != TF_ENTRY_DIRECTORY)
			continue;
		if (!append_entry(browser, item->d_name, &meta)) {
			browser->failed = true;
			snprintf(browser->error, sizeof browser->error,
			         "out of memory");
			closedir(dir);
			browser->stream = NULL;
			browser->complete = true;
			tf_browser_sort(browser);
			return true;
		}
	}
	return true;
}

static int ascii_fold(unsigned char c)
{
	if (c >= 'A' && c <= 'Z')
		return c - 'A' + 'a';
	return c;
}

static int name_compare(const char *left, const char *right)
{
	return strcoll(left ? left : "", right ? right : "");
}

static int natural_compare(const char *left, const char *right)
{
	const unsigned char *a = (const unsigned char *)(left ? left : "");
	const unsigned char *b = (const unsigned char *)(right ? right : "");
	while (*a && *b) {
		if (isdigit(*a) && isdigit(*b)) {
			unsigned long av = 0;
			unsigned long bv = 0;
			do {
				av = av * 10 + (unsigned long)(*a - '0');
				a++;
			} while (isdigit(*a));
			do {
				bv = bv * 10 + (unsigned long)(*b - '0');
				b++;
			} while (isdigit(*b));
			if (av != bv)
				return av < bv ? -1 : 1;
			continue;
		}
		int ac = ascii_fold(*a);
		int bc = ascii_fold(*b);
		if (ac != bc)
			return ac < bc ? -1 : 1;
		a++;
		b++;
	}
	if (*a)
		return 1;
	if (*b)
		return -1;
	return 0;
}

static const char *extension_of(const char *name)
{
	const char *dot = name ? strrchr(name, '.') : NULL;
	return dot && dot != name ? dot + 1 : "";
}

static int browser_entry_compare(const void *left, const void *right,
                                 enum tf_sort_mode mode, bool desc)
{
	const struct tf_browser_entry *a = left;
	const struct tf_browser_entry *b = right;
	if (a->up || b->up)
		return b->up - a->up;
	if (a->kind == TF_ENTRY_DIRECTORY && b->kind != TF_ENTRY_DIRECTORY)
		return -1;
	if (a->kind != TF_ENTRY_DIRECTORY && b->kind == TF_ENTRY_DIRECTORY)
		return 1;
	int result = 0;
	switch (mode) {
	case TF_SORT_NATURAL:
		result = natural_compare(a->name, b->name);
		if (desc)
			result = -result;
		break;
	case TF_SORT_SIZE:
		if (a->kind == TF_ENTRY_DIRECTORY &&
		    b->kind == TF_ENTRY_DIRECTORY) {
			/* Directories have no meaningful byte size; sort by name. */
			return name_compare(a->name, b->name);
		}
		if (a->kind == TF_ENTRY_FILE && b->kind != TF_ENTRY_FILE)
			return -1;
		if (a->kind != TF_ENTRY_FILE && b->kind == TF_ENTRY_FILE)
			return 1;
		if (a->kind == TF_ENTRY_FILE && b->kind == TF_ENTRY_FILE &&
		    a->size != b->size)
			return (a->size < b->size ? -1 : 1) * (desc ? -1 : 1);
		break;
	case TF_SORT_CREATED:
		if (a->has_btime != b->has_btime)
			return a->has_btime ? -1 : 1;
		if (a->has_btime && a->btime != b->btime)
			return (a->btime < b->btime ? -1 : 1) * (desc ? -1 : 1);
		break;
	case TF_SORT_MTIME:
		if (a->mtime != b->mtime)
			return (a->mtime < b->mtime ? -1 : 1) * (desc ? -1 : 1);
		break;
	case TF_SORT_EXTENSION:
		result = name_compare(extension_of(a->name),
		                      extension_of(b->name));
		if (desc)
			result = -result;
		break;
	case TF_SORT_NAME:
	default:
		result = name_compare(a->name, b->name);
		if (desc)
			result = -result;
		break;
	}
	if (result)
		return result;
	return name_compare(a->name, b->name);
}

struct tf_sort_context {
	enum tf_sort_mode mode;
	bool desc;
};

static struct tf_sort_context sort_context;

static int entry_compare(const void *left, const void *right)
{
	return browser_entry_compare(left, right, sort_context.mode,
	                             sort_context.desc);
}

static bool filter_match(const char *name, const char *filter)
{
	if (!filter || !*filter)
		return true;
	if (!name)
		return false;
	size_t name_len = strlen(name);
	size_t filter_len = strlen(filter);
	if (filter_len > name_len)
		return false;
	for (size_t i = 0; i + filter_len <= name_len; i++) {
		size_t j = 0;
		for (; j < filter_len; j++) {
			if (ascii_fold((unsigned char)name[i + j]) !=
			    ascii_fold((unsigned char)filter[j]))
				break;
		}
		if (j == filter_len)
			return true;
	}
	return false;
}

static void rebuild_visible(struct tf_browser *browser)
{
	if (!browser)
		return;
	if (browser->visible_capacity < browser->count) {
		size_t next = browser->count ? browser->count : 1;
		size_t *visible = realloc(browser->visible,
		                          next * sizeof *visible);
		if (!visible)
			return;
		browser->visible = visible;
		browser->visible_capacity = next;
	}
	browser->visible_count = 0;
	for (size_t i = 0; i < browser->count; i++) {
		if (*browser->filter && browser->entries[i].up)
			continue;
		if (filter_match(browser->entries[i].name, browser->filter))
			browser->visible[browser->visible_count++] = i;
	}
}

size_t tf_browser_up_rows(const struct tf_browser *browser)
{
	const struct tf_browser_entry *entry = tf_browser_get(browser, 0);
	return entry && entry->up ? 1 : 0;
}

void tf_browser_add_up(struct tf_browser *browser, const char *label)
{
	struct entry_meta meta;
	if (!browser || !browser->path || !label)
		return;
	(void)stat_entry(AT_FDCWD, browser->path, &meta);
	meta.kind = TF_ENTRY_DIRECTORY;
	meta.broken_link = false;
	if (!append_entry(browser, label, &meta))
		return;
	browser->entries[browser->count - 1].up = true;
	tf_browser_sort(browser);
}

size_t tf_browser_index(const struct tf_browser *browser, const char *name)
{
	for (size_t i = 0; browser && i < browser->visible_count; i++) {
		const struct tf_browser_entry *entry = tf_browser_get(browser, i);
		if (!entry->up && strcmp(entry->name, name) == 0)
			return i;
	}
	return SIZE_MAX;
}

bool tf_browser_include(struct tf_browser *browser, const char *name)
{
	char full[PATH_MAX];
	struct entry_meta meta;
	if (!browser || !browser->path || !*name)
		return false;
	for (size_t i = 0; i < browser->count; i++)
		if (!browser->entries[i].up &&
		    strcmp(browser->entries[i].name, name) == 0)
			return true;
	if (snprintf(full, sizeof full, "%s/%s", browser->path, name) >=
	    (int)sizeof full || !stat_entry(AT_FDCWD, full, &meta) ||
	    !append_entry(browser, name, &meta))
		return false;
	tf_browser_sort(browser);
	return true;
}

void tf_browser_sort(struct tf_browser *browser)
{
	if (!browser)
		return;
	if (browser->count >= 2) {
		sort_context.mode = browser->sort_mode;
		sort_context.desc = browser->sort_desc;
		qsort(browser->entries, browser->count,
		      sizeof *browser->entries, entry_compare);
	}
	rebuild_visible(browser);
}

void tf_browser_set_sort_dir(struct tf_browser *browser,
                             enum tf_sort_mode mode, bool desc)
{
	if (!browser || mode >= TF_SORT_COUNT)
		return;
	browser->sort_mode = mode;
	browser->sort_desc = desc;
	tf_browser_sort(browser);
}

void tf_browser_set_sort(struct tf_browser *browser,
                         enum tf_sort_mode mode)
{
	if (!browser || mode >= TF_SORT_COUNT)
		return;
	tf_browser_set_sort_dir(browser, mode,
	                        tf_browser_sort_default_desc(mode));
}

void tf_browser_toggle_sort(struct tf_browser *browser,
                            enum tf_sort_mode mode)
{
	if (!browser || mode >= TF_SORT_COUNT)
		return;
	if (mode == TF_SORT_NAME) {
		bool desc = browser->sort_mode == TF_SORT_NAME &&
		            !browser->sort_desc;
		tf_browser_set_sort_dir(browser, TF_SORT_NAME, desc);
		return;
	}
	if (browser->sort_mode != mode)
		tf_browser_set_sort_dir(browser, mode, false);
	else if (!browser->sort_desc)
		tf_browser_set_sort_dir(browser, mode, true);
	else
		tf_browser_set_sort_dir(browser, TF_SORT_NAME, false);
}

void tf_browser_set_filter(struct tf_browser *browser,
                           const char *filter)
{
	if (!browser)
		return;
	if (!filter)
		filter = "";
	size_t len = strlen(filter);
	if (len >= sizeof browser->filter)
		len = sizeof browser->filter - 1;
	memcpy(browser->filter, filter, len);
	browser->filter[len] = '\0';
	rebuild_visible(browser);
}

const char *tf_browser_sort_name(enum tf_sort_mode mode)
{
	static const char *names[TF_SORT_COUNT] = {
		"name", "natural", "size", "created", "updated", "extension"
	};
	if (mode >= TF_SORT_COUNT)
		return "name";
	return names[mode];
}

const struct tf_browser_entry *tf_browser_get(
	const struct tf_browser *browser, size_t index)
{
	if (!browser || index >= browser->visible_count)
		return NULL;
	return &browser->entries[browser->visible[index]];
}

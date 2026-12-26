/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "browser.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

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

static bool append_entry(struct tf_browser *browser,
                         const char *name, const struct stat *st)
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
	entry->size = st->st_size;
	entry->mtime = st->st_mtime;
	entry->device = st->st_dev;
	entry->inode = st->st_ino;
	if (S_ISLNK(st->st_mode))
		entry->kind = TF_ENTRY_SYMLINK;
	else if (S_ISDIR(st->st_mode))
		entry->kind = TF_ENTRY_DIRECTORY;
	else if (S_ISREG(st->st_mode))
		entry->kind = TF_ENTRY_FILE;
	else
		entry->kind = TF_ENTRY_OTHER;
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

		char full[PATH_MAX];
		if (snprintf(full, sizeof full, "%s/%s",
		             browser->path, item->d_name) >= (int)sizeof full) {
			browser->failed = true;
			snprintf(browser->error, sizeof browser->error,
			         "path too long");
			continue;
		}
		struct stat st;
		if (lstat(full, &st) != 0) {
			memset(&st, 0, sizeof st);
			st.st_size = 0;
			st.st_mtime = 0;
		}
		if (browser->dirs_only && !S_ISDIR(st.st_mode))
			continue;
		if (!append_entry(browser, item->d_name, &st)) {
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
                                 enum tf_sort_mode mode)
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
		break;
	case TF_SORT_SIZE:
		if (a->size != b->size)
			return a->size > b->size ? -1 : 1;
		break;
	case TF_SORT_MTIME:
		if (a->mtime != b->mtime)
			return a->mtime > b->mtime ? -1 : 1;
		break;
	case TF_SORT_EXTENSION:
		result = name_compare(extension_of(a->name),
		                      extension_of(b->name));
		break;
	case TF_SORT_NAME:
	default:
		result = name_compare(a->name, b->name);
		break;
	}
	if (result)
		return result;
	return name_compare(a->name, b->name);
}

struct tf_sort_context {
	enum tf_sort_mode mode;
};

static struct tf_sort_context sort_context;

static int entry_compare(const void *left, const void *right)
{
	return browser_entry_compare(left, right, sort_context.mode);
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
	struct stat st;
	if (!browser || !browser->path || !label)
		return;
	if (stat(browser->path, &st) != 0)
		memset(&st, 0, sizeof st);
	if (!append_entry(browser, label, &st))
		return;
	browser->entries[browser->count - 1].kind = TF_ENTRY_DIRECTORY;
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
	struct stat st;
	if (!browser || !browser->path || !*name)
		return false;
	for (size_t i = 0; i < browser->count; i++)
		if (!browser->entries[i].up &&
		    strcmp(browser->entries[i].name, name) == 0)
			return true;
	if (snprintf(full, sizeof full, "%s/%s", browser->path, name) >=
	    (int)sizeof full || lstat(full, &st) != 0 ||
	    !append_entry(browser, name, &st))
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
		qsort(browser->entries, browser->count,
		      sizeof *browser->entries, entry_compare);
	}
	rebuild_visible(browser);
}

void tf_browser_set_sort(struct tf_browser *browser,
                         enum tf_sort_mode mode)
{
	if (!browser || mode >= TF_SORT_COUNT)
		return;
	browser->sort_mode = mode;
	tf_browser_sort(browser);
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
		"name", "natural", "size", "mtime", "extension"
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

/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "browser.h"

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

void tf_browser_cancel(struct tf_browser *browser)
{
	if (!browser)
		return;
	if (browser->stream)
		closedir((DIR *)browser->stream);
	for (size_t i = 0; i < browser->count; i++)
		entry_free(&browser->entries[i]);
	free(browser->entries);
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
		if (!browser->show_hidden && item->d_name[0] == '.')
			continue;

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

static int entry_compare(const void *left, const void *right)
{
	const struct tf_browser_entry *a = left;
	const struct tf_browser_entry *b = right;
	if (a->kind == TF_ENTRY_DIRECTORY && b->kind != TF_ENTRY_DIRECTORY)
		return -1;
	if (a->kind != TF_ENTRY_DIRECTORY && b->kind == TF_ENTRY_DIRECTORY)
		return 1;
	return strcoll(a->name, b->name);
}

void tf_browser_sort(struct tf_browser *browser)
{
	if (!browser || browser->count < 2)
		return;
	qsort(browser->entries, browser->count,
	      sizeof *browser->entries, entry_compare);
}

const struct tf_browser_entry *tf_browser_get(
	const struct tf_browser *browser, size_t index)
{
	if (!browser || index >= browser->count)
		return NULL;
	return &browser->entries[index];
}

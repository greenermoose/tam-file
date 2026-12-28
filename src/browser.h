/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef TAM_FILE_BROWSER_H
#define TAM_FILE_BROWSER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <time.h>

enum tf_entry_kind {
	TF_ENTRY_OTHER = 0,
	TF_ENTRY_FILE,
	TF_ENTRY_DIRECTORY,
	TF_ENTRY_SYMLINK,
	TF_ENTRY_FIFO,
	TF_ENTRY_SOCKET,
	TF_ENTRY_DEVICE
};

enum tf_sort_mode {
	TF_SORT_NAME = 0,
	TF_SORT_NATURAL,
	TF_SORT_SIZE,
	TF_SORT_CREATED,
	TF_SORT_MTIME,
	TF_SORT_EXTENSION,
	TF_SORT_COUNT
};

struct tf_browser_entry {
	char *name;
	enum tf_entry_kind kind;
	off_t size;
	time_t btime;
	time_t mtime;
	dev_t device;
	ino_t inode;
	bool has_btime;
	bool broken_link;
	bool up; /* the folder that holds the others, not one of them */
};

struct tf_browser {
	char *path;
	void *stream;
	struct tf_browser_entry *entries;
	size_t count;
	size_t capacity;
	size_t *visible;
	size_t visible_count;
	size_t visible_capacity;
	enum tf_sort_mode sort_mode;
	bool sort_desc;
	char filter[128];
	bool show_hidden;
	bool dirs_only; /* set after tf_browser_start: list only folders */
	bool skipped_hidden; /* there are hidden entries that are not listed */
	bool complete;
	bool failed;
	char error[160];
};

int tf_browser_start(struct tf_browser *browser, const char *path,
                     bool show_hidden);
/* List `label` (".." or "/"), standing for the folder that is being listed,
 * before every entry. A narrowed list leaves it out. */
void tf_browser_add_up(struct tf_browser *browser, const char *label);
/* The number of those rows shown: 0 or 1. */
size_t tf_browser_up_rows(const struct tf_browser *browser);
void tf_browser_cancel(struct tf_browser *browser);
bool tf_browser_step(struct tf_browser *browser, size_t batch);
void tf_browser_sort(struct tf_browser *browser);
bool tf_browser_sort_default_desc(enum tf_sort_mode mode);
void tf_browser_set_sort(struct tf_browser *browser,
                         enum tf_sort_mode mode);
void tf_browser_set_sort_dir(struct tf_browser *browser,
                             enum tf_sort_mode mode, bool desc);
void tf_browser_toggle_sort(struct tf_browser *browser,
                            enum tf_sort_mode mode);
void tf_browser_set_filter(struct tf_browser *browser,
                           const char *filter);
const char *tf_browser_sort_name(enum tf_sort_mode mode);
/* The visible row called `name`, or SIZE_MAX. */
size_t tf_browser_index(const struct tf_browser *browser, const char *name);
/* List `name` though it is hidden. False when there is no such file. */
bool tf_browser_include(struct tf_browser *browser, const char *name);
const struct tf_browser_entry *tf_browser_get(
	const struct tf_browser *browser, size_t index);

#endif

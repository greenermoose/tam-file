/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef TAM_FILE_BROWSER_H
#define TAM_FILE_BROWSER_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>
#include <time.h>

enum tf_entry_kind {
	TF_ENTRY_OTHER = 0,
	TF_ENTRY_FILE,
	TF_ENTRY_DIRECTORY,
	TF_ENTRY_SYMLINK
};

struct tf_browser_entry {
	char *name;
	enum tf_entry_kind kind;
	off_t size;
	time_t mtime;
	dev_t device;
	ino_t inode;
};

struct tf_browser {
	char *path;
	void *stream;
	struct tf_browser_entry *entries;
	size_t count;
	size_t capacity;
	bool show_hidden;
	bool complete;
	bool failed;
	char error[160];
};

int tf_browser_start(struct tf_browser *browser, const char *path,
                     bool show_hidden);
void tf_browser_cancel(struct tf_browser *browser);
bool tf_browser_step(struct tf_browser *browser, size_t batch);
void tf_browser_sort(struct tf_browser *browser);
const struct tf_browser_entry *tf_browser_get(
	const struct tf_browser *browser, size_t index);

#endif

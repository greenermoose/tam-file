/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Incremental recursive file and folder finder.
 *
 * Searches outward from `root_dir` using an explicit directory stack so huge
 * trees never block the UI or exhaust the call stack. Matches basenames by
 * default (or relative paths when the pattern contains '/'). Supports literal
 * case-insensitive substring matching and POSIX extended regular expressions.
 */
#ifndef TAM_FILE_FIND_H
#define TAM_FILE_FIND_H

#include "browser.h"

#include <limits.h>
#include <regex.h>
#include <stdbool.h>
#include <stddef.h>

#define TF_FIND_MAX_RESULTS 500

struct tf_find_hit {
	char *path;
	char *rel;
	enum tf_entry_kind kind;
	bool broken_link;
};

struct tf_find_frame {
	char *dir;
	void *stream; /* DIR * */
};

struct tf_find {
	char root[PATH_MAX];
	char pattern[256];
	bool regex;
	bool regex_ok;
	bool match_rel;
	bool show_hidden;
	bool skip_kernel;
	regex_t compiled;
	struct tf_find_hit *hits;
	size_t count;
	size_t cap;
	struct tf_find_frame *stack;
	size_t stack_count;
	size_t stack_cap;
	bool loading;
	bool complete;
	bool truncated;
	char error[160];
};

void tf_find_init(struct tf_find *f);
void tf_find_free(struct tf_find *f);
void tf_find_clear(struct tf_find *f);
int tf_find_start(struct tf_find *f, const char *root_dir,
                  const char *pattern, bool regex, bool show_hidden);
bool tf_find_step(struct tf_find *f, size_t budget_entries);
const struct tf_find_hit *tf_find_get(const struct tf_find *f, size_t index);

#endif

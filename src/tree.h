/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Collapsible filesystem tree rooted at "/".
 *
 * Maintains a lazy, incrementally loaded hierarchy of directories and files
 * plus a flat visible-row projection for list widgets. Directories sort before
 * files; expansion state is preserved across refreshes.
 */
#ifndef TAM_FILE_TREE_H
#define TAM_FILE_TREE_H

#include "browser.h"

#include <stdbool.h>
#include <stddef.h>

struct tf_tree_node {
	char *path;
	char *name;
	enum tf_entry_kind kind;
	bool broken_link;
	int depth;
	bool expanded;
	bool loaded;
	bool loading;
	bool failed;
	bool skipped_hidden;
	char error[128];
	struct tf_tree_node *parent;
	struct tf_tree_node **children;
	size_t child_count;
	size_t child_cap;
	void *stream; /* DIR * while incrementally reading */
};

struct tf_tree {
	struct tf_tree_node *root;
	struct tf_tree_node **visible;
	size_t visible_count;
	size_t visible_cap;
	bool dirty;
	bool show_hidden;
	size_t loading_count;
};

/* Initialize a tree rooted at "/". Returns 0 or -1 on OOM. */
int tf_tree_init(struct tf_tree *tree, bool show_hidden);
void tf_tree_free(struct tf_tree *tree);

/* Expand or collapse a directory node. Non-directories are ignored. */
int tf_tree_expand(struct tf_tree *tree, struct tf_tree_node *node);
void tf_tree_collapse(struct tf_tree *tree, struct tf_tree_node *node);
int tf_tree_toggle(struct tf_tree *tree, struct tf_tree_node *node);

/* Read up to `batch` entries from open directory streams.
 * Returns true if any progress occurred. */
bool tf_tree_step(struct tf_tree *tree, size_t batch);
bool tf_tree_loading(const struct tf_tree *tree);

/* Ensure every ancestor from "/" down to `abs_path` is expanded and loaded
 * synchronously (including hidden path components), returning the visible row
 * index of `abs_path`, or SIZE_MAX if it cannot be resolved. */
size_t tf_tree_reveal(struct tf_tree *tree, const char *abs_path);

/* Re-read all currently expanded directories in place, preserving expansion
 * state of surviving child folders. */
void tf_tree_refresh(struct tf_tree *tree);

/* Flat visible rows (rebuilt lazily when dirty). */
size_t tf_tree_count(struct tf_tree *tree);
struct tf_tree_node *tf_tree_at(struct tf_tree *tree, size_t index);
size_t tf_tree_index_of(struct tf_tree *tree, const char *abs_path);

/* Navigation helpers for Right on empty expanded folder / Left on collapsed. */
size_t tf_tree_next_folder(struct tf_tree *tree, size_t from);
size_t tf_tree_prev_folder(struct tf_tree *tree, size_t from);

#endif

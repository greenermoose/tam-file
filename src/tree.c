/* SPDX-License-Identifier: GPL-3.0-or-later */
#define _DEFAULT_SOURCE
#include "tree.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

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

static bool join_path(char out[PATH_MAX], const char *dir, const char *name)
{
	bool top = strcmp(dir, "/") == 0;
	int n = snprintf(out, PATH_MAX, "%s%s%s", dir, top ? "" : "/", name);
	return n >= 0 && n < PATH_MAX;
}

static struct tf_tree_node *node_new(const char *path, const char *name,
                                     enum tf_entry_kind kind, bool broken,
                                     int depth, struct tf_tree_node *parent)
{
	struct tf_tree_node *node = calloc(1, sizeof *node);
	if (!node)
		return NULL;
	node->path = strdup(path);
	node->name = strdup(name);
	if (!node->path || !node->name) {
		free(node->path);
		free(node->name);
		free(node);
		return NULL;
	}
	node->kind = kind;
	node->broken_link = broken;
	node->depth = depth;
	node->parent = parent;
	return node;
}

static void close_stream(struct tf_tree *tree, struct tf_tree_node *node)
{
	if (!node->stream)
		return;
	closedir((DIR *)node->stream);
	node->stream = NULL;
	if (node->loading) {
		node->loading = false;
		if (tree && tree->loading_count > 0)
			tree->loading_count--;
	}
}

static void node_free_children(struct tf_tree *tree, struct tf_tree_node *node)
{
	for (size_t i = 0; i < node->child_count; i++) {
		node_free_children(tree, node->children[i]);
		close_stream(tree, node->children[i]);
		free(node->children[i]->path);
		free(node->children[i]->name);
		free(node->children[i]);
	}
	free(node->children);
	node->children = NULL;
	node->child_count = 0;
	node->child_cap = 0;
}

static void node_free(struct tf_tree *tree, struct tf_tree_node *node)
{
	if (!node)
		return;
	node_free_children(tree, node);
	close_stream(tree, node);
	free(node->path);
	free(node->name);
	free(node);
}

static int node_cmp(const void *pa, const void *pb)
{
	const struct tf_tree_node *a = *(const struct tf_tree_node *const *)pa;
	const struct tf_tree_node *b = *(const struct tf_tree_node *const *)pb;
	bool adir = a->kind == TF_ENTRY_DIRECTORY;
	bool bdir = b->kind == TF_ENTRY_DIRECTORY;
	if (adir != bdir)
		return adir ? -1 : 1;
	return strcoll(a->name, b->name);
}

static void sort_children(struct tf_tree_node *node)
{
	if (node->child_count >= 2)
		qsort(node->children, node->child_count,
		      sizeof *node->children, node_cmp);
}

static bool push_child(struct tf_tree_node *parent, struct tf_tree_node *child)
{
	if (parent->child_count == parent->child_cap) {
		size_t next = parent->child_cap ? parent->child_cap * 2 : 16;
		struct tf_tree_node **arr =
			realloc(parent->children, next * sizeof *arr);
		if (!arr)
			return false;
		parent->children = arr;
		parent->child_cap = next;
	}
	parent->children[parent->child_count++] = child;
	return true;
}

static struct tf_tree_node *find_child(const struct tf_tree_node *parent,
                                       const char *name)
{
	for (size_t i = 0; i < parent->child_count; i++)
		if (strcmp(parent->children[i]->name, name) == 0)
			return parent->children[i];
	return NULL;
}

static void stat_child(int dfd, const char *name, enum tf_entry_kind *kind,
                       bool *broken)
{
	struct stat st;
	*kind = TF_ENTRY_OTHER;
	*broken = false;
	if (fstatat(dfd, name, &st, AT_SYMLINK_NOFOLLOW) != 0)
		return;
	*kind = kind_from_mode(st.st_mode);
	if (*kind == TF_ENTRY_SYMLINK) {
		struct stat target;
		*broken = fstatat(dfd, name, &target, 0) != 0;
	}
}

static int start_read(struct tf_tree *tree, struct tf_tree_node *node)
{
	close_stream(tree, node);
	node->failed = false;
	node->error[0] = '\0';
	node->skipped_hidden = false;
	node->loaded = false;
	DIR *dir = opendir(node->path);
	if (!dir) {
		node->failed = true;
		snprintf(node->error, sizeof node->error, "%s", strerror(errno));
		node->loaded = true;
		tree->dirty = true;
		return -1;
	}
	node->stream = dir;
	node->loading = true;
	tree->loading_count++;
	return 0;
}

static bool step_node(struct tf_tree *tree, struct tf_tree_node *node,
                      size_t *budget)
{
	bool did = false;
	if (node->loading && node->stream && *budget > 0) {
		DIR *dir = (DIR *)node->stream;
		int dfd = dirfd(dir);
		while (*budget > 0) {
			errno = 0;
			struct dirent *item = readdir(dir);
			if (!item) {
				if (errno != 0) {
					node->failed = true;
					snprintf(node->error, sizeof node->error,
					         "%s", strerror(errno));
				}
				close_stream(tree, node);
				node->loaded = true;
				sort_children(node);
				tree->dirty = true;
				did = true;
				break;
			}
			(*budget)--;
			did = true;
			if (strcmp(item->d_name, ".") == 0 ||
			    strcmp(item->d_name, "..") == 0)
				continue;
			if (!tree->show_hidden && item->d_name[0] == '.') {
				node->skipped_hidden = true;
				continue;
			}
			if (find_child(node, item->d_name))
				continue;
			char full[PATH_MAX];
			if (!join_path(full, node->path, item->d_name))
				continue;
			enum tf_entry_kind kind = TF_ENTRY_OTHER;
			bool broken = false;
			if (dfd >= 0)
				stat_child(dfd, item->d_name, &kind, &broken);
			else
				stat_child(AT_FDCWD, full, &kind, &broken);
			struct tf_tree_node *child =
				node_new(full, item->d_name, kind, broken,
				         node->depth + 1, node);
			if (!child || !push_child(node, child)) {
				free(child ? child->path : NULL);
				free(child ? child->name : NULL);
				free(child);
				node->failed = true;
				snprintf(node->error, sizeof node->error,
				         "out of memory");
				close_stream(tree, node);
				node->loaded = true;
				sort_children(node);
				tree->dirty = true;
				return true;
			}
		}
		if (did)
			tree->dirty = true;
	}
	if (node->expanded) {
		for (size_t i = 0; i < node->child_count && *budget > 0; i++) {
			struct tf_tree_node *c = node->children[i];
			if (c->loading || c->expanded)
				if (step_node(tree, c, budget))
					did = true;
		}
	}
	return did;
}

static void finish_node(struct tf_tree *tree, struct tf_tree_node *node)
{
	while (node->loading) {
		size_t budget = 4096;
		(void)step_node(tree, node, &budget);
	}
}

int tf_tree_init(struct tf_tree *tree, bool show_hidden)
{
	memset(tree, 0, sizeof *tree);
	tree->show_hidden = show_hidden;
	tree->root = node_new("/", "/", TF_ENTRY_DIRECTORY, false, 0, NULL);
	if (!tree->root)
		return -1;
	tree->dirty = true;
	return 0;
}

void tf_tree_free(struct tf_tree *tree)
{
	if (!tree)
		return;
	node_free(tree, tree->root);
	free(tree->visible);
	memset(tree, 0, sizeof *tree);
}

int tf_tree_expand(struct tf_tree *tree, struct tf_tree_node *node)
{
	if (!tree || !node || node->kind != TF_ENTRY_DIRECTORY)
		return -1;
	if (node->expanded && (node->loaded || node->loading))
		return 0;
	node->expanded = true;
	tree->dirty = true;
	if (!node->loaded && !node->loading)
		return start_read(tree, node);
	return 0;
}

void tf_tree_collapse(struct tf_tree *tree, struct tf_tree_node *node)
{
	if (!tree || !node || node->kind != TF_ENTRY_DIRECTORY)
		return;
	if (!node->expanded)
		return;
	node->expanded = false;
	tree->dirty = true;
}

int tf_tree_toggle(struct tf_tree *tree, struct tf_tree_node *node)
{
	if (!tree || !node || node->kind != TF_ENTRY_DIRECTORY)
		return -1;
	if (node->expanded) {
		tf_tree_collapse(tree, node);
		return 0;
	}
	return tf_tree_expand(tree, node);
}

bool tf_tree_step(struct tf_tree *tree, size_t batch)
{
	if (!tree || !tree->root || tree->loading_count == 0)
		return false;
	if (batch == 0)
		batch = 256;
	size_t budget = batch;
	return step_node(tree, tree->root, &budget);
}

bool tf_tree_loading(const struct tf_tree *tree)
{
	return tree && tree->loading_count > 0;
}

static bool append_visible(struct tf_tree *tree, struct tf_tree_node *node)
{
	if (tree->visible_count == tree->visible_cap) {
		size_t next = tree->visible_cap ? tree->visible_cap * 2 : 64;
		struct tf_tree_node **arr =
			realloc(tree->visible, next * sizeof *arr);
		if (!arr)
			return false;
		tree->visible = arr;
		tree->visible_cap = next;
	}
	tree->visible[tree->visible_count++] = node;
	return true;
}

static void flatten(struct tf_tree *tree, struct tf_tree_node *node)
{
	if (!node || !append_visible(tree, node))
		return;
	if (!node->expanded)
		return;
	for (size_t i = 0; i < node->child_count; i++)
		flatten(tree, node->children[i]);
}

static void ensure_visible(struct tf_tree *tree)
{
	if (!tree || !tree->dirty)
		return;
	tree->visible_count = 0;
	if (tree->root)
		flatten(tree, tree->root);
	tree->dirty = false;
}

size_t tf_tree_count(struct tf_tree *tree)
{
	if (!tree)
		return 0;
	ensure_visible(tree);
	return tree->visible_count;
}

struct tf_tree_node *tf_tree_at(struct tf_tree *tree, size_t index)
{
	if (!tree)
		return NULL;
	ensure_visible(tree);
	return index < tree->visible_count ? tree->visible[index] : NULL;
}

size_t tf_tree_index_of(struct tf_tree *tree, const char *abs_path)
{
	if (!tree || !abs_path || !*abs_path)
		return SIZE_MAX;
	ensure_visible(tree);
	for (size_t i = 0; i < tree->visible_count; i++)
		if (strcmp(tree->visible[i]->path, abs_path) == 0)
			return i;
	return SIZE_MAX;
}

static struct tf_tree_node *ensure_child(struct tf_tree *tree,
                                         struct tf_tree_node *parent,
                                         const char *name)
{
	struct tf_tree_node *child = find_child(parent, name);
	if (child)
		return child;
	char full[PATH_MAX];
	if (!join_path(full, parent->path, name))
		return NULL;
	enum tf_entry_kind kind = TF_ENTRY_OTHER;
	bool broken = false;
	stat_child(AT_FDCWD, full, &kind, &broken);
	struct stat st;
	if (lstat(full, &st) != 0)
		return NULL;
	child = node_new(full, name, kind, broken, parent->depth + 1, parent);
	if (!child || !push_child(parent, child)) {
		free(child ? child->path : NULL);
		free(child ? child->name : NULL);
		free(child);
		return NULL;
	}
	sort_children(parent);
	tree->dirty = true;
	return child;
}

size_t tf_tree_reveal(struct tf_tree *tree, const char *abs_path)
{
	if (!tree || !tree->root || !abs_path || abs_path[0] != '/')
		return SIZE_MAX;
	if (strcmp(abs_path, "/") == 0) {
		ensure_visible(tree);
		return 0;
	}
	struct tf_tree_node *cur = tree->root;
	const char *p = abs_path + 1;
	while (*p) {
		while (*p == '/')
			p++;
		if (!*p)
			break;
		const char *slash = strchr(p, '/');
		size_t len = slash ? (size_t)(slash - p) : strlen(p);
		if (len == 0 || len > NAME_MAX)
			return SIZE_MAX;
		char seg[NAME_MAX + 1];
		memcpy(seg, p, len);
		seg[len] = '\0';
		if (cur->kind != TF_ENTRY_DIRECTORY)
			return SIZE_MAX;
		if (!cur->expanded) {
			(void)tf_tree_expand(tree, cur);
			finish_node(tree, cur);
		} else if (!cur->loaded) {
			if (!cur->loading)
				(void)start_read(tree, cur);
			finish_node(tree, cur);
		}
		cur = ensure_child(tree, cur, seg);
		if (!cur)
			return SIZE_MAX;
		p = slash ? slash + 1 : "";
	}
	tree->dirty = true;
	return tf_tree_index_of(tree, cur->path);
}

static void refresh_node(struct tf_tree *tree, struct tf_tree_node *node)
{
	if (!node || node->kind != TF_ENTRY_DIRECTORY)
		return;
	if (!node->expanded) {
		/* Mark collapsed children stale so they reload next expand. */
		if (node->loaded || node->loading) {
			node_free_children(tree, node);
			close_stream(tree, node);
			node->loaded = false;
			node->failed = false;
			node->error[0] = '\0';
		}
		return;
	}
	DIR *dir = opendir(node->path);
	if (!dir) {
		node_free_children(tree, node);
		close_stream(tree, node);
		node->failed = true;
		snprintf(node->error, sizeof node->error, "%s", strerror(errno));
		node->loaded = true;
		tree->dirty = true;
		return;
	}
	int dfd = dirfd(dir);
	node->failed = false;
	node->error[0] = '\0';
	node->skipped_hidden = false;
	close_stream(tree, node);

	/* Keep surviving expanded children by swapping arrays. */
	struct tf_tree_node **old = node->children;
	size_t old_count = node->child_count;
	bool *used = old_count ? calloc(old_count, sizeof *used) : NULL;
	node->children = NULL;
	node->child_count = 0;
	node->child_cap = 0;

	struct dirent *item;
	while ((item = readdir(dir)) != NULL) {
		if (strcmp(item->d_name, ".") == 0 ||
		    strcmp(item->d_name, "..") == 0)
			continue;
		if (!tree->show_hidden && item->d_name[0] == '.') {
			node->skipped_hidden = true;
			continue;
		}
		char full[PATH_MAX];
		if (!join_path(full, node->path, item->d_name))
			continue;
		enum tf_entry_kind kind = TF_ENTRY_OTHER;
		bool broken = false;
		if (dfd >= 0)
			stat_child(dfd, item->d_name, &kind, &broken);
		else
			stat_child(AT_FDCWD, full, &kind, &broken);

		struct tf_tree_node *reuse = NULL;
		if (used) {
			for (size_t i = 0; i < old_count; i++) {
				if (!used[i] && strcmp(old[i]->name, item->d_name) == 0 &&
				    old[i]->kind == kind) {
					used[i] = true;
					reuse = old[i];
					reuse->broken_link = broken;
					break;
				}
			}
		}
		if (!reuse)
			reuse = node_new(full, item->d_name, kind, broken,
			                 node->depth + 1, node);
		if (reuse && !push_child(node, reuse))
			node_free(tree, reuse);
	}
	closedir(dir);

	for (size_t i = 0; i < old_count; i++) {
		if (!used || !used[i])
			node_free(tree, old[i]);
	}
	free(used);
	free(old);
	node->loaded = true;
	sort_children(node);
	for (size_t i = 0; i < node->child_count; i++)
		refresh_node(tree, node->children[i]);
	tree->dirty = true;
}

void tf_tree_refresh(struct tf_tree *tree)
{
	if (!tree || !tree->root)
		return;
	refresh_node(tree, tree->root);
	tree->dirty = true;
}

size_t tf_tree_next_folder(struct tf_tree *tree, size_t from)
{
	if (!tree)
		return SIZE_MAX;
	ensure_visible(tree);
	for (size_t i = from + 1; i < tree->visible_count; i++)
		if (tree->visible[i]->kind == TF_ENTRY_DIRECTORY)
			return i;
	return SIZE_MAX;
}

size_t tf_tree_prev_folder(struct tf_tree *tree, size_t from)
{
	if (!tree || from == 0)
		return SIZE_MAX;
	ensure_visible(tree);
	size_t i = from < tree->visible_count ? from : tree->visible_count;
	while (i > 0) {
		i--;
		if (tree->visible[i]->kind == TF_ENTRY_DIRECTORY)
			return i;
	}
	return SIZE_MAX;
}

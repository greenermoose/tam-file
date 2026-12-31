/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Unit tests for the collapsible filesystem tree model. */
#define _DEFAULT_SOURCE
#include "tree.h"

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int checks, failed;
#define check(ok) check_at((ok), __LINE__, #ok)

static void check_at(bool ok, int line, const char *expr)
{
	checks++;
	if (!ok) {
		failed++;
		fprintf(stderr, "test_tree: line %d: %s\n", line, expr);
	}
}

static void mk_dir(const char *path)
{
	if (mkdir(path, 0700) != 0) {
		perror(path);
		exit(2);
	}
}

static void mk_file(const char *path)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0) {
		perror(path);
		exit(2);
	}
	close(fd);
}

static void rm_rf(const char *root)
{
	char cmd[PATH_MAX + 32];
	snprintf(cmd, sizeof cmd, "rm -rf '%s'", root);
	(void)system(cmd);
}

int main(void)
{
	char root[] = "/tmp/tam-file-tree-XXXXXX";
	if (!mkdtemp(root))
		return 2;

	char a[PATH_MAX], b[PATH_MAX], empty[PATH_MAX], sub[PATH_MAX];
	char f1[PATH_MAX], hidden_dir[PATH_MAX], hidden_file[PATH_MAX];
	snprintf(a, sizeof a, "%s/alpha", root);
	snprintf(b, sizeof b, "%s/beta", root);
	snprintf(empty, sizeof empty, "%s/empty", root);
	snprintf(sub, sizeof sub, "%s/alpha/nested", root);
	snprintf(f1, sizeof f1, "%s/zeta.txt", root);
	snprintf(hidden_dir, sizeof hidden_dir, "%s/.secret", root);
	snprintf(hidden_file, sizeof hidden_file, "%s/.secret/note.txt", root);

	mk_dir(a);
	mk_dir(b);
	mk_dir(empty);
	mk_dir(sub);
	mk_file(f1);
	mk_dir(hidden_dir);
	mk_file(hidden_file);

	struct tf_tree tree;
	check(tf_tree_init(&tree, false) == 0);
	check(tf_tree_count(&tree) == 1);
	check(strcmp(tf_tree_at(&tree, 0)->path, "/") == 0);
	check(tf_tree_at(&tree, 0)->depth == 0);
	check(!tf_tree_at(&tree, 0)->expanded);

	/* Reveal root fixture dir */
	size_t ridx = tf_tree_reveal(&tree, root);
	check(ridx != SIZE_MAX);
	struct tf_tree_node *rnode = tf_tree_at(&tree, ridx);
	check(rnode != NULL && strcmp(rnode->path, root) == 0);

	/* Expand root fixture dir and finish reading */
	check(tf_tree_expand(&tree, rnode) == 0);
	while (tf_tree_loading(&tree))
		check(tf_tree_step(&tree, 4));
	check(rnode->expanded && rnode->loaded);

	/* Dirs sort before files; hidden dir skipped */
	size_t ai = tf_tree_index_of(&tree, a);
	size_t bi = tf_tree_index_of(&tree, b);
	size_t ei = tf_tree_index_of(&tree, empty);
	size_t fi = tf_tree_index_of(&tree, f1);
	check(ai != SIZE_MAX && bi != SIZE_MAX && ei != SIZE_MAX && fi != SIZE_MAX);
	check(ai < bi && bi < ei && ei < fi);
	check(tf_tree_index_of(&tree, hidden_dir) == SIZE_MAX);

	/* Expand empty dir -> next folder is alpha/beta/empty neighbor */
	struct tf_tree_node *enode = tf_tree_at(&tree, ei);
	check(tf_tree_expand(&tree, enode) == 0);
	while (tf_tree_loading(&tree))
		(void)tf_tree_step(&tree, 8);
	check(enode->expanded && enode->loaded && enode->child_count == 0);
	check(tf_tree_prev_folder(&tree, ei) == bi);
	check(tf_tree_next_folder(&tree, ai) == bi);

	/* Reveal hidden path explicitly works even when show_hidden == false */
	size_t hidx = tf_tree_reveal(&tree, hidden_file);
	check(hidx != SIZE_MAX);
	check(strcmp(tf_tree_at(&tree, hidx)->path, hidden_file) == 0);

	/* Refresh preserves expanded alpha and picks up a newly created folder */
	struct tf_tree_node *anode = tf_tree_at(&tree, tf_tree_index_of(&tree, a));
	check(tf_tree_expand(&tree, anode) == 0);
	while (tf_tree_loading(&tree))
		(void)tf_tree_step(&tree, 8);
	char added[PATH_MAX];
	snprintf(added, sizeof added, "%s/alpha/newdir", root);
	mk_dir(added);
	tf_tree_refresh(&tree);
	check(tf_tree_index_of(&tree, added) != SIZE_MAX);
	check(tf_tree_index_of(&tree, a) != SIZE_MAX);

	/* Collapse removes descendants from visible list */
	size_t before = tf_tree_count(&tree);
	tf_tree_collapse(&tree, tf_tree_at(&tree, tf_tree_index_of(&tree, a)));
	check(tf_tree_count(&tree) < before);
	check(tf_tree_index_of(&tree, added) == SIZE_MAX);

	/* Toggle re-expands */
	check(tf_tree_toggle(&tree, tf_tree_at(&tree, tf_tree_index_of(&tree, a))) == 0);
	while (tf_tree_loading(&tree))
		(void)tf_tree_step(&tree, 8);
	check(tf_tree_index_of(&tree, added) != SIZE_MAX);

	tf_tree_free(&tree);
	rm_rf(root);

	printf("test_tree: %d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}

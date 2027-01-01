/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "clip.h"

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed;

static void check(bool ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "FAIL: %s\n", what);
		failed++;
	}
}

static void test_uri_roundtrip(void)
{
	char uri[PATH_MAX * 3 + 16];
	char decoded[PATH_MAX];

	check(tf_clip_encode_uri("/home/fred/my doc (1).txt", uri, sizeof uri),
	      "encode spaces and parens");
	check(strcmp(uri, "file:///home/fred/my%20doc%20%281%29.txt") == 0,
	      "encoded URI matches RFC 3986");
	check(tf_clip_decode_uri(uri, decoded, sizeof decoded), "decode URI");
	check(strcmp(decoded, "/home/fred/my doc (1).txt") == 0,
	      "decoded matches original");

	check(tf_clip_decode_uri("file://localhost/tmp/a%20b", decoded, sizeof decoded),
	      "decode localhost URI");
	check(strcmp(decoded, "/tmp/a b") == 0, "localhost URI path");

	check(!tf_clip_encode_uri("relative/path", uri, sizeof uri),
	      "reject relative path on encode");
	check(!tf_clip_decode_uri("https://example.com/a", decoded, sizeof decoded),
	      "reject non-file URI");
	check(!tf_clip_decode_uri("file:///tmp/bad%00name", decoded, sizeof decoded),
	      "reject NUL byte in URI");
}

static void test_parse_files(void)
{
	char (*paths)[PATH_MAX] = calloc(TF_CLIP_MAX_PATHS, sizeof(*paths));
	check(paths != NULL, "alloc paths");
	if (!paths)
		return;
	enum tf_clip_op op = TF_CLIP_NONE;
	size_t count = 0;

	const char *gnome_cut =
		"cut\r\n"
		"# comment line\r\n"
		"file:///tmp/one.txt\r\n"
		"file:///tmp/two%20link\r\n";
	check(tf_clip_parse_files(gnome_cut, true, &op, paths, TF_CLIP_MAX_PATHS, &count),
	      "parse gnome cut");
	check(op == TF_CLIP_CUT, "op is cut");
	check(count == 2, "two paths parsed");
	check(strcmp(paths[0], "/tmp/one.txt") == 0, "first cut path");
	check(strcmp(paths[1], "/tmp/two link") == 0, "second cut path");

	check(!tf_clip_parse_files("invalid\nfile:///tmp/a\n", true, &op,
	                           paths, TF_CLIP_MAX_PATHS, &count),
	      "reject invalid gnome header");

	const char *uri_list =
		"# copied by app\n"
		"\n"
		"file:///tmp/a.txt\n"
		"file:///tmp/b.txt\n";
	check(tf_clip_parse_files(uri_list, false, &op, paths, TF_CLIP_MAX_PATHS, &count),
	      "parse uri-list");
	check(op == TF_CLIP_COPY, "uri-list defaults to copy");
	check(count == 2, "uri-list count");
	check(strcmp(paths[0], "/tmp/a.txt") == 0, "uri-list path 0");
	check(strcmp(paths[1], "/tmp/b.txt") == 0, "uri-list path 1");

	check(!tf_clip_parse_files(gnome_cut, true, &op, paths, 1, &count),
	      "reject a cut beyond capacity instead of moving a subset");
	check(count == 0 && op == TF_CLIP_NONE, "no partial results");
	check(!tf_clip_parse_files("cut\nfile:///tmp/a\nfile:///tmp/b%00c",
	                           true, &op, paths, 2, &count), "reject mixed invalid cut");
	free(paths);
}

int main(int argc, char **argv)
{
	if (!strcmp(argv[0], "tam-paste")) {
		if (argc != 4) return 1;
		if (!strcmp(argv[3], "text/uri-list")) puts("file:///fallback");
		else if (getenv("OVERFLOW")) printf("cut\nfile:///tmp/a\n%65536s", "");
		else puts("cut\nfile:///tmp/a");
		return 0;
	}
	if (!strcmp(argv[0], "tam-copy")) {
		if (argc != 2 || strcmp(argv[1], "--clear")) return 1;
		FILE *fp = fopen(getenv("MARKER"), "w");
		return !fp || fclose(fp);
	}
	char dir[] = "/tmp/tf-clip-XXXXXX";
	if (!mkdtemp(dir)) return 1;
	char paste[128], copy[128], marker[128], self[PATH_MAX];
	snprintf(paste, sizeof paste, "%s/tam-paste", dir);
	snprintf(copy, sizeof copy, "%s/tam-copy", dir);
	snprintf(marker, sizeof marker, "%s/cleared", dir);
	if (!realpath(argv[0], self) || symlink(self, paste) || symlink(self, copy) ||
	    setenv("PATH", dir, 1) || setenv("WAYLAND_DISPLAY", "fake", 1) ||
	    setenv("MARKER", marker, 1)) return 1;
	char *other[] = { "/tmp/b" }, *same[] = { "/tmp/a" };
	tf_clip_clear_cut(other, 1);
	check(access(marker, F_OK) != 0, "preserve a newer selection");
	tf_clip_clear_cut(same, 1);
	check(unlink(marker) == 0, "clear the completed cut");
	setenv("OVERFLOW", "1", 1);
	char paths[2][PATH_MAX];
	enum tf_clip_op op;
	size_t count;
	check(!tf_clip_read_files(&op, paths, 2, &count) && op == TF_CLIP_INVALID,
	      "reject truncated cut without falling back to copy");
	unlink(paste);
	unlink(copy);
	rmdir(dir);
	test_uri_roundtrip();
	test_parse_files();
	if (failed)
		return 1;
	puts("test_clip: ok");
	return 0;
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "clip.h"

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

	free(paths);
}

int main(void)
{
	test_uri_roundtrip();
	test_parse_files();
	if (failed)
		return 1;
	puts("test_clip: ok");
	return 0;
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
/* --binds: defaults, a changed key, and a change that a fixed key hides. */
#include "binds.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

static char *binds(const char *keymap)
{
	struct tf_config cfg;
	char err[256];
	tf_config_init(&cfg);
	if (keymap)
		assert(tf_config_parse_string(&cfg, TF_CFG_KEYMAP, keymap,
		                              err, sizeof err) == 0);
	FILE *f = tmpfile();
	assert(f);
	tf_binds_print(&cfg, f);
	long n = ftell(f);
	assert(n > 0);
	char *text = calloc((size_t)n + 1, 1);
	assert(text);
	rewind(f);
	assert(fread(text, 1, (size_t)n, f) == (size_t)n);
	fclose(f);
	tf_config_free(&cfg);
	return text;
}

int main(void)
{
	char *s = binds(NULL);
	assert(strstr(s, "Browser\tCtrl+Q\tquit\tQuit\n"));
	assert(strstr(s, "Browser\tEnter\topen\t"));
	assert(strstr(s, "Browser\tCtrl+O\topen\t"));
	free(s);

	s = binds("[bindings]\nquit=Ctrl+X\n");
	assert(strstr(s, "\tCtrl+X\tquit\t"));
	assert(!strstr(s, "Ctrl+Q"));
	free(s);

	/* "/" still finds: ui.c tries find before open. */
	s = binds("[bindings]\nopen=/\n");
	assert(strstr(s, "\t/\tfind\t"));
	assert(!strstr(s, "\t/\topen\t"));
	free(s);

	/* A configured action takes a fixed key. */
	s = binds("[bindings]\nsort=j\n");
	assert(strstr(s, "\tj\tsort\t"));
	assert(!strstr(s, "\tj\tdown\t"));
	free(s);
	puts("test_binds: ok");
	return 0;
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
/* --binds: defaults, a changed key, and a change that takes a fixed key. */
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
	tam_tui_actions_t *actions = tf_actions_new(&cfg, false, err,
	                                            sizeof err);
	assert(actions && !*err);
	FILE *f = tmpfile();
	assert(f);
	assert(tf_binds_print(actions, f) == 0);
	long n = ftell(f);
	assert(n > 0);
	char *text = calloc((size_t)n + 1, 1);
	assert(text);
	rewind(f);
	assert(fread(text, 1, (size_t)n, f) == (size_t)n);
	fclose(f);
	tam_tui_actions_free(actions);
	tf_config_free(&cfg);
	return text;
}

int main(void)
{
	char *s = binds(NULL);
	assert(strstr(s, "Browser\tCtrl+Q\tquit\tQuit\n"));
	assert(strstr(s, "Browser\tq\tquit\tQuit\n"));
	assert(strstr(s, "Browser\tEnter\topen\t"));
	assert(strstr(s, "Browser\tCtrl+O\topen\t"));
	assert(strstr(s, "Browser\t/\tfind\t"));
	assert(strstr(s, "Browser\tg\tguidance\t"));
	assert(strstr(s, "Browser\tCtrl+G\tguidance\t"));
	assert(!strstr(s, "g g") && !strstr(s, "\tG\t") && !strstr(s, "\tShift+g\t"));
	assert(!strstr(s, "\th\t") && !strstr(s, "\tl\t"));
	assert(strstr(s, "\tj\tdown\t") && strstr(s, "\tk\tup\t"));
	assert(strstr(s, "Browser\ta\tsort-name\t"));
	assert(strstr(s, "Browser\ts\tsort-size\t"));
	assert(strstr(s, "Browser\tc\tsort-created\t"));
	assert(strstr(s, "Browser\tu\tsort-updated\t"));
	assert(!strstr(s, "Ctrl+S"));
	assert(strstr(s, "Browser\tCtrl+E\texecute\t"));
	assert(strstr(s, "Browser\tDelete\tdelete\tMove to Compost\n"));
	assert(strstr(s, "Browser\tCtrl+Z\tundo\tRestore from Compost\n"));
	free(s);

	s = binds("[bindings]\nquit=Ctrl+X\n");
	assert(strstr(s, "\tCtrl+X\tquit\t"));
	assert(strstr(s, "\tq\tquit\t"));
	assert(!strstr(s, "Ctrl+Q"));
	free(s);

	/* A configured key is taken from the action that had it. */
	s = binds("[bindings]\nopen=/\n");
	assert(strstr(s, "\t/\topen\t"));
	assert(!strstr(s, "\t/\tfind\t"));
	assert(strstr(s, "\tCtrl+F\tfind\t"));
	free(s);

	s = binds("[bindings]\nsort=q\n");
	assert(strstr(s, "\tq\tsort\t"));
	assert(!strstr(s, "\tq\tquit\t"));
	free(s);
	s = binds("[bindings]\nguidance=Ctrl+T\n");
	assert(strstr(s, "\tCtrl+T\tguidance\t"));
	assert(strstr(s, "\tg\tguidance\t"));
	free(s);
	puts("test_binds: ok");
	return 0;
}

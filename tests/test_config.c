/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Strict INI parsing: one test per rule the config code promises. */
#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tam_key.h>

static void check(bool ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "test_config: %s\n", what);
		exit(1);
	}
}

static bool has(const char *haystack, const char *needle)
{
	return haystack && strstr(haystack, needle) != NULL;
}

static void reset(struct tf_config *cfg)
{
	tf_config_free(cfg);
	tf_config_init(cfg);
}

static int parse(struct tf_config *cfg, enum tf_config_kind kind,
                 const char *text, char *err, size_t errlen)
{
	return tf_config_parse_string(cfg, kind, text, err, errlen);
}

static bool key(const char *name, tam_key_event_t *out)
{
	return tam_key_name_parse(name, out);
}

int main(void)
{
	char err[256];
	struct tf_config cfg;

	tf_config_init(&cfg);
	check(cfg.ratios[0] == 20 && cfg.ratios[1] == 50 && cfg.ratios[2] == 30,
	      "default ratios");
	check(cfg.borders == TF_BORDERS_ASCII, "default borders");
	check(cfg.highlight == TF_HIGHLIGHT_REVERSE, "default highlight");

	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_MAIN,
	            "[general]\nstartup_dir=/tmp\nshow_hidden=true\n"
	            "[layout]\nratios=10 60 30\n", err, sizeof err) == 0,
	      "valid main config");
	check(cfg.startup_dir && strcmp(cfg.startup_dir, "/tmp") == 0,
	      "startup_dir value");
	check(cfg.show_hidden, "show_hidden value");
	check(cfg.ratios[0] == 10 && cfg.ratios[1] == 60 && cfg.ratios[2] == 30,
	      "ratios value");

	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_MAIN, "[general]\nbogus=1\n",
	            err, sizeof err) < 0 && has(err, "unknown key"),
	      "unknown key refused");
	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_MAIN,
	            "[general]\nshow_hidden=true\nshow_hidden=false\n",
	            err, sizeof err) < 0 && has(err, "twice"),
	      "duplicate key refused");
	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_MAIN, "show_hidden=true\n",
	            err, sizeof err) < 0 && has(err, "no section"),
	      "key outside a section refused");
	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_MAIN, "[layout]\nratios=10 60 29\n",
	            err, sizeof err) < 0 && has(err, "adding to 100"),
	      "bad ratios refused");
	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_MAIN, "[general]\nshow_hidden=yes\n",
	            err, sizeof err) < 0 && has(err, "true or false"),
	      "bad boolean refused");

	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_KEYMAP, "[bindings]\nquit=Ctrl+X\n",
	            err, sizeof err) == 0, "valid keymap");
	tam_key_event_t ev;
	check(key("Ctrl+X", &ev), "parse Ctrl+X");
	check(tf_action_matches(&cfg, TF_ACT_QUIT, &ev), "custom quit key");
	check(key("Ctrl+Q", &ev), "parse Ctrl+Q");
	check(!tf_action_matches(&cfg, TF_ACT_QUIT, &ev),
	      "default replaced by custom key");

	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_KEYMAP,
	            "[bindings]\nquit=Ctrl+X\nrefresh=Ctrl+X\n",
	            err, sizeof err) < 0 && has(err, "already bound"),
	      "duplicate key refused");
	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_KEYMAP, "[bindings]\nquit=Meta+Q\n",
	            err, sizeof err) < 0 && has(err, "not a key name"),
	      "Meta refused");
	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_KEYMAP, "[bindings]\nhelp=F1\n",
	            err, sizeof err) < 0 && has(err, "unknown action"),
	      "unknown action refused");

	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_THEME,
	            "[theme]\nborders=unicode\nhighlight=bold\n",
	            err, sizeof err) == 0, "valid theme");
	check(cfg.borders == TF_BORDERS_UNICODE, "borders value");
	check(cfg.highlight == TF_HIGHLIGHT_BOLD, "highlight value");
	reset(&cfg);
	memset(err, 0, sizeof err);
	check(parse(&cfg, TF_CFG_THEME, "[theme]\nhighlight=blink\n",
	            err, sizeof err) < 0 && has(err, "underline or bold"),
	      "bad highlight refused");

	tf_action_key(&cfg, TF_ACT_OPEN, &ev);
	check(ev.type == TAM_KEY_ENTER, "default open key");
	tf_action_key(&cfg, TF_ACT_SORT, &ev);
	check(ev.type == TAM_KEY_CHAR && ev.codepoint == 's' &&
	      ev.mods == TAM_MOD_CTRL, "default sort key");
	tf_action_key(&cfg, TF_ACT_FILTER, &ev);
	check(ev.type == TAM_KEY_CHAR && ev.codepoint == 'f' &&
	      ev.mods == TAM_MOD_CTRL, "default filter key");

	tf_config_free(&cfg);
	check(cfg.startup_dir == NULL && cfg.ratios[1] == 50,
	      "free restores defaults");
	puts("test_config: ok");
	return 0;
}

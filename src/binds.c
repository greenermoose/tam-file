/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-file: printing the keys in effect.
 *
 * The order here follows tf_ui_key in ui.c, where the first match wins:
 * configured actions, then fixed keys, with "open" tried after the path,
 * find, home and back keys. A change to ui.c's keys belongs here too.
 */
#include "binds.h"

#include <string.h>

struct fixed {
	const char *key;
	const char *action;
	const char *title;
};

static const char *const titles[TF_ACT_COUNT] = {
	"Open the selected item", "Show or hide guidance",
	"Refresh the view", "Redraw the screen", "Change the sort order",
	"Filter entries", "Quit"
};

/* Tried after the configured actions other than open. */
static const struct fixed before_open[] = {
	{ "Ctrl+P", "path", "Enter a path" },
	{ "/", "find", "Find as you type" },
	{ "~", "home", "Go to the home directory" },
	{ "-", "back", "Go to the previous directory" },
};

/* Tried after open. */
static const struct fixed after_open[] = {
	{ "j", "down", "Move down" },
	{ "k", "up", "Move up" },
	{ "h", "parent", "Go to the parent directory" },
	{ "l", "enter", "Enter the selected directory" },
	{ "g", "first", "Go to the first entry (press twice)" },
	{ "G", "last", "Go to the last entry" },
	{ "Up", "up", "Move up" },
	{ "Down", "down", "Move down" },
	{ "Home", "first", "Go to the first entry" },
	{ "End", "last", "Go to the last entry" },
	{ "PageUp", "page-up", "Move up a screen" },
	{ "PageDown", "page-down", "Move down a screen" },
	{ "Left", "pane-left", "Move to the pane on the left" },
	{ "Right", "pane-right", "Move to the pane on the right" },
	{ "Escape", "cancel", "Hide guidance" },
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

struct printer {
	FILE *out;
	tam_key_event_t seen[TF_ACT_COUNT + 1 + COUNT(before_open) +
	                     COUNT(after_open)];
	size_t n;
};

static void put(struct printer *p, const tam_key_event_t *key,
                const char *action, const char *title)
{
	if (key->type == TAM_KEY_NONE)
		return;
	for (size_t i = 0; i < p->n; i++)
		if (tf_key_equal(&p->seen[i], key))
			return;
	p->seen[p->n++] = *key;
	char name[64];
	(void)tam_key_name_format(key, name, sizeof name);
	fprintf(p->out, "Browser\t%s\t%s\t%s\n", name, action, title);
}

static void put_action(struct printer *p, const struct tf_config *cfg,
                       enum tf_action action)
{
	tam_key_event_t key;
	tf_action_key(cfg, action, &key);
	put(p, &key, tf_action_name(action), titles[action]);
}

static void put_named(struct printer *p, const char *keyname,
                      const char *action, const char *title)
{
	tam_key_event_t key;
	if (tam_key_name_parse(keyname, &key))
		put(p, &key, action, title);
}

void tf_binds_print(const struct tf_config *cfg, FILE *out)
{
	static const enum tf_action first[] = {
		TF_ACT_QUIT, TF_ACT_GUIDANCE, TF_ACT_REFRESH, TF_ACT_REDRAW,
		TF_ACT_SORT, TF_ACT_FILTER
	};
	struct printer p = { .out = out };
	for (size_t i = 0; i < COUNT(first); i++)
		put_action(&p, cfg, first[i]);
	for (size_t i = 0; i < COUNT(before_open); i++)
		put_named(&p, before_open[i].key, before_open[i].action,
		          before_open[i].title);
	put_action(&p, cfg, TF_ACT_OPEN);
	put_named(&p, "Ctrl+O", "open", titles[TF_ACT_OPEN]);
	for (size_t i = 0; i < COUNT(after_open); i++)
		put_named(&p, after_open[i].key, after_open[i].action,
		          after_open[i].title);
}

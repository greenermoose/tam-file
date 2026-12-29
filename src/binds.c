/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-file: the keys. libtam-tui turns this one table into the keys, the
 * hints, the menus, the help and --binds.
 */
#include "binds.h"

#include <string.h>

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static const tam_tui_action_t builtin[] = {
	{ "guidance", "Guide", { "g", "Ctrl+G" }, TAM_TUI_HINT },
	{ "quit", "Quit", { "q", "Ctrl+Q" }, TAM_TUI_HINT },
	{ "execute", "Commands", { "Ctrl+E" }, TAM_TUI_HINT },
	{ "open", "Open", { "Enter", "Ctrl+O" }, TAM_TUI_MENU },
	{ "parent", "Go to the parent folder", { NULL }, TAM_TUI_MENU },
	{ "copy", "Copy", { "Ctrl+C" }, TAM_TUI_MENU },
	{ "cut", "Cut, to move", { "Ctrl+X" }, TAM_TUI_MENU },
	{ "paste", "Paste", { "Ctrl+V" }, TAM_TUI_MENU },
	{ "rename", "Rename", { "F2" }, TAM_TUI_MENU },
	{ "delete", "Move to Compost", { "Delete" }, TAM_TUI_MENU },
	{ "undo", "Restore from Compost", { "Ctrl+Z" }, TAM_TUI_MENU },
	{ "open-compost", "Open Compost", { NULL }, TAM_TUI_MENU },
	{ "stop-job", "Stop the copy or move", { NULL }, TAM_TUI_MENU },
	{ "up", "Move up", { "Up", "k" }, 0 },
	{ "down", "Move down", { "Down", "j" }, 0 },
	{ "page-up", "Move up a screen", { "PageUp", "b" }, 0 },
	{ "page-down", "Move down a screen", { "PageDown", "Space" }, 0 },
	{ "first", "Go to the first entry", { "Home" }, 0 },
	{ "last", "Go to the last entry", { "End" }, 0 },
	{ "left", "Column on the left, then up", { "Left" }, 0 },
	{ "right", "Open folder, or column right", { "Right" }, 0 },
	{ "next-pane", "Next column", { "Tab" }, 0 },
	{ "previous-pane", "Previous column", { "Shift+Tab", "Alt+i" }, 0 },
	{ "find", "Find, narrowing the list", { "Ctrl+F", "/" }, TAM_TUI_MENU },
	{ "find-next", "Find next", { "n" }, 0 },
	{ "find-previous", "Find previous", { "N" }, 0 },
	{ "path", "Enter a path", { "Ctrl+P" }, 0 },
	{ "home", "Go to the home folder", { "~" }, 0 },
	{ "back", "Go to the previous folder", { "-" }, 0 },
	{ "sort", "Change the sort order", { NULL }, TAM_TUI_MENU },
	{ "sort-name", "Sort by name", { "a" }, 0 },
	{ "sort-size", "Sort by size", { "s" }, 0 },
	{ "sort-created", "Sort by date created", { "c" }, 0 },
	{ "sort-updated", "Sort by last update", { "u" }, 0 },
	{ "sort-reverse", "Reverse sort order", { NULL }, 0 },
	{ "update", "Refresh the view", { "Ctrl+U" }, 0 },
	{ "clear-screen", "Redraw the screen", { "Ctrl+L" }, 0 },
	{ "reload-keys", "Reload keys", { NULL }, 0 },
	{ "cancel", "Close, cancel or unlock", { "Escape" }, 0 },
};

/* The action each keymap.ini name stands for, in enum tf_action order. */
static const char *const configured[TF_ACT_COUNT] = {
	"open", "guidance", "update", "clear-screen", "sort", "find",
	"quit"
};

/* The key names keymap.ini asked for. The library keeps pointers to the
 * table's strings, so these live as long as the program. */
static char names[TF_ACT_COUNT][64];

static bool same_key(const char *name, const tam_key_event_t *key)
{
	tam_key_event_t other;
	return tam_key_name_parse(name, &other) && tf_key_equal(&other, key);
}

static void drop_key(tam_tui_action_t *action, const tam_key_event_t *key)
{
	int n = 0;
	for (int i = 0; i < TAM_TUI_KEYS_MAX && action->keys[i]; i++)
		if (!same_key(action->keys[i], key))
			action->keys[n++] = action->keys[i];
	while (n < TAM_TUI_KEYS_MAX)
		action->keys[n++] = NULL;
}

/* A configured key replaces the action's first key and is taken from
 * every other action. "open", "guidance", "find" and "quit" keep a second. */
static void apply_config(tam_tui_action_t *table, const struct tf_config *cfg)
{
	static const char *const second[TF_ACT_COUNT] = {
		"Ctrl+O", "g", NULL, NULL, NULL, "/", "q"
	};
	for (int a = 0; a < TF_ACT_COUNT; a++) {
		if (!cfg->bindings[a].set)
			continue;
		const tam_key_event_t *key = &cfg->bindings[a].key;
		(void)tam_key_name_format(key, names[a], sizeof names[a]);
		for (size_t i = 0; i < COUNT(builtin); i++) {
			tam_tui_action_t *entry = &table[i];
			if (strcmp(entry->id, configured[a]) != 0) {
				drop_key(entry, key);
				continue;
			}
			memset(entry->keys, 0, sizeof entry->keys);
			entry->keys[0] = names[a];
			if (second[a] && !same_key(second[a], key)) {
				/* Unless keymap.ini gave it to another action. */
				bool taken = false;
				for (int o = 0; o < TF_ACT_COUNT; o++)
					if (o != a && cfg->bindings[o].set &&
					    same_key(second[a], &cfg->bindings[o].key))
						taken = true;
				if (!taken)
					entry->keys[1] = second[a];
			}
		}
	}
}

tam_tui_actions_t *tf_actions_new(const struct tf_config *cfg, bool user,
                                  char *err, size_t errlen)
{
	static tam_tui_action_t table[COUNT(builtin)];
	memcpy(table, builtin, sizeof builtin);
	if (errlen)
		err[0] = '\0';
	apply_config(table, cfg);
	tam_tui_actions_t *a = tam_tui_actions_new("tam-file");
	if (!a || tam_tui_actions_add(a, TF_VIEW, table, COUNT(table)) < 0) {
		snprintf(err, errlen, "out of memory");
		tam_tui_actions_free(a);
		return NULL;
	}
	if (tam_tui_actions_load(a, user, NULL, err, errlen) < 0) {
		/* The built-in keys stand when only a user file is wrong. */
		char quit[64];
		if (!tam_tui_actions_key(a, TF_VIEW, "quit", quit, sizeof quit)) {
			tam_tui_actions_free(a);
			return NULL;
		}
	}
	return a;
}

static int write_line(void *ctx, const char *line, size_t len)
{
	FILE *out = ctx;
	/* The context is shown as "Browser", as tam-file 0.2.5 printed it. */
	if (len == 0 || fputc(line[0] == 'b' ? 'B' : line[0], out) == EOF ||
	    fwrite(line + 1, 1, len - 1, out) != len - 1)
		return -1;
	return 0;
}

int tf_binds_print(const tam_tui_actions_t *actions, FILE *out)
{
	return tam_tui_actions_binds(actions, write_line, out);
}

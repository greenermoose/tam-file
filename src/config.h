/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Strict reading of tam-file.ini, keymap.ini and theme.ini. */
#ifndef TAM_FILE_CONFIG_H
#define TAM_FILE_CONFIG_H

#include <stdbool.h>
#include <stddef.h>

#include <tam.h>
#include <tam_key.h>

enum tf_config_kind {
	TF_CFG_MAIN = 0,
	TF_CFG_KEYMAP,
	TF_CFG_THEME
};

enum tf_action {
	TF_ACT_OPEN = 0,
	TF_ACT_GUIDANCE,
	TF_ACT_REFRESH,
	TF_ACT_REDRAW,
	TF_ACT_SORT,
	TF_ACT_FILTER,
	TF_ACT_QUIT,
	TF_ACT_COUNT
};

enum tf_borders { TF_BORDERS_AUTO = 0, TF_BORDERS_ASCII, TF_BORDERS_UNICODE };
enum tf_highlight {
	TF_HIGHLIGHT_NONE = 0,
	TF_HIGHLIGHT_REVERSE,
	TF_HIGHLIGHT_UNDERLINE,
	TF_HIGHLIGHT_BOLD
};

struct tf_binding {
	tam_key_event_t key;
	bool set;
};

struct tf_config {
	char *startup_dir;
	bool show_hidden;
	int ratios[3];
	struct tf_binding bindings[TF_ACT_COUNT];
	enum tf_borders borders;
	enum tf_highlight highlight;
	unsigned set_flags;
};

void tf_config_init(struct tf_config *cfg);
void tf_config_free(struct tf_config *cfg);

/* Parse one file's text. Returns 0, or -1 with a message in err. */
int tf_config_parse_string(struct tf_config *cfg, enum tf_config_kind kind,
                           const char *text, char *err, size_t errlen);

/* Load the three files from config_dir; an explicit main file overrides
 * tam-file.ini. Missing files are not errors unless required is true. */
int tf_config_load(struct tf_config *cfg, const char *config_dir,
                   const char *main_file, bool required,
                   char *err, size_t errlen);

/* The configured key for an action, or its standard default. */
void tf_action_key(const struct tf_config *cfg, enum tf_action action,
                   tam_key_event_t *out);
bool tf_action_matches(const struct tf_config *cfg, enum tf_action action,
                       const tam_key_event_t *ev);
bool tf_key_equal(const tam_key_event_t *a, const tam_key_event_t *b);

const char *tf_action_name(enum tf_action action);

#endif

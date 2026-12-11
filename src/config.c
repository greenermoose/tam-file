/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-file: reading and checking its three INI files.
 *
 * Every section, key and value is checked. An unknown name, a repeated
 * key, a malformed value or a key outside a section is an error that
 * names the file's section and key. Nothing is silently ignored.
 */
#include "config.h"

#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>

enum {
	F_DIR = 1u << 0,
	F_HIDDEN = 1u << 1,
	F_RATIOS = 1u << 2,
	F_BORDERS = 1u << 3,
	F_HIGHLIGHT = 1u << 4
};

struct parse_ctx {
	struct tf_config *cfg;
	enum tf_config_kind kind;
	char *err;
	size_t errlen;
	char msg[256];
	bool failed;
};

static void set_err(char *err, size_t errlen, const char *fmt, ...)
	TAM_PRINTF(3, 4);

static void set_err(char *err, size_t errlen, const char *fmt, ...)
{
	if (!err || errlen == 0)
		return;
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(err, errlen, fmt, ap);
	va_end(ap);
}

static const char *action_names[TF_ACT_COUNT] = {
	"open", "guidance", "refresh", "redraw", "sort", "filter", "quit"
};

static const char *action_defaults[TF_ACT_COUNT] = {
	"Enter", "Ctrl+G", "Ctrl+U", "Ctrl+L", "Ctrl+S", "Ctrl+F", "Ctrl+Q"
};

const char *tf_action_name(enum tf_action action)
{
	if ((unsigned)action >= TF_ACT_COUNT)
		return NULL;
	return action_names[action];
}

void tf_config_init(struct tf_config *cfg)
{
	memset(cfg, 0, sizeof *cfg);
	cfg->ratios[0] = 20;
	cfg->ratios[1] = 50;
	cfg->ratios[2] = 30;
	cfg->borders = TF_BORDERS_ASCII;
	cfg->highlight = TF_HIGHLIGHT_REVERSE;
}

void tf_config_free(struct tf_config *cfg)
{
	free(cfg->startup_dir);
	tf_config_init(cfg);
}

static bool value_ok(const char *value)
{
	if (!value || *value == '\0')
		return false;
	for (const unsigned char *c = (const unsigned char *)value; *c; c++)
		if (*c < 0x20 || *c == 0x7f)
			return false;
	return true;
}

static bool parse_bool(const char *value, bool *out)
{
	if (strcmp(value, "true") == 0) {
		*out = true;
		return true;
	}
	if (strcmp(value, "false") == 0) {
		*out = false;
		return true;
	}
	return false;
}

/* Three integers from 1 to 90, separated by spaces, summing to 100. */
static bool parse_ratios(const char *value, int out[3])
{
	int n = 0;
	const char *p = value;
	while (*p) {
		while (isspace((unsigned char)*p))
			p++;
		if (*p == '\0')
			break;
		if (n == 3 || !isdigit((unsigned char)*p))
			return false;
		int v = 0;
		while (isdigit((unsigned char)*p)) {
			v = v * 10 + (*p - '0');
			if (v > 90)
				return false;
			p++;
		}
		if (v < 1 || (*p != '\0' && !isspace((unsigned char)*p)))
			return false;
		out[n++] = v;
	}
	if (n != 3 || out[0] + out[1] + out[2] != 100)
		return false;
	return true;
}

#define FAIL(...) do { \
	set_err(ctx->msg, sizeof ctx->msg, __VA_ARGS__); \
	ctx->failed = true; \
	return 1; \
} while (0)

static int handle_main(struct parse_ctx *ctx, const char *section,
                       const char *name, const char *value)
{
	struct tf_config *cfg = ctx->cfg;
	if (strcmp(section, "general") == 0) {
		if (strcmp(name, "startup_dir") == 0) {
			if (cfg->set_flags & F_DIR)
				FAIL("'startup_dir' is given twice in [general]");
			cfg->startup_dir = strdup(value);
			if (!cfg->startup_dir)
				FAIL("out of memory");
			cfg->set_flags |= F_DIR;
			return 0;
		}
		if (strcmp(name, "show_hidden") == 0) {
			if (cfg->set_flags & F_HIDDEN)
				FAIL("'show_hidden' is given twice in [general]");
			if (!parse_bool(value, &cfg->show_hidden))
				FAIL("'show_hidden' in [general] must be true or false");
			cfg->set_flags |= F_HIDDEN;
			return 0;
		}
		FAIL("unknown key '%s' in [general]", name);
	}
	if (strcmp(section, "layout") == 0) {
		if (strcmp(name, "ratios") == 0) {
			if (cfg->set_flags & F_RATIOS)
				FAIL("'ratios' is given twice in [layout]");
			int ratios[3];
			if (!parse_ratios(value, ratios))
				FAIL("'ratios' in [layout] must be three numbers "
				     "from 1 to 90 adding to 100");
			memcpy(cfg->ratios, ratios, sizeof cfg->ratios);
			cfg->set_flags |= F_RATIOS;
			return 0;
		}
		FAIL("unknown key '%s' in [layout]", name);
	}
	FAIL("unknown section '[%s]'", section);
}

bool tf_key_equal(const tam_key_event_t *a, const tam_key_event_t *b)
{
	if (!a || !b)
		return false;
	if (a->type != b->type || a->mods != b->mods)
		return false;
	if (a->type == TAM_KEY_CHAR && a->codepoint != b->codepoint)
		return false;
	if (a->type == TAM_KEY_MOUSE && a->button != b->button)
		return false;
	return true;
}

static int handle_keymap(struct parse_ctx *ctx, const char *section,
                         const char *name, const char *value)
{
	struct tf_config *cfg = ctx->cfg;
	if (strcmp(section, "bindings") != 0)
		FAIL("unknown section '[%s]'", section);
	for (int i = 0; i < TF_ACT_COUNT; i++) {
		if (strcmp(name, action_names[i]) != 0)
			continue;
		if (cfg->bindings[i].set)
			FAIL("'%s' is given twice in [bindings]", name);
		tam_key_event_t key;
		if (!tam_key_name_parse(value, &key))
			FAIL("'%s' in [bindings] is not a key name", name);
		for (int j = 0; j < TF_ACT_COUNT; j++)
			if (j != i && cfg->bindings[j].set &&
			    tf_key_equal(&cfg->bindings[j].key, &key))
				FAIL("key for '%s' is already bound in [bindings]",
				     name);
		cfg->bindings[i].key = key;
		cfg->bindings[i].set = true;
		return 0;
	}
	FAIL("unknown action '%s' in [bindings]", name);
}

static int handle_theme(struct parse_ctx *ctx, const char *section,
                        const char *name, const char *value)
{
	struct tf_config *cfg = ctx->cfg;
	if (strcmp(section, "theme") != 0)
		FAIL("unknown section '[%s]'", section);
	if (strcmp(name, "borders") == 0) {
		if (cfg->set_flags & F_BORDERS)
			FAIL("'borders' is given twice in [theme]");
		if (strcmp(value, "ascii") == 0)
			cfg->borders = TF_BORDERS_ASCII;
		else if (strcmp(value, "unicode") == 0)
			cfg->borders = TF_BORDERS_UNICODE;
		else
			FAIL("'borders' in [theme] must be ascii or unicode");
		cfg->set_flags |= F_BORDERS;
		return 0;
	}
	if (strcmp(name, "highlight") == 0) {
		if (cfg->set_flags & F_HIGHLIGHT)
			FAIL("'highlight' is given twice in [theme]");
		if (strcmp(value, "none") == 0)
			cfg->highlight = TF_HIGHLIGHT_NONE;
		else if (strcmp(value, "reverse") == 0)
			cfg->highlight = TF_HIGHLIGHT_REVERSE;
		else if (strcmp(value, "underline") == 0)
			cfg->highlight = TF_HIGHLIGHT_UNDERLINE;
		else if (strcmp(value, "bold") == 0)
			cfg->highlight = TF_HIGHLIGHT_BOLD;
		else
			FAIL("'highlight' in [theme] must be none, reverse, "
			     "underline or bold");
		cfg->set_flags |= F_HIGHLIGHT;
		return 0;
	}
	FAIL("unknown key '%s' in [theme]", name);
}

static int handle(void *user, const char *section, const char *name,
                  const char *value)
{
	struct parse_ctx *ctx = user;
	if (!section || *section == '\0')
		FAIL("key '%s' has no section", name ? name : "(none)");
	if (!name || *name == '\0')
		FAIL("empty key in '[%s]'", section);
	if (!value_ok(value))
		FAIL("'%s' in [%s] needs a value without control characters",
		     name, section);
	switch (ctx->kind) {
	case TF_CFG_MAIN:
		return handle_main(ctx, section, name, value);
	case TF_CFG_KEYMAP:
		return handle_keymap(ctx, section, name, value);
	case TF_CFG_THEME:
		return handle_theme(ctx, section, name, value);
	}
	FAIL("unknown configuration file");
}

static int finish_parse(struct parse_ctx *ctx, int result)
{
	if (ctx->failed) {
		if (result > 0)
			set_err(ctx->err, ctx->errlen, "line %d: %s",
			        result, ctx->msg);
		else
			set_err(ctx->err, ctx->errlen, "%s", ctx->msg);
		return -1;
	}
	if (result > 0) {
		set_err(ctx->err, ctx->errlen, "line %d is malformed", result);
		return -1;
	}
	if (result < 0) {
		set_err(ctx->err, ctx->errlen, "cannot read configuration");
		return -1;
	}
	return 0;
}

int tf_config_parse_string(struct tf_config *cfg, enum tf_config_kind kind,
                           const char *text, char *err, size_t errlen)
{
	struct parse_ctx ctx = { .cfg = cfg, .kind = kind, .err = err,
	                         .errlen = errlen, .msg = { 0 }, .failed = false };
	return finish_parse(&ctx, tam_ini_parse_string(text, handle, &ctx));
}

static int parse_path(struct tf_config *cfg, enum tf_config_kind kind,
                      const char *path, char *err, size_t errlen)
{
	struct parse_ctx ctx = { .cfg = cfg, .kind = kind, .err = err,
	                         .errlen = errlen, .msg = { 0 }, .failed = false };
	return finish_parse(&ctx, tam_ini_parse_file(path, handle, &ctx));
}

int tf_config_load(struct tf_config *cfg, const char *config_dir,
                   const char *main_file, bool required,
                   char *err, size_t errlen)
{
	static const char *names[] = {
		"tam-file.ini", "keymap.ini", "theme.ini"
	};
	if (!config_dir || *config_dir == '\0') {
		set_err(err, errlen, "no configuration directory");
		return -1;
	}
	for (int kind = 0; kind < 3; kind++) {
		char path[PATH_MAX];
		const char *use = NULL;
		if (kind == TF_CFG_MAIN && main_file) {
			use = main_file;
		} else {
			int n = snprintf(path, sizeof path, "%s/%s",
			                 config_dir, names[kind]);
			if (n < 0 || (size_t)n >= sizeof path) {
				set_err(err, errlen, "configuration path is too long");
				return -1;
			}
			use = path;
		}
		if (!tam_fs_file_exists(use)) {
			if (required && kind == TF_CFG_MAIN) {
				set_err(err, errlen, "cannot read '%s'", use);
				return -1;
			}
			continue;
		}
		if (parse_path(cfg, (enum tf_config_kind)kind, use,
		               err, errlen) < 0)
			return -1;
	}
	return 0;
}

void tf_action_key(const struct tf_config *cfg, enum tf_action action,
                   tam_key_event_t *out)
{
	if (!out || (unsigned)action >= TF_ACT_COUNT)
		return;
	if (cfg && cfg->bindings[action].set) {
		*out = cfg->bindings[action].key;
		return;
	}
	memset(out, 0, sizeof *out);
	if (!tam_key_name_parse(action_defaults[action], out))
		out->type = TAM_KEY_NONE;
}

bool tf_action_matches(const struct tf_config *cfg, enum tf_action action,
                       const tam_key_event_t *ev)
{
	tam_key_event_t key;
	if (!ev || (unsigned)action >= TF_ACT_COUNT)
		return false;
	tf_action_key(cfg, action, &key);
	return tf_key_equal(&key, ev);
}

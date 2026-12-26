/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The one table of tam-file's keys, and printing it for --binds. */
#ifndef TAM_FILE_BINDS_H
#define TAM_FILE_BINDS_H

#include "config.h"

#include <stdio.h>
#include <tam_tui.h>

#define TF_VIEW "browser"

/*
 * The keys in effect: the built-in table, then keymap.ini, then (with
 * `user`) the shared action files. NULL on failure, with the reason in
 * err. When only the action files are at fault the built-in keys are
 * returned, again with the reason in err.
 */
tam_tui_actions_t *tf_actions_new(const struct tf_config *cfg, bool user,
                                  char *err, size_t errlen);

/* Print the keys in effect, one "context<TAB>key<TAB>action<TAB>title"
 * line each. 0, or -1 when writing fails. */
int tf_binds_print(const tam_tui_actions_t *actions, FILE *out);

#endif

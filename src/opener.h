/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef TF_OPENER_H
#define TF_OPENER_H

#include <stdbool.h>
#include <tam_tui.h>

/* Lend the terminal to tam-open for one file, by its full path, and take it
 * back when that ends. False with the reason in `why` when the file was not
 * opened. */
bool tf_open_here(tam_tui_t *tui, const char *path, char *why, size_t cap);
/* Start tam-open for one file and leave it to its own window. */
bool tf_open_beside(const char *path, char *why, size_t cap);

#endif

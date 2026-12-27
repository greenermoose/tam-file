/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef TF_OPENER_H
#define TF_OPENER_H

#include <stdbool.h>
#include <tam_tui.h>

/* Lend the terminal to tam-open for one file, by its full path, and take it
 * back when that ends. False with the reason in `why` when the file was not
 * opened. */
bool tf_open_file(tam_tui_t *tui, const char *path, char *why, size_t cap);

#endif

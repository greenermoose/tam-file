/* SPDX-License-Identifier: GPL-3.0-or-later */
/* --binds: the keys in effect, for programs that list them. */
#ifndef TAM_FILE_BINDS_H
#define TAM_FILE_BINDS_H

#include "config.h"

#include <stdio.h>

/* One "context TAB key TAB action TAB title" line per key that does
 * something, in the order ui.c tries them. */
void tf_binds_print(const struct tf_config *cfg, FILE *out);

#endif

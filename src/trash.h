/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Compost: FreeDesktop Trash ($XDG_DATA_HOME/Trash) delete and restore.
 *
 * On disk this follows the FreeDesktop Trash Specification v1.0 so files
 * moved here interoperate with other tools; in tam-file it is called Compost.
 */
#ifndef TAM_FILE_TRASH_H
#define TAM_FILE_TRASH_H

#include "ops.h"

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>

struct tf_trash_info {
	char path[PATH_MAX]; /* original path, percent-decoded */
	char deleted[32];    /* DeletionDate (YYYY-MM-DDTHH:MM:SS), or "" */
};

/* The Compost root ($XDG_DATA_HOME/Trash or $HOME/.local/share/Trash). */
bool tf_trash_dir(char out[PATH_MAX], char *why, size_t cap);

/* The Compost files/ folder, where composted entries live. */
bool tf_trash_files_dir(char out[PATH_MAX], char *why, size_t cap);

/* Ensure Compost root, files/ and info/ exist (0700). */
bool tf_trash_ensure(char trash[PATH_MAX], char *why, size_t cap);

/* True when `path` is the Compost files/ folder. */
bool tf_trash_is_files_dir(const char *path);

/* Read <trash_dir>/info/<trash_name>.trashinfo. */
bool tf_trash_read_info(const char *trash_dir, const char *trash_name,
                        struct tf_trash_info *out, char *why, size_t cap);

/*
 * Reserve a unique slot in Compost, write and sync its .trashinfo, and fill
 * `op` (kind = TF_OP_TRASH) ready for tf_op_run or tf_job_start.
 */
bool tf_trash_prepare(const char *from, struct tf_op *op, char *why,
                      size_t cap);

/*
 * Read the .trashinfo for `trash_name` in `trash_dir` and fill `op`
 * (kind = TF_OP_RESTORE) ready for tf_op_check / tf_op_run / tf_job_start.
 */
bool tf_trash_restore_prepare(const char *trash_dir, const char *trash_name,
                              struct tf_op *op, char *why, size_t cap);

#endif

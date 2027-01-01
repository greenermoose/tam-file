/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef TAM_FILE_CLIP_H
#define TAM_FILE_CLIP_H

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>

enum { TF_CLIP_MAX_PATHS = 64 };

enum tf_clip_op {
	TF_CLIP_NONE = 0,
	TF_CLIP_INVALID,
	TF_CLIP_COPY,
	TF_CLIP_CUT,
};

/* Pure encoding/parsing helpers (tested directly without Wayland). */
bool tf_clip_encode_uri(const char *path, char *out, size_t cap);
bool tf_clip_decode_uri(const char *line, char *out, size_t cap);
bool tf_clip_parse_files(const char *payload, bool is_gnome_copied,
                         enum tf_clip_op *op_out,
                         char (*paths)[PATH_MAX], size_t max_paths,
                         size_t *count_out);

/* Wayland clipboard helpers via tam-copy / tam-paste / tam-shell. */
bool tf_clip_available(void);
bool tf_clip_publish_file(enum tf_clip_op op, const char *path);
bool tf_clip_read_files(enum tf_clip_op *op_out,
                        char (*paths)[PATH_MAX], size_t max_paths,
                        size_t *count_out);
void tf_clip_clear_cut(char *const *done, size_t count);
void tf_clip_notify_cut_done(const char *const *paths, size_t count);

#endif

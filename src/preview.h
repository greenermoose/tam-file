/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the right column shows about one entry: its details, and the text of
 * a file. A file is read a part at a time, so moving on costs nothing. */
#ifndef TAM_FILE_PREVIEW_H
#define TAM_FILE_PREVIEW_H

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>

/* The most of a file that is read. */
#define TF_PREVIEW_MAX (1024 * 1024)

struct tf_preview {
	char path[PATH_MAX]; /* "" when nothing is shown */
	char name[NAME_MAX + 1];
	char about[128];     /* size and date */
	char access[160];    /* permissions and owner */
	char note[128];      /* where a link goes, or why no text shows */
	char place[PATH_MAX]; /* a link's destination */
	bool error;          /* the note is an error */
	bool loading;        /* `fd` is open and there is more to read */
	int fd;
	bool more;           /* the file goes on after what was read */
	char *text;
	size_t len;
	size_t capacity;
	size_t *lines;       /* where each line starts */
	size_t line_count;
	size_t line_capacity;
};

/* Show `name` in the folder `dir`. */
void tf_preview_show(struct tf_preview *preview, const char *dir,
                     const char *name);
/* Read the next part of a file that is loading. */
void tf_preview_step(struct tf_preview *preview);
void tf_preview_close(struct tf_preview *preview);
/* The lines read so far, with one more to say that the file goes on. */
size_t tf_preview_count(const struct tf_preview *preview);
const char *tf_preview_line(const struct tf_preview *preview, size_t index,
                            size_t *len);

#endif

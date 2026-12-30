/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The words that the screen and the window both show. */
#ifndef TAM_FILE_WORDS_H
#define TAM_FILE_WORDS_H

#include "ui.h"

#include <time.h>

/* Whether signs outside ASCII can be used. */
bool tf_words_unicode(const struct tf_ui *ui);
const char *tf_words_arrow(const struct tf_ui *ui, bool desc);
void tf_words_size(const struct tf_browser_entry *entry, char *out, size_t cap);
void tf_words_date(const struct tf_ui *ui, time_t when, bool valid,
                   bool with_time, char *out, size_t cap);
/* Where the column in use is: "3/20   sort: name". */
void tf_words_state(const struct tf_ui *ui, char *out, size_t cap);
/* How far the copy or move under way is. */
void tf_words_job(const struct tf_ui *ui, char *out, size_t cap);
/* Where the entry shown in Compost came from, and when. False for any other. */
bool tf_words_compost(const struct tf_ui *ui, char *from, size_t from_cap,
                      char *when, size_t when_cap);

#endif

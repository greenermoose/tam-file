/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The words that the screen and the window both show. */
#ifndef TAM_FILE_WORDS_H
#define TAM_FILE_WORDS_H

#include "ui.h"

#include <time.h>

bool tf_words_unicode(const struct tf_ui *ui);
const char *tf_words_arrow(const struct tf_ui *ui, bool desc);
const char *tf_words_toggle(const struct tf_ui *ui, bool expanded);
const char *tf_words_kind(enum tf_entry_kind kind, bool broken);
void tf_words_size(const struct tf_browser_entry *entry, char *out, size_t cap);
void tf_words_date(const struct tf_ui *ui, time_t when, bool valid,
                   bool with_time, char *out, size_t cap);
void tf_words_find(const struct tf_ui *ui, char *out, size_t cap);
void tf_words_state(const struct tf_ui *ui, char *out, size_t cap);
void tf_words_job(const struct tf_ui *ui, char *out, size_t cap);
bool tf_words_compost(const struct tf_ui *ui, char *from, size_t from_cap,
                      char *when, size_t when_cap);

#endif

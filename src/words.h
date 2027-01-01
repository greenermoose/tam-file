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

enum { TF_DETAIL_COUNT = 10, TF_DETAIL_STATUS = 8, TF_GUIDE_COUNT = 10 };
extern const char *const tf_detail_labels[TF_DETAIL_COUNT];
extern const char *const tf_guide_lines[TF_GUIDE_COUNT];
struct tf_details {
	const char *values[TF_DETAIL_COUNT];
	char size[16], created[32], updated[32], from[PATH_MAX], when[128];
};
void tf_words_details(const struct tf_ui *ui, struct tf_details *details);
const char *tf_action_group(const char *id);
void tf_words_action(const struct tf_ui_action_item *action, bool unicode,
                     char *out, size_t cap);

#endif

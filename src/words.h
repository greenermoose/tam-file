/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The words that the screen and the window both show. */
#ifndef TAM_FILE_WORDS_H
#define TAM_FILE_WORDS_H

#include "ui.h"

#include <time.h>

bool tf_words_unicode(const struct tf_ui *ui);
const char *tf_words_arrow(const struct tf_ui *ui, bool desc);
const char *tf_words_toggle(const struct tf_ui *ui, bool expanded);
const char *tf_words_kind(enum tf_entry_kind kind);
void tf_words_size(const struct tf_browser_entry *entry, char *out, size_t cap);
void tf_words_date(const struct tf_ui *ui, time_t when, bool valid,
                   bool with_time, char *out, size_t cap);
void tf_words_find(const struct tf_ui *ui, char *out, size_t cap);
void tf_words_state(const struct tf_ui *ui, char *out, size_t cap);
void tf_words_job(const struct tf_ui *ui, char *out, size_t cap);
bool tf_words_compost(const struct tf_ui *ui, char *from, size_t from_cap,
                      char *when, size_t when_cap);

enum {
	TF_DETAIL_NAME, TF_DETAIL_TYPE, TF_DETAIL_SIZE, TF_DETAIL_CREATED,
	TF_DETAIL_UPDATED, TF_DETAIL_PERMISSIONS, TF_DETAIL_USER, TF_DETAIL_GROUP,
	TF_DETAIL_TARGET, TF_DETAIL_FROM, TF_DETAIL_COMPOSTED, TF_DETAIL_STATUS,
	TF_DETAIL_COUNT
};
enum { TF_DETAIL_LABEL_WIDTH = 12 };
extern const char *const tf_detail_labels[TF_DETAIL_COUNT];
/* The first steps the Guide teaches, one paragraph a line. */
extern const char tf_guide_intro[];
struct tf_details {
	const char *values[TF_DETAIL_COUNT];
	char size[16], created[32], updated[32], from[PATH_MAX], when[128];
};
void tf_words_details(const struct tf_ui *ui, struct tf_details *details);
const char *tf_action_group(const char *id);
void tf_words_action(const struct tf_ui_action_item *action, bool unicode,
                     char *out, size_t cap);

#endif

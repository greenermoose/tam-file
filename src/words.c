/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "words.h"
#include "trash.h"

#include <langinfo.h>
#include <stdio.h>
#include <string.h>

bool tf_words_unicode(const struct tf_ui *ui)
{
	if (ui->cfg->borders == TF_BORDERS_ASCII)
		return false;
	if (ui->cfg->borders == TF_BORDERS_UNICODE)
		return true;
	const char *cs = nl_langinfo(CODESET);
	return cs && (strcmp(cs, "UTF-8") == 0 || strcmp(cs, "utf8") == 0);
}

const char *tf_words_arrow(const struct tf_ui *ui, bool desc)
{
	if (tf_words_unicode(ui))
		return desc ? "\xe2\x96\xbc" : "\xe2\x96\xb2";
	return desc ? "v" : "^";
}

void tf_words_size(const struct tf_browser_entry *entry, char *out, size_t cap)
{
	static const char *const units[] = { "KiB", "MiB", "GiB", "TiB" };
	switch (entry->kind) {
	case TF_ENTRY_DIRECTORY:
		snprintf(out, cap, "<dir>");
		return;
	case TF_ENTRY_SYMLINK:
		snprintf(out, cap, "%s",
		         entry->broken_link ? "<broken>" : "<link>");
		return;
	case TF_ENTRY_FIFO:
		snprintf(out, cap, "<pipe>");
		return;
	case TF_ENTRY_SOCKET:
		snprintf(out, cap, "<sock>");
		return;
	case TF_ENTRY_DEVICE:
		snprintf(out, cap, "<dev>");
		return;
	case TF_ENTRY_OTHER:
		snprintf(out, cap, "<other>");
		return;
	case TF_ENTRY_FILE:
		break;
	}
	off_t sz = entry->size < 0 ? 0 : entry->size;
	if (sz < 1024) {
		snprintf(out, cap, "%d B", (int)sz);
		return;
	}
	double value = (double)sz;
	int unit = -1;
	do {
		value /= 1024;
		unit++;
	} while (value >= 1024 && unit < 3);
	snprintf(out, cap, "%.1f %s", value, units[unit]);
}

void tf_words_date(const struct tf_ui *ui, time_t when, bool valid,
                   bool with_time, char *out, size_t cap)
{
	const char *none = tf_words_unicode(ui) ? "\xe2\x80\x94" : "-";
	const char *fmt = with_time ? "%Y-%m-%d %H:%M" : "%Y-%m-%d";
	struct tm tm_val;
	if (!valid || !localtime_r(&when, &tm_val) ||
	    strftime(out, cap, fmt, &tm_val) == 0)
		snprintf(out, cap, "%s", none);
}

void tf_words_state(const struct tf_ui *ui, char *out, size_t cap)
{
	size_t len = 0;
	int n;
	if (ui->active == TF_RIGHT) {
		size_t count = tf_preview_count(&ui->preview);
		n = snprintf(out, cap, "line %zu of %zu",
		             count ? ui->view.top + 1 : 0, count);
	} else {
		const struct tf_browser *browser = &ui->browsers[ui->active];
		/* The row for the folder itself is not one of the entries. */
		size_t up = tf_browser_up_rows(browser);
		size_t count = browser->visible_count - up;
		n = snprintf(out, cap, "%zu/%zu   sort: %s %s",
		             count ? ui->lists[ui->active].current + 1 - up : 0,
		             count, tf_browser_sort_name(browser->sort_mode),
		             tf_words_arrow(ui, browser->sort_desc));
		if (n > 0 && *browser->filter && (size_t)n < cap) {
			len = (size_t)n;
			n = snprintf(out + len, cap - len, "   find: %s",
			             browser->filter);
		}
	}
	if (n < 0 || (len += (size_t)n) >= cap)
		return;
	const char *lock = ui->locked[TF_CENTER] ? "   file locked" :
	                   ui->locked[TF_LEFT] ? "   folder locked" : "";
	snprintf(out + len, cap - len, "%s", lock);
}

void tf_words_job(const struct tf_ui *ui, char *out, size_t cap)
{
	const struct tf_job *job = &ui->job;
	int percent = job->total ?
		(int)((double)job->done * 100 / (double)job->total) : 0;
	const char *verb = job->op.kind == TF_OP_TRASH ? "Moving to Compost" :
		job->op.kind == TF_OP_RESTORE ? "Restoring" :
		job->op.move ? "Moving" : "Copying";
	const char *label = tf_base_name(job->op.kind == TF_OP_RESTORE ?
		job->op.to : job->op.from);
	snprintf(out, cap, "%s %d%%  %.255s", verb, percent, label);
}

bool tf_words_compost(const struct tf_ui *ui, char *from, size_t from_cap,
                      char *when, size_t when_cap)
{
	char root[PATH_MAX];
	struct tf_trash_info info;
	if (!tf_trash_is_files_dir(ui->folder) || !tf_trash_dir(root, NULL, 0) ||
	    !tf_trash_read_info(root, ui->preview.name, &info, NULL, 0))
		return false;
	snprintf(from, from_cap, "From: %s", info.path);
	when[0] = '\0';
	if (*info.deleted)
		snprintf(when, when_cap, "Composted: %s", info.deleted);
	return true;
}

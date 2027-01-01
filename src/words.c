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

const char *tf_words_toggle(const struct tf_ui *ui, bool expanded)
{
	if (tf_words_unicode(ui))
		return expanded ? "\xe2\x96\xbe" : "\xe2\x96\xb8";
	return expanded ? "v" : ">";
}

const char *tf_words_kind(enum tf_entry_kind kind)
{
	switch (kind) {
	case TF_ENTRY_DIRECTORY: return "Folder";
	case TF_ENTRY_FILE:      return "File";
	case TF_ENTRY_SYMLINK:   return "Symbolic link";
	case TF_ENTRY_FIFO:      return "Pipe";
	case TF_ENTRY_SOCKET:    return "Socket";
	case TF_ENTRY_DEVICE:    return "Device";
	default:                 return "Other";
	}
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

void tf_words_find(const struct tf_ui *ui, char *out, size_t cap)
{
	if (!*ui->find_query) {
		out[0] = '\0';
		return;
	}
	if (*ui->find.error) {
		snprintf(out, cap, "%s", ui->find.error);
		return;
	}
	if (ui->find.loading) {
		snprintf(out, cap, "%zu found (searching...)", ui->find.count);
		return;
	}
	if (ui->find.truncated) {
		snprintf(out, cap, "%zu+ matches (capped)", ui->find.count);
		return;
	}
	snprintf(out, cap, "%zu %s", ui->find.count,
	         ui->find.count == 1 ? "match" : "matches");
}

void tf_words_state(const struct tf_ui *ui, char *out, size_t cap)
{
	if (tf_ui_selected_is_dir(ui)) {
		const struct tf_browser *b = &ui->center;
		snprintf(out, cap, "%zu/%zu   sort: %s %s",
		         b->visible_count ? ui->center_list.current + 1 : 0,
		         b->visible_count, tf_browser_sort_name(b->sort_mode),
		         tf_words_arrow(ui, b->sort_desc));
		return;
	}
	size_t count = tf_preview_count(&ui->preview);
	snprintf(out, cap, "%s   line %zu of %zu",
	         ui->render_mode ? "rendered" : "raw",
	         count ? ui->view.top + 1 : 0, count);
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
	if (!tf_trash_is_files_dir(ui->selected_dir) ||
	    !tf_trash_dir(root, NULL, 0) ||
	    !tf_trash_read_info(root, tf_base_name(ui->selected_path), &info,
	                        NULL, 0))
		return false;
	snprintf(from, from_cap, "%s", info.path);
	when[0] = '\0';
	if (*info.deleted)
		snprintf(when, when_cap, "%s", info.deleted);
	return true;
}

const char *const tf_detail_labels[TF_DETAIL_COUNT] = {
	"Name:", "Type:", "Size:", "Created:", "Updated:", "Permissions:",
	"User:", "Group:", "Target:", "From:", "Composted:", "Status:"
};

void tf_words_details(const struct tf_ui *ui, struct tf_details *d)
{
	const struct tf_preview *p = &ui->preview;
	memset(d, 0, sizeof *d);
	if (ui->preview_has_meta) {
		if (ui->selected_kind == TF_ENTRY_FILE) {
			const struct tf_browser_entry entry = {
				.kind = TF_ENTRY_FILE, .size = ui->preview_size
			};
			tf_words_size(&entry, d->size, sizeof d->size);
		}
		tf_words_date(ui, ui->preview_btime, ui->preview_has_btime, true,
		              d->created, sizeof d->created);
		tf_words_date(ui, ui->preview_mtime, ui->preview_mtime != 0, true,
		              d->updated, sizeof d->updated);
	}
	(void)tf_words_compost(ui, d->from, sizeof d->from, d->when, sizeof d->when);
	const char *values[] = {
		tf_base_name(ui->selected_path),
		tf_words_kind(ui->selected_kind),
		d->size, d->created, d->updated, p->permissions, p->user, p->group,
		p->place, d->from, d->when, p->note
	};
	memcpy(d->values, values, sizeof values);
}

const char *const tf_guide_lines[TF_GUIDE_COUNT] = {
	"Browse files and folders",
	"Explorer shows the tree, the center shows contents, and Details and Actions apply to the selected item.",
	"Click an Explorer row or press Enter to lock it. Repeat to release. Click a different row to lock that item.",
	"In the window, hover over a scrollbar thumb to grab it. Click to keep scrolling without holding the button. Click again to release.",
	"Find files and folders",
	"Lock a folder and open Find with Ctrl+F or /. For a file, Find starts in its containing folder.",
	"Find searches subfolders and ignores case. Use a slash in the query to match paths relative to the search folder.",
	"Plain text matches part of the name. Click Regexp or use Alt+R for POSIX extended regular expressions.",
	"filename matches anywhere. .*filename.* works too. *filename* is glob syntax and gives a regexp error.",
	"Try \\.pdf$ for PDF names. Use Clear or Escape in the Find field to reset the search."
};

static const struct action_words {
	const char *id, *group, *icon;
} action_words[] = {
	{ "open", "", "↗" },
	{ "expand-folder", "", "▾" },
	{ "collapse-folder", "", "▸" },
	{ "new-folder", "Create", "+" },
	{ "new-file", "Create", "+" },
	{ "copy", "Clipboard", "⧉" },
	{ "cut", "Clipboard", "✂" },
	{ "paste", "Clipboard", "↓" },
	{ "copy-path", "Clipboard", "⧉" },
	{ "rename", "Manage", "✎" },
	{ "update", "Manage", "↻" },
	{ "undo", "Manage", "↶" },
	{ "delete", "Manage", "×" }
};

static const struct action_words *action_word(const char *id)
{
	for (size_t i = 0; i < sizeof action_words / sizeof *action_words; i++)
		if (strcmp(action_words[i].id, id) == 0)
			return &action_words[i];
	return NULL;
}

const char *tf_action_group(const char *id)
{
	const struct action_words *words = action_word(id);
	return words ? words->group : "";
}

void tf_words_action(const struct tf_ui_action_item *action, bool unicode,
                     char *out, size_t cap)
{
	const struct action_words *words = action_word(action->id);
	if (unicode && words)
		snprintf(out, cap, "%s  %s", words->icon, action->label);
	else
		snprintf(out, cap, "%s", action->label);
}

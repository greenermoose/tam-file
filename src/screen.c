/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "screen.h"
#include "opener.h"
#include "words.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef TAM_FILE_VERSION
#define TAM_FILE_VERSION "unknown"
#endif

enum {
	TF_ROLE_HEADER = TAM_TUI_ROLE_PROGRAM,
	TF_ROLE_HEADER_SORT,
	TF_ROLE_SORT_COL,
	TF_ROLE_DIR
};

static int entry_role(enum tf_entry_kind kind, bool broken)
{
	switch (kind) {
	case TF_ENTRY_DIRECTORY:
		return TF_ROLE_DIR;
	case TF_ENTRY_SYMLINK:
		return broken ? TAM_TUI_ROLE_ERROR : TAM_TUI_ROLE_DIM;
	case TF_ENTRY_FIFO:
	case TF_ENTRY_SOCKET:
	case TF_ENTRY_DEVICE:
	case TF_ENTRY_OTHER:
		return TAM_TUI_ROLE_DIM;
	case TF_ENTRY_FILE:
	default:
		return TAM_TUI_ROLE_TEXT;
	}
}

/* ---- List models ---------------------------------------------------- */

static size_t sec_count(void *ctx)
{
	struct tf_pane *p = ctx;
	return tf_ui_left_count(p->ui, (enum tf_left_section)p->kind);
}

static void sec_row(void *ctx, size_t index, tam_tui_row_t *out)
{
	struct tf_pane *p = ctx;
	struct tf_ui *ui = p->ui;
	enum tf_left_section sec = (enum tf_left_section)p->kind;
	const char *path = NULL, *label = NULL;
	enum tf_entry_kind kind = TF_ENTRY_OTHER;
	bool broken = false;
	if (!tf_ui_left_info(ui, sec, index, &path, &label, &kind, &broken))
		return;
	if (sec == TF_SEC_EXPLORER) {
		struct tf_tree_node *n = tf_tree_at(&ui->tree, index);
		int depth = n ? n->depth : 0;
		if (depth > 16)
			depth = 16;
		char indent[40];
		memset(indent, ' ', (size_t)depth * 2);
		indent[depth * 2] = '\0';
		const char *tog = (n && n->kind == TF_ENTRY_DIRECTORY) ?
			tf_words_toggle(ui, n->expanded) : " ";
		const char *slash = (n && n->kind == TF_ENTRY_DIRECTORY &&
		                     !tf_is_top(n->path)) ? "/" : "";
		snprintf(p->cell, sizeof p->cell, "%s%s %s%s%s", indent, tog,
		         ui->explorer_locked && strcmp(path, ui->selected_path) == 0 ?
		         "[Locked] " : "", label, slash);
		out->cells[0] = p->cell;
	} else {
		const char *slash = (kind == TF_ENTRY_DIRECTORY &&
		                     !tf_is_top(path)) ? "/" : "";
		snprintf(p->cell, sizeof p->cell, "%s%s", label, slash);
		out->cells[0] = p->cell;
	}
	out->role = entry_role(kind, broken);
	if (strcmp(path, ui->selected_path) == 0 && ui->selected_section == sec) {
		out->role = TAM_TUI_ROLE_ACCENT;
		out->marked = true;
	}
}

static size_t center_count(void *ctx)
{
	return ((struct tf_pane *)ctx)->ui->center.visible_count;
}

static void center_row(void *ctx, size_t index, tam_tui_row_t *out)
{
	struct tf_pane *p = ctx;
	const struct tf_ui *ui = p->ui;
	const struct tf_browser_entry *entry =
		tf_browser_get(&ui->center, index);
	if (!entry)
		return;
	const char *sign = entry->kind == TF_ENTRY_DIRECTORY ? "/" :
	                   entry->kind == TF_ENTRY_SYMLINK ? "@" : "";
	snprintf(p->cell, sizeof p->cell, "%s%s", entry->name, sign);
	tf_words_size(entry, p->size, sizeof p->size);
	tf_words_date(ui, entry->btime, entry->has_btime, p->show_time,
	              p->created, sizeof p->created);
	tf_words_date(ui, entry->mtime, entry->mtime != 0, p->show_time,
	              p->updated, sizeof p->updated);
	out->cells[0] = p->cell;
	out->cells[1] = p->size;
	out->cells[2] = p->created;
	out->cells[3] = p->updated;
	out->role = entry_role(entry->kind, entry->broken_link);
}

static size_t actions_count(void *ctx)
{
	return ((struct tf_pane *)ctx)->ui->action_count;
}

static void actions_row(void *ctx, size_t index, tam_tui_row_t *out)
{
	struct tf_pane *p = ctx;
	if (index >= p->ui->action_count)
		return;
	const struct tf_ui_action_item *it = &p->ui->actions[index];
	tf_words_action(it, tf_words_unicode(p->ui), p->cell, sizeof p->cell);
	out->cells[0] = p->cell;
	out->role = !it->enabled ? TAM_TUI_ROLE_DIM :
	            it->danger ? TAM_TUI_ROLE_ERROR : TAM_TUI_ROLE_TEXT;
}

/* ---- Rendered preview cache ----------------------------------------- */

static void free_rendered(struct tf_screen *s)
{
	tam_render_buf_free(&s->rendered);
	tam_render_buf_init(&s->rendered);
	free(s->r_lines);
	s->r_lines = NULL;
	s->r_line_count = 0;
	s->r_line_cap = 0;
	s->rendered_path[0] = '\0';
	s->rendered_len = 0;
	s->rendered_cols = 0;
}

static void ensure_rendered(struct tf_screen *s, int cols)
{
	struct tf_ui *ui = s->ui;
	struct tf_preview *p = &ui->preview;
	enum tam_render_format fmt = tf_ui_preview_format(ui);
	if (!ui->render_mode || fmt == TAM_RENDER_FORMAT_RAW || !p->text || !p->len) {
		if (s->rendered.data)
			free_rendered(s);
		return;
	}
	if (cols < 20)
		cols = 20;
	if (strcmp(s->rendered_path, p->path) == 0 &&
	    s->rendered_len == p->len && s->rendered_cols == cols)
		return;
	free_rendered(s);
	bool ascii = !tf_words_unicode(ui);
	switch (fmt) {
	case TAM_RENDER_FORMAT_MARKDOWN:
		tam_render_markdown(&s->rendered, p->text, p->len, cols, ascii);
		break;
	case TAM_RENDER_FORMAT_HTML:
		tam_render_html(&s->rendered, p->text, p->len, cols, ascii);
		break;
	case TAM_RENDER_FORMAT_MERMAID:
		tam_render_mermaid(&s->rendered, p->text, p->len, cols, ascii);
		break;
	default:
		return;
	}
	if (s->rendered.oom || !s->rendered.data) {
		free_rendered(s);
		return;
	}
	snprintf(s->rendered_path, sizeof s->rendered_path, "%s", p->path);
	s->rendered_len = p->len;
	s->rendered_cols = cols;
	/* Index line starts */
	if (s->rendered.len == 0)
		return;
	size_t cap = 64;
	s->r_lines = malloc(cap * sizeof *s->r_lines);
	if (!s->r_lines)
		return;
	s->r_line_cap = cap;
	s->r_lines[s->r_line_count++] = 0;
	for (size_t i = 0; i < s->rendered.len; i++) {
		if (s->rendered.data[i] == '\n' && i + 1 < s->rendered.len) {
			if (s->r_line_count == s->r_line_cap) {
				size_t next = s->r_line_cap * 2;
				size_t *arr = realloc(s->r_lines, next * sizeof *arr);
				if (!arr)
					break;
				s->r_lines = arr;
				s->r_line_cap = next;
			}
			s->r_lines[s->r_line_count++] = i + 1;
		}
	}
}

static size_t text_count(void *ctx)
{
	struct tf_screen *s = ctx;
	if (s->ui->render_mode && s->rendered.data && s->r_line_count > 0)
		return s->r_line_count;
	return tf_preview_count(&s->ui->preview);
}

static void text_line(void *ctx, size_t index, tam_tui_line_t *out)
{
	struct tf_screen *s = ctx;
	if (s->ui->render_mode && s->rendered.data && index < s->r_line_count) {
		size_t start = s->r_lines[index];
		size_t end = index + 1 < s->r_line_count ?
			s->r_lines[index + 1] : s->rendered.len;
		if (end > start && s->rendered.data[end - 1] == '\n')
			end--;
		out->text = s->rendered.data + start;
		out->len = end - start;
		return;
	}
	out->text = tf_preview_line(&s->ui->preview, index, &out->len);
}

/* ---- Drawing -------------------------------------------------------- */

static void header_label(const struct tf_ui *ui, const char *base,
                         bool active, bool desc, char *out, size_t cap)
{
	if (active)
		snprintf(out, cap, "%s %s", base, tf_words_arrow(ui, desc));
	else
		snprintf(out, cap, "%s", base);
}

static int put_wrapped(struct tf_screen *s, tam_tui_rect_t area, int row,
                       const char *text, int role)
{
	size_t len = strlen(text);
	size_t part = area.cols > 5 ? (size_t)area.cols - 1 : 4;
	while (len > 0 && row < area.rows) {
		size_t n = len < part ? len : part;
		while (n < len && n > 1 && ((unsigned char)text[n] & 0xC0) == 0x80)
			n--;
		tam_tui_put(s->tui, area, row++, 1, text, n, role);
		text += n;
		len -= n;
	}
	return row;
}

static void draw_find_row(struct tf_screen *s, tam_tui_rect_t area)
{
	struct tf_ui *ui = s->ui;
	tam_tui_fill(s->tui, area, TAM_TUI_ROLE_STATUS);
	const tam_tui_button_t btns[] = {
		{ ui->find_regex ? "Regexp On" : "Regexp Off", "toggle-regex" },
		{ "Find", "find" },
		{ "Clear", "clear-find" }
	};
	int used = tam_tui_buttons(s->tui, area, 0, btns, *ui->find_query ? 3 : 2,
	                           ui->focus == TF_FOCUS_REGEX ? 0 : SIZE_MAX);
	tam_tui_put(s->tui, area, 0, used + 1,
	            *ui->find_query ? ui->find_query : "Find files and folders",
	            TAM_TUI_NUL, ui->focus == TF_FOCUS_FIND ?
	            TAM_TUI_ROLE_CURRENT : TAM_TUI_ROLE_TEXT);
	char note[256], scope[PATH_MAX + 8];
	tf_words_find(ui, note, sizeof note);
	const char *root = *ui->find_query ? ui->find_root : ui->selected_dir;
	snprintf(scope, sizeof scope, "In %s", root);
	if (area.rows < 2)
		return;
	int scope_col = *note ? tam_tui_put(s->tui, area, 1, 1, note, TAM_TUI_NUL,
	    ui->find.error[0] ? TAM_TUI_ROLE_ERROR : TAM_TUI_ROLE_TEXT) + 3 : 1;
	if (scope_col < area.cols)
		tam_tui_put(s->tui, area, 1, scope_col, scope, TAM_TUI_NUL, TAM_TUI_ROLE_DIM);
}

static void draw_left(struct tf_screen *s, tam_tui_rect_t area)
{
	struct tf_ui *ui = s->ui;
	if (area.cols <= 0 || area.rows <= 0)
		return;
	static const char *const names[TF_SEC_COUNT] = {
		"Matches", "Explorer", "History"
	};
	static const char *const toggle_actions[TF_SEC_COUNT] = {
		"toggle-sec-matches", "toggle-sec-explorer", "toggle-sec-history"
	};
	tam_tui_pane_t panes[TF_SEC_COUNT];
	for (int i = 0; i < TF_SEC_COUNT; i++) {
		size_t count = tf_ui_left_count(ui, (enum tf_left_section)i);
		bool open = ui->sec_open[i] && count > 0;
		panes[i] = (tam_tui_pane_t){
			.min = 1,
			.weight = open ? (i == TF_SEC_EXPLORER ? 3 : 1) : 0,
			.keep = i == TF_SEC_EXPLORER ? 3 : 1
		};
	}
	tam_tui_rect_t sec_area[TF_SEC_COUNT];
	if (tam_tui_split(s->tui, area, TAM_TUI_STACKED, panes, TF_SEC_COUNT,
	                  sec_area) < 0)
		return;
	for (int i = 0; i < TF_SEC_COUNT; i++) {
		if (sec_area[i].rows <= 0)
			continue;
		size_t count = tf_ui_left_count(ui, (enum tf_left_section)i);
		char hdr[64];
		const char *tog = tf_words_toggle(ui, ui->sec_open[i]);
		if (i == TF_SEC_EXPLORER)
			snprintf(hdr, sizeof hdr, "%s %s", tog, names[i]);
		else
			snprintf(hdr, sizeof hdr, "%s %s (%zu)", tog, names[i], count);
		bool focused = ui->focus == (enum tf_focus)(TF_FOCUS_MATCHES + i);
		tam_tui_rect_t hrow = { sec_area[i].row, sec_area[i].col, 1,
		                        sec_area[i].cols };
		tam_tui_fill(s->tui, hrow, focused && (!ui->sec_open[i] || count == 0) ?
		             TAM_TUI_ROLE_CURRENT : TAM_TUI_ROLE_TITLE);
		tam_tui_put(s->tui, hrow, 0, 1, hdr, TAM_TUI_NUL,
		            focused && (!ui->sec_open[i] || count == 0) ?
		            TAM_TUI_ROLE_CURRENT : TAM_TUI_ROLE_TITLE);
		(void)toggle_actions;
		if (sec_area[i].rows > 1 && ui->sec_open[i] && count > 0) {
			tam_tui_rect_t larea = { sec_area[i].row + 1, sec_area[i].col,
			                         sec_area[i].rows - 1,
			                         sec_area[i].cols };
			s->panes[i].ui = ui;
			s->panes[i].kind = i;
			const tam_tui_list_model_t model = {
				sec_count, sec_row, &s->panes[i], NULL, 0
			};
			tam_tui_list_draw(s->tui, larea, &ui->sec_lists[i], &model,
			                  focused);
		}
	}
}

static void draw_center(struct tf_screen *s, tam_tui_rect_t area)
{
	struct tf_ui *ui = s->ui;
	if (area.cols <= 0 || area.rows <= 0)
		return;
	tam_tui_rect_t bar = { area.row, area.col, 1, area.cols };
	tam_tui_rect_t body = { area.row + 1, area.col, area.rows - 1, area.cols };
	tam_tui_fill(s->tui, bar, TAM_TUI_ROLE_STATUS);

	if (tf_ui_selected_is_dir(ui)) {
		const struct tf_browser *b = &ui->center;
		char info[PATH_MAX + 64];
		snprintf(info, sizeof info, "%s  (%zu %s)", ui->selected_path,
		         b->visible_count, b->visible_count == 1 ? "item" : "items");
		tam_tui_put(s->tui, bar, 0, 1, info, TAM_TUI_NUL, TAM_TUI_ROLE_DIM);
		if (body.rows <= 0)
			return;
		char hdr[4][24];
		bool s_name = b->sort_mode == TF_SORT_NAME ||
		              b->sort_mode == TF_SORT_NATURAL;
		bool s_size = b->sort_mode == TF_SORT_SIZE;
		bool s_created = b->sort_mode == TF_SORT_CREATED;
		bool s_updated = b->sort_mode == TF_SORT_MTIME;
		bool with_time = body.cols >= 76;
		s->panes[3].ui = ui;
		s->panes[3].kind = 3;
		s->panes[3].show_time = with_time;
		int date_min = with_time ? 18 : 12;
		int size_min = with_time ? 11 : 10;
		header_label(ui, "Name", s_name, b->sort_desc, hdr[0], sizeof hdr[0]);
		header_label(ui, "Size", s_size, b->sort_desc, hdr[1], sizeof hdr[1]);
		header_label(ui, "Created", s_created, b->sort_desc, hdr[2], sizeof hdr[2]);
		header_label(ui, "Updated", s_updated, b->sort_desc, hdr[3], sizeof hdr[3]);
		const tam_tui_column_t cols[4] = {
			{ { 12, 1, 4 }, false, hdr[0], "sort-name",
			  s_name ? TF_ROLE_HEADER_SORT : TF_ROLE_HEADER,
			  s_name ? TF_ROLE_SORT_COL : 0 },
			{ { size_min, 0, 3 }, true, hdr[1], "sort-size",
			  s_size ? TF_ROLE_HEADER_SORT : TF_ROLE_HEADER,
			  s_size ? TF_ROLE_SORT_COL : 0 },
			{ { date_min, 0, 1 }, true, hdr[2], "sort-created",
			  s_created ? TF_ROLE_HEADER_SORT : TF_ROLE_HEADER,
			  s_created ? TF_ROLE_SORT_COL : 0 },
			{ { date_min, 0, 2 }, true, hdr[3], "sort-updated",
			  s_updated ? TF_ROLE_HEADER_SORT : TF_ROLE_HEADER,
			  s_updated ? TF_ROLE_SORT_COL : 0 },
		};
		const tam_tui_list_model_t model = {
			center_count, center_row, &s->panes[3], cols, 4
		};
		tam_tui_list_draw(s->tui, body, &ui->center_list, &model,
		                  ui->focus == TF_FOCUS_CENTER);
		if (b->complete && b->visible_count == 0 && body.rows > 1) {
			tam_tui_put(s->tui, body, 1, 2,
			            b->failed ? b->error :
			            b->skipped_hidden ? "Only hidden files" : "Empty folder",
			            TAM_TUI_NUL,
			            b->failed ? TAM_TUI_ROLE_ERROR : TAM_TUI_ROLE_DIM);
		}
		return;
	}

	/* File viewer with Raw / Rendered toggle */
	static const tam_tui_button_t modes[2] = {
		{ "Raw", "view-raw" },
		{ "Rendered", "view-rendered" }
	};
	enum tam_render_format fmt = tf_ui_preview_format(ui);
	bool can_render = fmt != TAM_RENDER_FORMAT_RAW;
	tam_tui_rect_t barea = { bar.row, bar.col + 1, 1,
	                         bar.cols > 2 ? bar.cols - 2 : bar.cols };
	(void)tam_tui_buttons(s->tui, barea, 1, modes, can_render ? 2 : 1,
	                      ui->render_mode && can_render ? 1 : 0);
	if (body.rows <= 0)
		return;
	ensure_rendered(s, body.cols > 2 ? body.cols - 2 : body.cols);
	const tam_tui_view_model_t model = { text_count, text_line, s };
	tam_tui_view_draw(s->tui, body, &ui->view, &model);
}

static void draw_right(struct tf_screen *s, tam_tui_rect_t area)
{
	struct tf_ui *ui = s->ui;
	if (area.cols <= 0 || area.rows <= 0)
		return;
	int row = 0;
	tam_tui_put(s->tui, area, row++, 1, "Details", TAM_TUI_NUL, TAM_TUI_ROLE_TITLE);
	struct tf_details details;
	tf_words_details(ui, &details);
	tam_tui_rect_t values = area;
	values.col += TF_DETAIL_LABEL_WIDTH + 1;
	values.cols -= TF_DETAIL_LABEL_WIDTH + 1;
	values.rows = area.rows > 5 ? area.rows - 5 : area.rows;
	for (int i = 0; i < TF_DETAIL_COUNT && row < values.rows; i++) {
		if (!*details.values[i])
			continue;
		char label[TF_DETAIL_LABEL_WIDTH + 1];
		snprintf(label, sizeof label, "%*s", TF_DETAIL_LABEL_WIDTH, tf_detail_labels[i]);
		tam_tui_put(s->tui, area, row, 0, label, TAM_TUI_NUL, TAM_TUI_ROLE_DIM);
		row = put_wrapped(s, values, row, details.values[i],
		                  i == TF_DETAIL_STATUS && ui->preview.error ? TAM_TUI_ROLE_ERROR :
		                  TAM_TUI_ROLE_TEXT);
	}
	row++;
	if (row >= area.rows)
		return;
	tam_tui_put(s->tui, area, row++, 1, "Actions", TAM_TUI_NUL,
	            TAM_TUI_ROLE_TITLE);
	if (row >= area.rows)
		return;
	s->panes[4].ui = ui;
	s->panes[4].kind = 4;
	s->actions_list.current = ui->action_index;
	tam_tui_rect_t aarea = { area.row + row, area.col, area.rows - row,
	                         area.cols };
	const tam_tui_list_model_t model = {
		actions_count, actions_row, &s->panes[4], NULL, 0
	};
	tam_tui_list_draw(s->tui, aarea, &s->actions_list, &model,
	                  ui->focus == TF_FOCUS_ACTION);
}

static void draw_status(struct tf_screen *s)
{
	struct tf_ui *ui = s->ui;
	if (ui->error) {
		const tam_tui_status_t st = {
			.left = ui->message, .left_role = TAM_TUI_ROLE_ERROR
		};
		tam_tui_status(s->tui, &st);
		return;
	}
	if (ui->job.pid > 0) {
		char text[NAME_MAX + 64];
		tf_words_job(ui, text, sizeof text);
		const tam_tui_status_t st = {
			.left = *ui->message ? ui->message : text
		};
		tam_tui_status(s->tui, &st);
		return;
	}
	char state[256];
	tf_words_state(ui, state, sizeof state);
	const tam_tui_status_t st = {
		.left = *ui->message ? ui->message : state,
		.hints = tam_tui_hints(s->tui),
		.version = TAM_FILE_VERSION,
		.name = "tam-file",
	};
	tam_tui_status(s->tui, &st);
}

struct guide_lines {
	char text[160][192];
	size_t count;
};

static size_t guide_count(void *data)
{
	return ((struct guide_lines *)data)->count;
}

static void guide_line(void *data, size_t index, tam_tui_line_t *out)
{
	out->text = ((struct guide_lines *)data)->text[index];
	out->len = TAM_TUI_NUL;
}

static void guide_add(struct guide_lines *lines, const char *text, int width)
{
	size_t limit = width > 1 && width < 192 ? (size_t)width : 191;
	while (*text && lines->count < sizeof lines->text / sizeof lines->text[0]) {
		size_t len = strlen(text);
		size_t count = len < limit ? len : limit;
		for (size_t split = count; split > 0 && count < len; split--) {
			if (text[split] == ' ') {
				count = split;
				break;
			}
		}
		snprintf(lines->text[lines->count++], 192, "%.*s", (int)count, text);
		text += count;
		while (*text == ' ')
			text++;
	}
}

static void draw_guide(struct tf_screen *s, tam_tui_rect_t area)
{
	struct guide_lines lines = {0};
	for (int i = 0; i < TF_GUIDE_COUNT; i++)
		guide_add(&lines, tf_guide_lines[i], area.cols);
	guide_add(&lines, "Keyboard shortcuts", area.cols);
	const tam_tui_action_t *actions[64];
	size_t count = tam_tui_actions_list(s->actions, TF_VIEW, actions, 64);
	for (size_t i = 0; i < count; i++) {
		char key[64], line[192];
		if (tam_tui_actions_key(s->actions, TF_VIEW, actions[i]->id, key, sizeof key)) {
			snprintf(line, sizeof line, "%s  %s", key, actions[i]->title);
			guide_add(&lines, line, area.cols);
		}
	}
	s->guide_count = lines.count;
	const tam_tui_view_model_t model = { guide_count, guide_line, &lines };
	tam_tui_view_draw(s->tui, area, &s->guide, &model);
}

int tf_screen_draw(struct tf_screen *s)
{
	struct tf_ui *ui = s->ui;
	tam_tui_menu_title(s->tui, tf_base_name(ui->selected_path));
	tam_tui_frame_begin(s->tui);
	(void)tam_tui_title(s->tui, "tam-file", ui->selected_path);
	tam_tui_rect_t body = tam_tui_body(s->tui);
	if (s->guide_open) {
		draw_guide(s, body);
		const tam_tui_status_t status = { .left = "Escape closes Guide" };
		tam_tui_status(s->tui, &status);
		return tam_tui_frame_end(s->tui);
	}
	if (body.rows > 1) {
		int find_rows = body.rows > 3 ? 2 : 1;
		tam_tui_rect_t find_row = { body.row, body.col, find_rows, body.cols };
		tam_tui_rect_t main_body = { body.row + find_rows, body.col,
		                             body.rows - find_rows, body.cols };
		draw_find_row(s, find_row);
		const int *ratios = ui->cfg->ratios;
		const tam_tui_pane_t sizes[3] = {
			{ 14, ratios[0] > 0 ? ratios[0] : 22, 2 },
			{ 20, ratios[1] > 0 ? ratios[1] : 50, 3 },
			{ 16, ratios[2] > 0 ? ratios[2] : 28, 1 },
		};
		tam_tui_rect_t area[3];
		if (tam_tui_split(s->tui, main_body, TAM_TUI_SIDE_BY_SIDE, sizes, 3,
		                  area) == 0 || area[1].cols > 0) {
			for (int i = 0; i < 3; i++)
				ui->open[i] = area[i].cols > 0;
			draw_left(s, area[0]);
			draw_center(s, area[1]);
			draw_right(s, area[2]);
		}
	}
	draw_status(s);
	return tam_tui_frame_end(s->tui);
}

/* ---- Event bridge --------------------------------------------------- */

void tf_screen_event(struct tf_screen *s, const tam_tui_event_t *ev)
{
	struct tf_ui *ui = s->ui;
	if (s->guide_open) {
		if (ev->type == TAM_TUI_EVENT_ACTION) {
			if (strcmp(ev->action, "cancel") == 0 ||
			    strcmp(ev->action, "guidance") == 0)
				s->guide_open = false;
			else
				(void)tam_tui_view_action(&s->guide, s->guide_count, ev->action);
		}
		return;
	}
	if (s->find_prompt_open) {
		if (ev->type == TAM_TUI_EVENT_CHANGE) {
			tf_ui_set_find(ui, ev->text ? ev->text : "");
			return;
		}
		if (ev->type == TAM_TUI_EVENT_SUBMIT) {
			s->find_prompt_open = false;
			tf_ui_set_find(ui, ev->text ? ev->text : "");
			if (tf_ui_left_count(ui, TF_SEC_MATCHES) > 0) {
				tf_ui_focus_set(ui, TF_FOCUS_MATCHES);
				tf_ui_left_hover(ui, TF_SEC_MATCHES, 0);
			}
			return;
		}
		if (ev->type == TAM_TUI_EVENT_CANCEL) {
			s->find_prompt_open = false;
			tf_ui_set_find(ui, s->find_before);
			return;
		}
	}
	if (ev->type == TAM_TUI_EVENT_ACTION) {
		if (strcmp(ev->action, "clear-find") == 0) {
			tf_ui_set_find(ui, "");
			return;
		}
		if (strcmp(ev->action, "find") == 0) {
			snprintf(s->find_before, sizeof s->find_before, "%s",
			         ui->find_query);
			const tam_tui_prompt_options_t opts = {
				.label = "Find", .submit = "Keep",
				.initial = ui->find_query
			};
			if (tam_tui_prompt(s->tui, &opts) == 0)
				s->find_prompt_open = true;
			ui->focus = TF_FOCUS_FIND;
			return;
		}
		if (strcmp(ev->action, "view-raw") == 0) {
			tf_ui_set_render(ui, false);
			return;
		}
		if (strcmp(ev->action, "view-rendered") == 0) {
			tf_ui_set_render(ui, true);
			return;
		}
		if (strcmp(ev->action, "open") == 0 &&
		    ui->focus == TF_FOCUS_FIND) {
			snprintf(s->find_before, sizeof s->find_before, "%s",
			         ui->find_query);
			const tam_tui_prompt_options_t opts = {
				.label = "Find", .submit = "Keep",
				.initial = ui->find_query
			};
			if (tam_tui_prompt(s->tui, &opts) == 0)
				s->find_prompt_open = true;
			return;
		}
		tf_ui_event(ui, ev);
		return;
	}
	if (ev->type == TAM_TUI_EVENT_HOVER || ev->type == TAM_TUI_EVENT_FOCUS) {
		for (int i = 0; i < TF_SEC_COUNT; i++) {
			if (ev->target == &ui->sec_lists[i]) {
				if (ev->index != SIZE_MAX) {
					if (ev->type == TAM_TUI_EVENT_FOCUS &&
					    tam_tui_modal(s->tui) == TAM_TUI_MODAL_MENU)
						tf_ui_left_context(ui, (enum tf_left_section)i, ev->index);
					else if (ev->type == TAM_TUI_EVENT_FOCUS)
						tf_ui_left_click(ui, (enum tf_left_section)i,
						                 ev->index);
					else
						tf_ui_left_hover(ui, (enum tf_left_section)i,
						                 ev->index);
				}
				return;
			}
		}
		if (ev->target == &ui->center_list) {
			if (ev->index != SIZE_MAX) {
				if (ev->type == TAM_TUI_EVENT_FOCUS)
					tf_ui_center_click(ui, ev->index, false);
				else
					tf_ui_center_hover(ui, ev->index);
			}
			return;
		}
		if (ev->target == &s->actions_list) {
			ui->focus = TF_FOCUS_ACTION;
			if (ev->index < ui->action_count &&
			    ui->actions[ev->index].enabled) {
				ui->action_index = ev->index;
				if (ev->type == TAM_TUI_EVENT_FOCUS)
					tf_ui_panel_action(ui, ev->index);
			}
			return;
		}
		if (ev->target == &ui->view) {
			ui->focus = TF_FOCUS_CENTER;
			return;
		}
		return;
	}
	tf_ui_event(ui, ev);
}

/* ---- Theme & face --------------------------------------------------- */

static void apply_theme(struct tf_screen *s)
{
	struct tf_ui *ui = s->ui;
	static const tam_tui_style_t header[3] = {
		{ 250, 236, TAM_TUI_BOLD },
		{ 7, 0, TAM_TUI_BOLD | TAM_TUI_UNDERLINE },
		{ -1, -1, TAM_TUI_UNDERLINE },
	};
	static const tam_tui_style_t header_sort[3] = {
		{ 16, 75, TAM_TUI_BOLD },
		{ 0, 6, TAM_TUI_BOLD },
		{ -1, -1, TAM_TUI_BOLD | TAM_TUI_REVERSE },
	};
	static const tam_tui_style_t sort_col[3] = {
		{ 153, 235, 0 },
		{ 6, -1, 0 },
		{ -1, -1, TAM_TUI_BOLD },
	};
	static const tam_tui_style_t dir_style[3] = {
		{ 75, -1, TAM_TUI_BOLD },
		{ 4, -1, TAM_TUI_BOLD },
		{ -1, -1, TAM_TUI_BOLD },
	};
	for (tam_tui_colors_t set = TAM_TUI_COLORS_256;
	     set <= TAM_TUI_COLORS_NONE; set++) {
		int idx = (int)set - (int)TAM_TUI_COLORS_256;
		(void)tam_tui_style(s->tui, set, TF_ROLE_HEADER, header[idx]);
		(void)tam_tui_style(s->tui, set, TF_ROLE_HEADER_SORT, header_sort[idx]);
		(void)tam_tui_style(s->tui, set, TF_ROLE_SORT_COL, sort_col[idx]);
		(void)tam_tui_style(s->tui, set, TF_ROLE_DIR, dir_style[idx]);
	}
	tam_tui_style_t style = { -1, -1, 0 };
	switch (ui->cfg->highlight) {
	case TF_HIGHLIGHT_REVERSE:
		return;
	case TF_HIGHLIGHT_UNDERLINE:
		style.attrs = TAM_TUI_UNDERLINE;
		break;
	case TF_HIGHLIGHT_BOLD:
		style.attrs = TAM_TUI_BOLD;
		break;
	case TF_HIGHLIGHT_NONE:
		break;
	}
	for (tam_tui_colors_t set = TAM_TUI_COLORS_256;
	     set <= TAM_TUI_COLORS_NONE; set++)
		(void)tam_tui_style(s->tui, set, TAM_TUI_ROLE_CURRENT, style);
}

static int face_prompt(void *data, const char *label, const char *submit,
                       const char *initial)
{
	struct tf_screen *s = data;
	const tam_tui_prompt_options_t options = {
		.label = label, .submit = submit, .initial = initial
	};
	return tam_tui_prompt(s->tui, &options);
}

static int face_confirm(void *data, const char *question)
{
	struct tf_screen *s = data;
	return tam_tui_confirm(s->tui, question, false);
}

static void face_help(void *data)
{
	struct tf_screen *s = data;
	s->guide_open = true;
	s->guide = (tam_tui_view_t){0};
}

static void face_menu(void *data, bool all)
{
	struct tf_screen *s = data;
	if (!all)
		tam_tui_menu_title(s->tui, tf_base_name(s->ui->selected_path));
	(void)tam_tui_menu(s->tui, all);
}

static bool face_menu_open(void *data)
{
	struct tf_screen *s = data;
	return tam_tui_modal(s->tui) == TAM_TUI_MODAL_MENU;
}

static void face_redraw(void *data)
{
	struct tf_screen *s = data;
	tam_tui_rect_t screen = tam_tui_screen(s->tui);
	(void)tam_tui_resize(s->tui, screen.rows, screen.cols);
}

static bool face_open(void *data, const char *path, char *why, size_t cap)
{
	struct tf_screen *s = data;
	return tf_open_here(s->tui, path, why, cap);
}

void tf_screen_open(struct tf_screen *s, struct tf_ui *ui, tam_tui_t *tui,
                    const tam_tui_actions_t *actions)
{
	*s = (struct tf_screen){ .ui = ui, .tui = tui, .actions = actions };
	tam_render_buf_init(&s->rendered);
	ui->face = (struct tf_face){
		.prompt = face_prompt, .confirm = face_confirm,
		.help = face_help, .menu = face_menu,
		.menu_open = face_menu_open, .redraw = face_redraw,
		.open = face_open, .data = s
	};
	apply_theme(s);
	tam_tui_use(tui, actions, TF_VIEW);
	(void)tam_tui_hover(tui, true);
}

void tf_screen_close(struct tf_screen *s)
{
	free_rendered(s);
}

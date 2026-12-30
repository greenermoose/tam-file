/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "screen.h"
#include "opener.h"
#include "words.h"

#include <stdio.h>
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

static int entry_role(const struct tf_browser_entry *entry)
{
	switch (entry->kind) {
	case TF_ENTRY_DIRECTORY:
		return TF_ROLE_DIR;
	case TF_ENTRY_SYMLINK:
		return entry->broken_link ? TAM_TUI_ROLE_ERROR :
		                            TAM_TUI_ROLE_DIM;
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

static size_t pane_count(void *ctx)
{
	const struct tf_pane *pane = ctx;
	return pane->ui->browsers[pane->column].visible_count;
}

static void pane_row(void *ctx, size_t index, tam_tui_row_t *out)
{
	struct tf_pane *pane = ctx;
	const struct tf_ui *ui = pane->ui;
	const struct tf_browser *browser = &ui->browsers[pane->column];
	const struct tf_browser_entry *entry = tf_browser_get(browser, index);
	if (!entry)
		return;
	const char *sign = entry->up ? "" :
	                   entry->kind == TF_ENTRY_DIRECTORY ? "/" :
	                   entry->kind == TF_ENTRY_SYMLINK ? "@" : "";
	/* A leading "/" says that there is no folder above this list. */
	const char *top = !entry->up && tf_is_top(browser->path) ? "/" : "";
	snprintf(pane->cell, sizeof pane->cell, "%s%s%s", top, entry->name,
	         sign);
	out->cells[0] = pane->cell;
	if (pane->column == TF_CENTER) {
		tf_words_size(entry, pane->size, sizeof pane->size);
		tf_words_date(ui, entry->btime, entry->has_btime, pane->show_time,
		            pane->created, sizeof pane->created);
		tf_words_date(ui, entry->mtime, entry->mtime != 0, pane->show_time,
		            pane->updated, sizeof pane->updated);
		out->cells[1] = pane->size;
		out->cells[2] = pane->created;
		out->cells[3] = pane->updated;
		out->role = entry_role(entry);
	}
	if (tf_ui_is_shown(ui, pane->column, entry)) {
		out->role = TAM_TUI_ROLE_ACCENT;
		out->marked = ui->locked[pane->column];
	}
}

static void header_label(const struct tf_ui *ui, const char *base,
                         bool active, bool desc, char *out, size_t cap)
{
	if (active)
		snprintf(out, cap, "%s %s", base, tf_words_arrow(ui, desc));
	else
		snprintf(out, cap, "%s", base);
}

static void draw_list(struct tf_screen *s, int column, tam_tui_rect_t area)
{
	struct tf_ui *ui = s->ui;
	const struct tf_browser *browser = &ui->browsers[column];
	if (area.cols <= 0 || area.rows <= 0)
		return;
	/* The way up stays in view however long the list is. */
	ui->lists[column].fixed = tf_browser_up_rows(browser);
	s->panes[column].ui = ui;
	s->panes[column].column = column;

	if (column == TF_CENTER) {
		char hdr[4][24];
		bool s_name = browser->sort_mode == TF_SORT_NAME ||
		              browser->sort_mode == TF_SORT_NATURAL;
		bool s_size = browser->sort_mode == TF_SORT_SIZE;
		bool s_created = browser->sort_mode == TF_SORT_CREATED;
		bool s_updated = browser->sort_mode == TF_SORT_MTIME;
		bool with_time = area.cols >= 76;
		s->panes[column].show_time = with_time;
		int date_min = with_time ? 18 : 12;
		int size_min = with_time ? 11 : 10;
		header_label(ui, "Name", s_name, browser->sort_desc,
		             hdr[0], sizeof hdr[0]);
		header_label(ui, "Size", s_size, browser->sort_desc,
		             hdr[1], sizeof hdr[1]);
		header_label(ui, "Created", s_created, browser->sort_desc,
		             hdr[2], sizeof hdr[2]);
		header_label(ui, "Updated", s_updated, browser->sort_desc,
		             hdr[3], sizeof hdr[3]);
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
			pane_count, pane_row, &s->panes[column], cols, 4
		};
		tam_tui_list_draw(s->tui, area, &ui->lists[column], &model,
		                  ui->active == column);
		if (browser->complete && browser->count == 0 && area.rows > 1) {
			tam_tui_put(s->tui, area, 1, 2, browser->failed ?
			            browser->error : browser->skipped_hidden ?
			            "Only hidden files" : "Empty folder",
			            TAM_TUI_NUL, browser->failed ?
			            TAM_TUI_ROLE_ERROR : TAM_TUI_ROLE_DIM);
		}
		return;
	}

	const tam_tui_list_model_t model = {
		pane_count, pane_row, &s->panes[column], NULL, 0
	};
	tam_tui_list_draw(s->tui, area, &ui->lists[column], &model,
	                  ui->active == column);
}

static size_t text_count(void *ctx)
{
	return tf_preview_count(ctx);
}

static void text_line(void *ctx, size_t index, tam_tui_line_t *out)
{
	out->text = tf_preview_line(ctx, index, &out->len);
}

/* Text over as many rows as it needs. Returns the next free row. */
static int put_wrapped(struct tf_screen *s, tam_tui_rect_t area, int row,
                       const char *text, int role)
{
	size_t len = strlen(text);
	/* No character takes more columns than bytes. */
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

/* The details stay at the top; the text scrolls below them. */
static void draw_preview(struct tf_screen *s, tam_tui_rect_t area)
{
	struct tf_ui *ui = s->ui;
	struct tf_preview *p = &ui->preview;
	if (area.cols <= 0 || area.rows <= 0 || !*p->path)
		return;
	bool active = ui->active == TF_RIGHT;
	int row = 0;
	tam_tui_rect_t line = { area.row, area.col, 1, area.cols };
	if (active)
		tam_tui_fill(s->tui, line, TAM_TUI_ROLE_CURRENT);
	tam_tui_put(s->tui, area, row++, 1, p->name, TAM_TUI_NUL,
	            active ? TAM_TUI_ROLE_CURRENT : TAM_TUI_ROLE_TITLE);
	if (*p->about)
		tam_tui_put(s->tui, area, row++, 1, p->about, TAM_TUI_NUL,
		            TAM_TUI_ROLE_DIM);
	if (*p->access)
		tam_tui_put(s->tui, area, row++, 1, p->access, TAM_TUI_NUL,
		            TAM_TUI_ROLE_DIM);
	row++;
	char from[PATH_MAX + 32], when[128];
	if (tf_words_compost(ui, from, sizeof from, when, sizeof when)) {
		row = put_wrapped(s, area, row, from, TAM_TUI_ROLE_ACCENT);
		row = put_wrapped(s, area, row, when, TAM_TUI_ROLE_DIM) + 1;
	}
	if (*p->note) {
		row = put_wrapped(s, area, row, p->note, p->error ?
		                  TAM_TUI_ROLE_ERROR : TAM_TUI_ROLE_TEXT);
		row = put_wrapped(s, area, row, p->place,
		                  TAM_TUI_ROLE_TEXT) + 1;
	}
	/* Drawn even without text, so that the pointer can be over it. */
	const tam_tui_rect_t text = { area.row + row, area.col + 1,
	                              area.rows - row, area.cols - 1 };
	const tam_tui_view_model_t model = { text_count, text_line, p };
	tam_tui_view_draw(s->tui, text, &ui->view, &model);
}

static void draw_columns(struct tf_screen *s)
{
	struct tf_ui *ui = s->ui;
	const int *ratios = ui->cfg->ratios;
	/* The right column closes first, then the left. */
	const tam_tui_pane_t sizes[3] = {
		{ 12, ratios[0], 2 },
		{ 20, ratios[1], 3 },
		{ 16, ratios[2], 1 },
	};
	tam_tui_rect_t body = tam_tui_body(s->tui), area[3];
	if (tam_tui_split(s->tui, body, TAM_TUI_SIDE_BY_SIDE, sizes, 3,
	                  area) < 0)
		return;
	if (ui->cfg->borders == TF_BORDERS_ASCII) {
		/* Draw over the lines only: names keep their characters. */
		bool first = true;
		for (int i = 0; i < 3; i++) {
			if (area[i].cols <= 0)
				continue;
			if (!first)
				for (int y = 0; y < body.rows; y++)
					tam_tui_put(s->tui, body, y,
					            area[i].col - 1 - body.col, "|",
					            1, TAM_TUI_ROLE_BORDER);
			first = false;
		}
	}
	for (int i = 0; i < 3; i++)
		ui->open[i] = area[i].cols > 0;
	if (!ui->open[ui->active])
		ui->active = TF_CENTER;
	draw_list(s, TF_LEFT, area[TF_LEFT]);
	draw_list(s, TF_CENTER, area[TF_CENTER]);
	draw_preview(s, area[TF_RIGHT]);
}

/* A button at the right end of the bottom row. */
static void corner_button(struct tf_screen *s, const tam_tui_button_t *button,
                          int width)
{
	tam_tui_rect_t screen = tam_tui_screen(s->tui);
	tam_tui_rect_t corner = { screen.rows - 1, screen.cols - width,
	                          1, width };
	if (corner.col > 0)
		(void)tam_tui_buttons(s->tui, corner, 0, button, 1, SIZE_MAX);
}

static void draw_status(struct tf_screen *s)
{
	struct tf_ui *ui = s->ui;
	if (ui->error) {
		const tam_tui_status_t status = {
			.left = ui->message, .left_role = TAM_TUI_ROLE_ERROR
		};
		tam_tui_status(s->tui, &status);
		static const tam_tui_button_t close = { "Close", "cancel" };
		corner_button(s, &close, 10);
		return;
	}
	if (ui->job.pid > 0) {
		char text[NAME_MAX + 64];
		tf_words_job(ui, text, sizeof text);
		const tam_tui_status_t running = {
			.left = *ui->message ? ui->message : text
		};
		tam_tui_status(s->tui, &running);
		static const tam_tui_button_t stop = { "Stop", "stop-job" };
		corner_button(s, &stop, 9);
		return;
	}
	char state[256];
	tf_words_state(ui, state, sizeof state);
	const tam_tui_status_t status = {
		.left = *ui->message ? ui->message : state,
		.hints = tam_tui_hints(s->tui),
		.version = TAM_FILE_VERSION,
		.name = "tam-file",
	};
	tam_tui_status(s->tui, &status);
}

static void name_menu(struct tf_screen *s)
{
	struct tf_ui *ui = s->ui;
	const struct tf_browser_entry *entry = tf_ui_chosen(ui,
		ui->active == TF_LEFT ? TF_LEFT : TF_CENTER);
	tam_tui_menu_title(s->tui, entry ? entry->name : NULL);
}

int tf_screen_draw(struct tf_screen *s)
{
	struct tf_ui *ui = s->ui;
	name_menu(s);
	tam_tui_frame_begin(s->tui);
	(void)tam_tui_title(s->tui, "tam-file", ui->folder);
	draw_columns(s);
	if (ui->prompt == TF_PROMPT_FIND) {
		const struct tf_browser *browser = &ui->browsers[ui->active];
		size_t up = tf_browser_up_rows(browser);
		size_t count = browser->visible_count - up;
		char note[64];
		if (count)
			snprintf(note, sizeof note, "%zu of %zu",
			         ui->lists[ui->active].current + 1 - up, count);
		else
			snprintf(note, sizeof note, "no match");
		tam_tui_prompt_note(s->tui, note);
	}
	draw_status(s);
	return tam_tui_frame_end(s->tui);
}

/* Highlight and borders from theme.ini; "reverse" is the library's own. */
static void apply_theme(struct tf_screen *s)
{
	struct tf_ui *ui = s->ui;
	/* Table header, active sort column, and directory roles. */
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
		(void)tam_tui_style(s->tui, set, TF_ROLE_HEADER_SORT,
		                    header_sort[idx]);
		(void)tam_tui_style(s->tui, set, TF_ROLE_SORT_COL,
		                    sort_col[idx]);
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

/* ---- What the core asks for ------------------------------------------ */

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
	(void)tam_tui_help(s->tui);
}

static void face_menu(void *data, bool all)
{
	struct tf_screen *s = data;
	if (!all)
		name_menu(s);
	(void)tam_tui_menu(s->tui, all);
}

static bool face_menu_open(void *data)
{
	struct tf_screen *s = data;
	return tam_tui_modal(s->tui) == TAM_TUI_MODAL_MENU;
}

static void face_redraw(void *data)
{
	/* A resize, even to the same size, writes every cell again. */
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
	*s = (struct tf_screen){ .ui = ui, .tui = tui };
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

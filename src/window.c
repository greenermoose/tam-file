/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "window.h"
#include "opener.h"
#include "words.h"

#include <atom/keys.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam_render.h>
#include <tam_time.h>
#include <tam_ui.h>
#include <unistd.h>

#define APP_ID "org.tamlinux.File"
#define WIDTH 1280
#define HEIGHT 780
#define RIGHT_FROM 720
#define LEFT_FROM 440
#define WORK_MS 8
#define LOOK_MS 1000
#define COMMANDS_MAX 64

enum way { BY_KEY, BY_POINTER };

static void update(struct tf_window *w, enum way way);

static void clean(char *out, size_t cap, const char *text)
{
	tam_render_label(out, cap, NAME_MAX, text ? text : "");
}

static void restyle(atom_widget *widget, bool *is, bool on, const char *style)
{
	if (*is != on)
		atom_style(widget, on ? style : "");
	*is = on;
}

static void set_visible(atom_widget *widget, bool on)
{
	if (atom_visible_get(widget) != on)
		atom_visible_set(widget, on);
}

static void set_disabled(atom_widget *widget, bool off)
{
	if (atom_disabled_get(widget) != off)
		atom_disabled_set(widget, off);
}

static enum atom_rows_ink entry_ink(enum tf_entry_kind kind, bool broken)
{
	switch (kind) {
	case TF_ENTRY_DIRECTORY:
		return ATOM_ROWS_STRONG;
	case TF_ENTRY_SYMLINK:
		return broken ? ATOM_ROWS_ALERT : ATOM_ROWS_MUTED;
	case TF_ENTRY_FILE:
		return ATOM_ROWS_NORMAL;
	default:
		return ATOM_ROWS_MUTED;
	}
}

/* ---- Row models: unified Left (Matches/Explorer/History) & Center --- */

static size_t left_total_rows(struct tf_ui *ui)
{
	size_t total = 0;
	for (int s = 0; s < TF_SEC_COUNT; s++) {
		total++; /* section header row */
		if (ui->sec_open[s])
			total += tf_ui_left_count(ui, (enum tf_left_section)s);
	}
	return total;
}

static bool left_map(struct tf_ui *ui, size_t flat, int *out_sec, size_t *out_idx)
{
	size_t pos = 0;
	for (int s = 0; s < TF_SEC_COUNT; s++) {
		if (flat == pos) {
			*out_sec = s;
			*out_idx = SIZE_MAX; /* section header */
			return true;
		}
		pos++;
		if (!ui->sec_open[s])
			continue;
		size_t n = tf_ui_left_count(ui, (enum tf_left_section)s);
		if (flat < pos + n) {
			*out_sec = s;
			*out_idx = flat - pos;
			return true;
		}
		pos += n;
	}
	return false;
}

static size_t left_row_for(struct tf_ui *ui, int sec, size_t idx)
{
	size_t pos = 0;
	for (int s = 0; s < TF_SEC_COUNT; s++) {
		if (s == sec && idx == SIZE_MAX)
			return pos;
		pos++;
		if (!ui->sec_open[s])
			continue;
		size_t n = tf_ui_left_count(ui, (enum tf_left_section)s);
		if (s == sec && idx < n)
			return pos + idx;
		pos += n;
	}
	return ATOM_ROWS_NONE;
}

static void left_metrics(struct tf_window *w, struct atom_font **out_f,
                         struct atom_font **out_b, int *out_pad)
{
	const struct atom_theme *t = atom_theme_get();
	int fsz = atom_theme_metric(t, "rows", NULL, NULL, "font");
	struct atom_font *f = atom_widget_font(w->left_list, ATOM_FONT_SANS, fsz);
	struct atom_font *b = atom_widget_font(w->left_list, ATOM_FONT_SANS_BOLD, fsz);
	int pad = atom_widget_px(w->left_list,
	                         atom_theme_metric(t, "rows", NULL, NULL, "pad-x"));
	if (out_f) *out_f = f;
	if (out_b) *out_b = b ? b : f;
	if (out_pad) *out_pad = pad;
}

static int left_row_height(void)
{
	const struct atom_theme *t = atom_theme_get();
	int font = atom_theme_metric(t, "rows", NULL, NULL, "font");
	int pad = atom_theme_metric(t, "rows", NULL, NULL, "pad-y");
	return font * 3 / 2 + 2 * pad;
}

static int left_row_y(atom_widget *canvas, size_t row)
{
	return atom_widget_px(canvas, (int)row * left_row_height());
}

static size_t left_index(atom_widget *canvas, int y)
{
	int scale = atom_widget_px(canvas, 120);
	size_t index = (size_t)((int64_t)y * 120 / (scale * left_row_height()));
	if (index > 0 && left_row_y(canvas, index) > y)
		index--;
	if (left_row_y(canvas, index + 1) <= y)
		index++;
	return index;
}

static void restore_left(void *data)
{
	struct tf_window *w = data;
	if (!w->over && atom_focused(w->left_list))
		atom_scroller_region_show(w->left_scroll, 0, w->left_restore_y,
		                          1, w->left_restore_h);
}

static void left_draw(atom_widget *canvas, struct atom_surface *s,
                      struct atom_rect area, void *data)
{
	static const char *const titles[TF_SEC_COUNT] = {
		"Matches", "Explorer", "History"
	};
	static const char *const inks[] = {
		"fg", "muted", "accent", "strong", "alert"
	};
	struct tf_window *w = data;
	struct tf_ui *ui = w->ui;
	const struct atom_theme *t = atom_theme_get();
	struct atom_font *f = NULL, *b = NULL;
	int pad = 0;
	left_metrics(w, &f, &b, &pad);
	if (w->left_restore) {
		w->left_restore = false;
		atom_loop_defer(atom_main_loop(), restore_left, w);
	}

	atom_color bg = atom_theme_color(t, "rows", NULL, NULL, "bg");
	atom_color hdr_bg = atom_theme_color(t, "rows", NULL, NULL, "title-bg");
	atom_color sel_bg = atom_theme_color(t, "rows", NULL, NULL,
	                                     w->left_active ? "selected" : "current");
	atom_color mark_col = atom_theme_color(t, "rows", NULL, NULL, "mark");
	atom_color white_hdr = ATOM_RGB(255, 255, 255);
	atom_draw_fill(s, area, bg);

	int content_w = area.w;
	int mark_w = atom_widget_px(canvas, 3);
	size_t first = left_index(canvas, s->clip.y - area.y);
	size_t end = left_index(canvas, s->clip.y + s->clip.h - 1 - area.y);
	for (size_t flat = first; flat <= end; flat++) {
		if (flat >= w->left_total)
			break;
		int sec = 0;
		size_t index = 0;
		if (!left_map(ui, flat, &sec, &index))
			break;
		int y = left_row_y(canvas, flat);
		int rh = left_row_y(canvas, flat + 1) - y;
		struct atom_rect r = { area.x, area.y + y, area.w, rh };
		if (index == SIZE_MAX) {
			/* Section header: subtle band + bold white text */
			atom_draw_fill(s, r, flat == w->left_cur ? sel_bg : hdr_bg);
			char text[96];
			const char *tog = tf_words_toggle(ui, ui->sec_open[sec]);
			if (sec == TF_SEC_EXPLORER)
				snprintf(text, sizeof text, "%s %s", tog, titles[sec]);
			else
				snprintf(text, sizeof text, "%s %s (%zu)", tog, titles[sec],
				         tf_ui_left_count(ui, (enum tf_left_section)sec));
			if (b) {
				int room = content_w - 2 * pad;
				if (room > 0)
					atom_text_draw_fit(s, b, r.x + pad,
					                   r.y + (rh - b->line_h) / 2 + b->ascent,
					                   text, strlen(text), room, white_hdr);
			}
			continue;
		}
		const char *path = NULL, *label = NULL;
		enum tf_entry_kind kind = TF_ENTRY_OTHER;
		bool broken = false;
		if (!tf_ui_left_info(ui, (enum tf_left_section)sec, index,
		                     &path, &label, &kind, &broken))
			continue;
		bool is_sel = strcmp(path, ui->selected_path) == 0 &&
		              (int)ui->selected_section == sec;
		if (flat == w->left_cur)
			atom_draw_fill(s, r, sel_bg);
		if (is_sel)
			atom_draw_fill(s, (struct atom_rect){ r.x, r.y, mark_w, rh },
			               mark_col);

		char safe[NAME_MAX * 4], text[NAME_MAX * 4 + 128];
		clean(safe, sizeof safe, label);
		if (sec == TF_SEC_EXPLORER) {
			struct tf_tree_node *n = tf_tree_at(&ui->tree, index);
			int depth = n ? n->depth : 0;
			if (depth > 24)
				depth = 24;
			char indent[64];
			memset(indent, ' ', (size_t)depth * 2);
			indent[depth * 2] = '\0';
			const char *tog = (n && n->kind == TF_ENTRY_DIRECTORY) ?
				tf_words_toggle(ui, n->expanded) : " ";
			const char *slash = (n && n->kind == TF_ENTRY_DIRECTORY &&
			                     !tf_is_top(n->path)) ? "/" : "";
			snprintf(text, sizeof text, "  %s%s %s%s%s", indent, tog,
			         is_sel && ui->explorer_locked ? "[Locked] " : "", safe, slash);
		} else if (sec == TF_SEC_MATCHES) {
			const char *slash = (kind == TF_ENTRY_DIRECTORY &&
			                     !tf_is_top(path)) ? "/" : "";
			snprintf(text, sizeof text, "  %s%s", safe, slash);
		} else {
			char parent[PATH_MAX];
			tf_parent_of(path, parent);
			const char *slash = (kind == TF_ENTRY_DIRECTORY &&
			                     !tf_is_top(path)) ? "/" : "";
			snprintf(text, sizeof text, "  %s%s  (%s)", safe, slash,
			         tf_base_name(parent));
		}
		enum atom_rows_ink ink = is_sel ? ATOM_ROWS_ACCENT :
		                                  entry_ink(kind, broken);
		atom_color fg = atom_theme_color(t, "rows", NULL, NULL,
		                                 inks[ink <= ATOM_ROWS_ALERT ? ink : 0]);
		if (f) {
			int room = content_w - 2 * pad;
			if (room > 0)
				atom_text_draw_fit(s, f, r.x + pad,
				                   r.y + (rh - f->line_h) / 2 + f->ascent,
				                   text, strlen(text), room, fg);
		}
	}

}

static size_t left_row_at(struct tf_window *w, int local_y)
{
	if (local_y < 0)
		return ATOM_ROWS_NONE;
	size_t flat = left_index(w->left_list, local_y);
	return flat < w->left_total ? flat : ATOM_ROWS_NONE;
}

static bool left_on_chevron(struct tf_window *w, size_t flat, int local_x,
                            size_t *out_idx)
{
	int sec = 0;
	size_t idx = 0;
	if (!left_map(w->ui, flat, &sec, &idx) || sec != TF_SEC_EXPLORER ||
	    idx == SIZE_MAX)
		return false;
	struct tf_tree_node *n = tf_tree_at(&w->ui->tree, idx);
	if (!n || n->kind != TF_ENTRY_DIRECTORY)
		return false;
	struct atom_font *f = NULL;
	int pad = 0;
	left_metrics(w, &f, NULL, &pad);
	int depth = n->depth > 24 ? 24 : n->depth;
	char prefix[64];
	memset(prefix, ' ', (size_t)depth * 2 + 2);
	prefix[depth * 2 + 2] = '\0';
	int indent_px = f ? atom_text_width(f, prefix, strlen(prefix)) :
		atom_widget_px(w->left_list, (depth + 1) * 8);
	const char *tog = tf_words_toggle(w->ui, n->expanded);
	char tbuf[16];
	snprintf(tbuf, sizeof tbuf, "%s ", tog);
	int tog_px = f ? atom_text_width(f, tbuf, strlen(tbuf)) +
		atom_widget_px(w->left_list, 6) : atom_widget_px(w->left_list, 18);
	int start_x = pad + indent_px - atom_widget_px(w->left_list, 4);
	int end_x = pad + indent_px + tog_px;
	if (local_x >= start_x && local_x <= end_x) {
		*out_idx = idx;
		return true;
	}
	return false;
}

static void open_commands(struct tf_window *w, bool all);

static void open_wanted(void *data)
{
	struct tf_window *w = data;
	if (!w->menu_wanted || w->over)
		return;
	w->menu_wanted = false;
	open_commands(w, false);
	update(w, BY_POINTER);
}

static bool left_input(atom_widget *canvas, const struct atom_canvas_input *in,
                       void *data)
{
	(void)canvas;
	struct tf_window *w = data;
	struct tf_ui *ui = w->ui;
	if (w->over)
		return true;
	if (in->type == ATOM_CANVAS_MOTION) {
		if (!in->inside || atom_find_bar_is_open(w->bar))
			return false;
		size_t flat = left_row_at(w, in->y);
		if (flat == ATOM_ROWS_NONE)
			return false;
		int sec = 0;
		size_t idx = 0;
		if (left_map(ui, flat, &sec, &idx) && idx != SIZE_MAX) {
			tf_ui_left_hover(ui, (enum tf_left_section)sec, idx);
			update(w, BY_POINTER);
		}
		return true;
	}
	if (in->type == ATOM_CANVAS_PRESS) {
		if (atom_find_bar_is_open(w->bar)) {
			atom_find_bar_close(w->bar);
			tf_window_answer(w, NULL);
		}
		size_t flat = left_row_at(w, in->y);
		if (flat == ATOM_ROWS_NONE)
			return false;
		int sec = 0;
		size_t idx = 0;
		if (!left_map(ui, flat, &sec, &idx))
			return false;
		if (in->button == ATOM_POINTER_RIGHT) {
			if (idx != SIZE_MAX) {
				tf_ui_left_context(ui, (enum tf_left_section)sec, idx);
				w->menu_wanted = true;
				atom_loop_defer(atom_main_loop(), open_wanted, w);
				update(w, BY_POINTER);
			}
			return true;
		}
		if (in->button == ATOM_POINTER_LEFT) {
			size_t tidx = 0;
			if (idx == SIZE_MAX) {
				tf_ui_section_toggle(ui, (enum tf_left_section)sec);
				tf_ui_focus_set(ui, (enum tf_focus)(TF_FOCUS_MATCHES + sec));
			} else if (left_on_chevron(w, flat, in->x, &tidx)) {
				tf_ui_explorer_toggle(ui, tidx);
			} else {
				tf_ui_left_click(ui, (enum tf_left_section)sec, idx);
			}
			update(w, BY_POINTER);
			return true;
		}
	}
	if (in->type == ATOM_CANVAS_KEY) {
		tam_key_event_t ev = { .type = TAM_KEY_NONE, .mods = 0 };
		if (in->mods & ATOM_MOD_CTRL)  ev.mods |= TAM_MOD_CTRL;
		if (in->mods & ATOM_MOD_ALT)   ev.mods |= TAM_MOD_ALT;
		if (in->mods & ATOM_MOD_SHIFT) ev.mods |= TAM_MOD_SHIFT;
		switch (in->key) {
		case ATOM_KEY_UP:       ev.type = TAM_KEY_UP; break;
		case ATOM_KEY_DOWN:     ev.type = TAM_KEY_DOWN; break;
		case ATOM_KEY_LEFT:     ev.type = TAM_KEY_LEFT; break;
		case ATOM_KEY_RIGHT:    ev.type = TAM_KEY_RIGHT; break;
		case ATOM_KEY_HOME:     ev.type = TAM_KEY_HOME; break;
		case ATOM_KEY_END:      ev.type = TAM_KEY_END; break;
		case ATOM_KEY_PAGEUP:   ev.type = TAM_KEY_PAGE_UP; break;
		case ATOM_KEY_PAGEDOWN: ev.type = TAM_KEY_PAGE_DOWN; break;
		case ATOM_KEY_ENTER:
		case ATOM_KEY_KPENTER:  ev.type = TAM_KEY_ENTER; break;
		case ATOM_KEY_DELETE:   ev.type = TAM_KEY_DELETE; break;
		case ATOM_KEY_F2:       ev.type = TAM_KEY_F2; break;
		case ATOM_KEY_ESC:      ev.type = TAM_KEY_ESC; break;
		default:
			if (in->cp >= 32 && in->cp < 0x110000) {
				ev.type = TAM_KEY_CHAR;
				ev.codepoint = in->cp;
			} else if (ev.mods & (TAM_MOD_CTRL | TAM_MOD_ALT)) {
				char c = 0;
				switch (in->key) {
				case ATOM_KEY_C: c = 'c'; break;
				case ATOM_KEY_E: c = 'e'; break;
				case ATOM_KEY_F: c = 'f'; break;
				case ATOM_KEY_G: c = 'g'; break;
				case ATOM_KEY_L: c = 'l'; break;
				case ATOM_KEY_N: c = 'n'; break;
				case ATOM_KEY_O: c = 'o'; break;
				case ATOM_KEY_P: c = 'p'; break;
				case ATOM_KEY_Q: c = 'q'; break;
				case ATOM_KEY_R: c = 'r'; break;
				case ATOM_KEY_U: c = 'u'; break;
				case ATOM_KEY_V: c = 'v'; break;
				case ATOM_KEY_X: c = 'x'; break;
				case ATOM_KEY_Z: c = 'z'; break;
				default: break;
				}
				if (c) {
					ev.type = TAM_KEY_CHAR;
					ev.codepoint = (uint32_t)c;
				}
			}
			break;
		}
		if (ev.type != TAM_KEY_NONE)
			return tf_window_key(w, &ev);
	}
	return false;
}

static size_t center_count(void *data)
{
	struct tf_win_rows *r = data;
	return r->window->ui->center.visible_count;
}

static void center_fill(void *data, size_t index, struct atom_rows_row *out)
{
	struct tf_win_rows *r = data;
	const struct tf_ui *ui = r->window->ui;
	const struct tf_browser_entry *entry =
		tf_browser_get(&ui->center, index);
	if (!entry)
		return;
	const char *sign = entry->kind == TF_ENTRY_DIRECTORY ? "/" :
	                   entry->kind == TF_ENTRY_SYMLINK ? "@" : "";
	char safe[NAME_MAX * 4];
	clean(safe, sizeof safe, entry->name);
	snprintf(r->name, sizeof r->name, "%s%s", safe, sign);
	tf_words_size(entry, r->size, sizeof r->size);
	tf_words_date(ui, entry->btime, entry->has_btime, true,
	              r->created, sizeof r->created);
	tf_words_date(ui, entry->mtime, entry->mtime != 0, true,
	              r->updated, sizeof r->updated);
	out->cells[0] = r->name;
	out->cells[1] = r->size;
	out->cells[2] = r->created;
	out->cells[3] = r->updated;
	out->ink = entry_ink(entry->kind, entry->broken_link);
}

static void row_hover(void *data, size_t row)
{
	struct tf_win_rows *r = data;
	struct tf_window *w = r->window;
	if (w->over || atom_find_bar_is_open(w->bar))
		return;
	tf_ui_center_hover(w->ui, row);
	update(w, BY_POINTER);
}

static void row_press(void *data, size_t row, bool again)
{
	struct tf_win_rows *r = data;
	struct tf_window *w = r->window;
	struct tf_ui *ui = w->ui;
	if (w->over)
		return;
	if (atom_find_bar_is_open(w->bar)) {
		atom_find_bar_close(w->bar);
		tf_window_answer(w, NULL);
	}
	const struct tf_browser_entry *entry = tf_browser_get(&ui->center, row);
	if (!entry) {
		ui->focus = TF_FOCUS_CENTER;
		update(w, BY_POINTER);
		return;
	}
	char full[PATH_MAX];
	int n = snprintf(full, sizeof full, "%s%s%s", ui->selected_dir,
	                 tf_is_top(ui->selected_dir) ? "" : "/", entry->name);
	bool is_double = again && n >= 0 && n < (int)sizeof full &&
	                 strcmp(full, w->pressed) == 0;
	snprintf(w->pressed, sizeof w->pressed, "%s",
	         (n >= 0 && n < (int)sizeof full) ? full : "");
	tf_ui_center_click(ui, row, is_double);
	update(w, BY_POINTER);
}

static void center_title(void *data, int col)
{
	static const char *const sorts[] = {
		"sort-name", "sort-size", "sort-created", "sort-updated"
	};
	struct tf_win_rows *r = data;
	if (r->window->over || r->kind != 3 || col < 0 || col >= 4)
		return;
	tf_window_action(r->window, sorts[col]);
}

static bool row_key(void *data, const tam_key_event_t *key)
{
	return tf_window_key(((struct tf_win_rows *)data)->window, key);
}

/* ---- Window button presses ------------------------------------------ */

static bool on_button(atom_widget *hit, int x, int y,
                      enum atom_pointer_button button, void *data)
{
	struct tf_window *w = data;
	if (hit == w->find_entry && button == ATOM_POINTER_LEFT && !w->over)
		tf_ui_focus_set(w->ui, TF_FOCUS_FIND);
	if (w->over || button != ATOM_POINTER_RIGHT)
		return false;
	if (hit == w->center_list) {
		size_t row = atom_rows_at(hit, x, y);
		if (row != ATOM_ROWS_NONE) {
			tf_ui_center_click(w->ui, row, false);
			w->menu_wanted = true;
			atom_loop_defer(atom_main_loop(), open_wanted, w);
			update(w, BY_POINTER);
			return true;
		}
	}
	return false;
}

/* ---- Rendering helpers ---------------------------------------------- */

static void free_rendered(struct tf_window *w)
{
	tam_render_buf_free(&w->rendered);
	tam_render_buf_init(&w->rendered);
	w->rendered_cols = 0;
	w->using_rendered = false;
}

static void build_rendered(struct tf_window *w, int cols)
{
	struct tf_ui *ui = w->ui;
	struct tf_preview *p = &ui->preview;
	enum tam_render_format fmt = tf_ui_preview_format(ui);
	if (cols < 20)
		cols = 20;
	tam_render_buf_clear(&w->rendered);
	if (!ui->render_mode || fmt == TAM_RENDER_FORMAT_RAW || !p->text || !p->len) {
		w->using_rendered = false;
		w->rendered_cols = 0;
		return;
	}
	switch (fmt) {
	case TAM_RENDER_FORMAT_MARKDOWN:
		tam_render_markdown_reader(&w->rendered, p->text, p->len, cols);
		break;
	case TAM_RENDER_FORMAT_HTML:
		tam_render_html_reader(&w->rendered, p->text, p->len, cols);
		break;
	case TAM_RENDER_FORMAT_MERMAID:
		tam_render_mermaid(&w->rendered, p->text, p->len, cols, false);
		break;
	default:
		break;
	}
	if (w->rendered.oom) {
		w->using_rendered = false;
		w->rendered_cols = 0;
		return;
	}
	w->using_rendered = true;
	w->rendered_cols = cols;
}

static size_t text_read(void *data, off_t at, char *buf, size_t cap)
{
	struct tf_window *w = data;
	const char *src = w->using_rendered ? w->rendered.data : w->ui->preview.text;
	size_t total = w->using_rendered ? w->rendered.len : w->ui->preview.len;
	if (!src || at < 0 || (size_t)at >= total)
		return 0;
	size_t n = total - (size_t)at;
	n = n < cap ? n : cap;
	memcpy(buf, src + at, n);
	return n;
}

static off_t text_size(void *data)
{
	struct tf_window *w = data;
	return (off_t)(w->using_rendered ? w->rendered.len : w->ui->preview.len);
}

static void on_reader_cols(void *data, int cols)
{
	struct tf_window *w = data;
	if (!w->ui->render_mode || !w->using_rendered || cols == w->rendered_cols)
		return;
	build_rendered(w, cols);
	if (w->using_rendered)
		atom_reader_tables_set(w->reader, &w->rendered.styles,
		                       &w->rendered.links, &w->rendered.blocks);
	else
		atom_reader_tables_set(w->reader, NULL, NULL, NULL);
	atom_reader_refresh(w->reader);
}

static void text_click(void *data, off_t row, ssize_t link)
{
	(void)row;
	(void)link;
	struct tf_window *w = data;
	if (w->over)
		return;
	tf_ui_focus_set(w->ui, TF_FOCUS_CENTER);
	update(w, BY_POINTER);
}

static void on_scroll(atom_widget *reader, void *data)
{
	struct tf_window *w = data;
	const struct tf_preview *p = &w->ui->preview;
	if (w->over || p->line_count == 0 || w->using_rendered)
		return;
	off_t at = atom_reader_top_get(reader);
	size_t low = 0, high = p->line_count;
	while (high - low > 1) {
		size_t mid = low + (high - low) / 2;
		if ((off_t)p->lines[mid] <= at)
			low = mid;
		else
			high = mid;
	}
	w->text_top = low;
	w->ui->view.top = low;
}

/* ---- Syncing widgets from ui ---------------------------------------- */

static void show_left_sections(struct tf_window *w, enum way way)
{
	struct tf_ui *ui = w->ui;
	unsigned mask = 0;
	bool changed = (way == BY_KEY);
	for (int s = 0; s < TF_SEC_COUNT; s++) {
		size_t n = tf_ui_left_count(ui, (enum tf_left_section)s);
		if (ui->sec_open[s])
			mask |= (1u << s);
		if (w->left_counts[s] != n) {
			w->left_counts[s] = n;
			changed = true;
		}
	}
	if (w->left_open_mask != mask || w->left_locked != ui->explorer_locked ||
	    w->left_sel_sec != (int)ui->selected_section ||
	    strcmp(w->left_sel_path, ui->selected_path) != 0) {
		w->left_open_mask = mask;
		w->left_locked = ui->explorer_locked;
		w->left_sel_sec = (int)ui->selected_section;
		snprintf(w->left_sel_path, sizeof w->left_sel_path, "%s",
		         ui->selected_path);
		changed = true;
	}
	size_t total = left_total_rows(ui);
	if (w->left_total != total) {
		w->left_total = total;
		atom_min_size(w->left_list, 120, (int)total * left_row_height());
		changed = true;
	}
	bool left_active = (ui->focus >= TF_FOCUS_MATCHES &&
	                    ui->focus <= TF_FOCUS_HISTORY);
	int sec = left_active ? (int)(ui->focus - TF_FOCUS_MATCHES) :
	                        (int)ui->selected_section;
	size_t n = tf_ui_left_count(ui, (enum tf_left_section)sec);
	size_t cur = (ui->sec_open[sec] && n > 0) ?
		left_row_for(ui, sec, ui->sec_lists[sec].current) :
		left_row_for(ui, sec, SIZE_MAX);
	if (w->left_cur != cur || w->left_active != left_active) {
		w->left_cur = cur;
		w->left_active = left_active;
		changed = true;
	}
	if (way == BY_KEY && left_active && cur != ATOM_ROWS_NONE) {
		int height = left_row_height();
		atom_scroller_region_show(w->left_scroll, 0, (int)cur * height, 1, height);
	}
	if (changed)
		atom_canvas_redraw(w->left_list);
}

static void show_center_titles(struct tf_window *w)
{
	const struct tf_browser *b = &w->ui->center;
	int way = b->sort_desc ? -1 : 1;
	const struct atom_rows_column columns[] = {
		{ "Name", "mmmmmmmmmmmm", 1, 0, false,
		  b->sort_mode == TF_SORT_NAME ||
		  b->sort_mode == TF_SORT_NATURAL ? way : 0 },
		{ "Size", "1023.9 MiB", 0, 1, true,
		  b->sort_mode == TF_SORT_SIZE ? way : 0 },
		{ "Created", "2026-12-30 20:58", 0, 3, true,
		  b->sort_mode == TF_SORT_CREATED ? way : 0 },
		{ "Updated", "2026-12-30 20:58", 0, 2, true,
		  b->sort_mode == TF_SORT_MTIME ? way : 0 },
	};
	atom_rows_columns_set(w->center_list, columns, 4);
}

static void show_center(struct tf_window *w, enum way way)
{
	struct tf_ui *ui = w->ui;
	bool is_dir = tf_ui_selected_is_dir(ui);
	set_visible(w->center_list, is_dir);
	set_visible(w->reader, !is_dir);
	set_visible(w->raw_btn, !is_dir);
	set_visible(w->render_btn, !is_dir);
	set_visible(w->center_info, is_dir);

	if (is_dir) {
		const struct tf_browser *b = &ui->center;
		char info[PATH_MAX + 64];
		clean(info, sizeof info, ui->selected_path);
		size_t used = strlen(info);
		snprintf(info + used, sizeof info - used, "  (%zu %s)",
		         b->visible_count, b->visible_count == 1 ? "item" : "items");
		if (strcmp(atom_label_text_get(w->center_info), info) != 0)
			atom_label_text_set(w->center_info, info);

		bool moved = strcmp(w->center_rows.path, b->path ? b->path : "") != 0;
		if (way == BY_KEY || moved ||
		    w->center_rows.count != b->visible_count ||
		    w->center_rows.complete != b->complete ||
		    w->center_rows.sort_mode != (int)b->sort_mode ||
		    w->center_rows.sorted_desc != b->sort_desc) {
			snprintf(w->center_rows.path, sizeof w->center_rows.path,
			         "%s", b->path ? b->path : "");
			w->center_rows.count = b->visible_count;
			w->center_rows.complete = b->complete;
			w->center_rows.sort_mode = (int)b->sort_mode;
			w->center_rows.sorted_desc = b->sort_desc;
			show_center_titles(w);
			atom_rows_refresh(w->center_list);
			const char *note = NULL;
			if (b->complete && b->visible_count == 0)
				note = b->failed ? b->error :
				       b->skipped_hidden ? "Only hidden files" :
				       "Empty folder";
			atom_rows_note_set(w->center_list, note, b->failed);
		}
		atom_rows_current_set(w->center_list,
		                      ui->center_list.current < b->visible_count ?
		                      ui->center_list.current : ATOM_ROWS_NONE,
		                      way == BY_KEY || moved);
		atom_rows_active_set(w->center_list, ui->focus == TF_FOCUS_CENTER);
		return;
	}

	enum tam_render_format fmt = tf_ui_preview_format(ui);
	bool can_render = fmt != TAM_RENDER_FORMAT_RAW;
	set_disabled(w->render_btn, !can_render);
	restyle(w->raw_btn, &w->raw_on, !ui->render_mode, "accent");
	restyle(w->render_btn, &w->render_on, ui->render_mode && can_render, "accent");

	const struct tf_preview *p = &ui->preview;
	bool path_changed = strcmp(w->text_path, p->path) != 0;
	bool mode_changed = w->using_rendered != (ui->render_mode && can_render);
	if (path_changed || mode_changed || p->len < w->text_len) {
		snprintf(w->text_path, sizeof w->text_path, "%s", p->path);
		if (ui->render_mode && can_render) {
			int cols = atom_reader_columns(w->reader);
			build_rendered(w, cols > 0 ? cols : 80);
			atom_reader_tables_set(w->reader,
			                       w->using_rendered ? &w->rendered.styles : NULL,
			                       w->using_rendered ? &w->rendered.links : NULL,
			                       w->using_rendered ? &w->rendered.blocks : NULL);
		} else {
			free_rendered(w);
			atom_reader_tables_set(w->reader, NULL, NULL, NULL);
		}
		atom_reader_refresh(w->reader);
		w->text_top = 0;
	} else if (p->len != w->text_len) {
		if (ui->render_mode && can_render) {
			int cols = atom_reader_columns(w->reader);
			build_rendered(w, cols > 0 ? cols : 80);
			atom_reader_tables_set(w->reader,
			                       w->using_rendered ? &w->rendered.styles : NULL,
			                       w->using_rendered ? &w->rendered.links : NULL,
			                       w->using_rendered ? &w->rendered.blocks : NULL);
		}
		atom_reader_refresh(w->reader);
	}
	w->text_len = p->len;
}

static void show_details_and_actions(struct tf_window *w)
{
	struct tf_ui *ui = w->ui;
	struct tf_details details;
	tf_words_details(ui, &details);
	for (int i = 0; i < TF_DETAIL_COUNT; i++) {
		char text[PATH_MAX + 64];
		tam_render_label(text, sizeof text, PATH_MAX, details.values[i]);
		if (strcmp(atom_label_text_get(w->details[i]), text) != 0)
			atom_label_text_set(w->details[i], text);
		set_visible(w->details[i], *text != '\0');
		set_visible(w->detail_labels[i], *text != '\0');
	}
	restyle(w->details[TF_DETAIL_STATUS], &w->bad_note, ui->preview.error, "danger");

	const char *previous_group = "";
	for (size_t i = 0; i < TF_ACTIONS_MAX; i++) {
		bool show = i < ui->action_count;
		set_visible(w->action_btns[i], show);
		if (!show) {
			set_visible(w->action_groups[i], false);
			continue;
		}
		const struct tf_ui_action_item *it = &ui->actions[i];
		const char *group = tf_action_group(it->id);
		set_visible(w->action_groups[i], strcmp(group, previous_group) != 0);
		if (strcmp(atom_label_text_get(w->action_groups[i]), group) != 0)
			atom_label_text_set(w->action_groups[i], group);
		previous_group = group;
		char label[128];
		tf_words_action(it, true, label, sizeof label);
		if (strcmp(w->action_labels[i], label) != 0) {
			snprintf(w->action_labels[i], sizeof w->action_labels[i], "%s", label);
			atom_button_text_set(w->action_btns[i], label);
		}
		set_disabled(w->action_btns[i], !it->enabled);
		restyle(w->action_btns[i], &w->action_danger[i], it->danger, "danger");
	}
}

static void show_find(struct tf_window *w)
{
	struct tf_ui *ui = w->ui;
	if (strcmp(atom_entry_text_get(w->find_entry), ui->find_query) != 0) {
		w->syncing_find = true;
		(void)atom_entry_text_set(w->find_entry, ui->find_query);
		w->syncing_find = false;
	}
	if (w->regex_on != ui->find_regex)
		atom_button_text_set(w->regex_btn, ui->find_regex ? "Regexp On" : "Regexp Off");
	char scope[PATH_MAX * 4 + 8];
	const char *root = *ui->find_query ? ui->find_root : ui->selected_dir;
	strcpy(scope, "In ");
	tam_render_label(scope + 3, sizeof scope - 3, PATH_MAX, root);
	if (strcmp(atom_label_text_get(w->find_scope), scope) != 0) {
		atom_label_text_set(w->find_scope, scope);
		atom_tooltip_set(w->find_scope, scope);
	}
	restyle(w->regex_btn, &w->regex_on, ui->find_regex, "accent");
	set_visible(w->clear_btn, ui->find_query[0] != '\0');
	char note[256];
	tf_words_find(ui, note, sizeof note);
	if (strcmp(atom_label_text_get(w->find_note), note) != 0)
		atom_label_text_set(w->find_note, note);
	restyle(w->find_note, &w->find_err_on, ui->find.error[0] != '\0', "danger");
}

static void show_status(struct tf_window *w)
{
	struct tf_ui *ui = w->ui;
	char left[PATH_MAX + 128], state[256], text[PATH_MAX + 128];
	if (*ui->message) {
		snprintf(left, sizeof left, "%s", ui->message);
	} else if (ui->job.pid > 0) {
		char key[32], job[NAME_MAX + 64];
		tf_words_job(ui, job, sizeof job);
		bool bound = tam_tui_actions_key(w->actions, TF_VIEW, "cancel",
		                                 key, sizeof key);
		snprintf(left, sizeof left, "%s%s%s", job,
		         bound ? "   Stop: " : "", bound ? key : "");
	} else {
		snprintf(left, sizeof left, "%s",
		         tam_tui_press_waiting(&w->press) ? w->press.first : w->hints);
	}
	clean(text, sizeof text, left);
	tf_words_state(ui, state, sizeof state);
	restyle(w->status, &w->alert, ui->error, "alert");
	atom_status_set(w->status, text, state);
}

static atom_widget *focus_widget_for(struct tf_window *w)
{
	struct tf_ui *ui = w->ui;
	switch (ui->focus) {
	case TF_FOCUS_FIND:  return w->find_entry;
	case TF_FOCUS_REGEX: return w->regex_btn;
	case TF_FOCUS_MATCHES:
	case TF_FOCUS_EXPLORER:
	case TF_FOCUS_HISTORY:
		return w->left_list;
	case TF_FOCUS_CENTER:
		return tf_ui_selected_is_dir(ui) ? w->center_list : w->reader;
	case TF_FOCUS_ACTION:
		if (ui->action_index < ui->action_count)
			return w->action_btns[ui->action_index];
		return w->center_list;
	}
	return w->left_list;
}

static void show(struct tf_window *w, enum way way)
{
	struct tf_ui *ui = w->ui;
	show_find(w);
	show_left_sections(w, way);
	show_center(w, way);
	show_details_and_actions(w);
	show_status(w);

	char subject[PATH_MAX], title[PATH_MAX + 16];
	tam_render_label(subject, sizeof subject, PATH_MAX, ui->selected_path);
	snprintf(title, sizeof title, "%s - tam-file", subject);
	if (strcmp(title, w->title) != 0) {
		snprintf(w->title, sizeof w->title, "%s", title);
		atom_win_title_set(w->win, title);
		atom_win_header_subject_set(w->header, subject);
	}
	if (!atom_find_bar_is_open(w->bar) &&
	    (w->focus_kind != (int)ui->focus ||
	     (ui->focus == TF_FOCUS_ACTION && w->focus_act != ui->action_index))) {
		w->focus_kind = (int)ui->focus;
		w->focus_act = ui->action_index;
		atom_widget *target = focus_widget_for(w);
		if (target == w->left_list && !atom_focused(target)) {
			/* Focusing a canvas taller than the viewport reveals its start. */
			struct atom_rect view = atom_geometry(w->left_scroll);
			int scale = atom_widget_px(target, 120);
			if (way == BY_KEY && w->left_cur != ATOM_ROWS_NONE) {
				w->left_restore_y = (int)w->left_cur * left_row_height();
				w->left_restore_h = left_row_height();
			} else {
				int offset = view.y - atom_geometry(target).y;
				w->left_restore_y = offset > 0 ? offset * 120 / scale : 0;
				w->left_restore_h = view.h * 120 / scale;
			}
			w->left_restore = true;
		}
		atom_focus(target);
	}
}

static void finish(struct tf_window *w, int code)
{
	if (w->over)
		return;
	w->over = true;
	w->code = code;
	atom_quit(code);
}

/* ---- Watches, loop, work -------------------------------------------- */

static void look_again(struct tf_window *w)
{
	w->looked = tam_monotonic_ms();
	tf_ui_refresh(w->ui);
	w->center_rows.count = SIZE_MAX;
	w->text_len = SIZE_MAX;
	update(w, BY_POINTER);
}

static bool on_later(void *data)
{
	struct tf_window *w = data;
	w->later = 0;
	if (!w->over)
		look_again(w);
	return false;
}

static void on_folder(int id, unsigned events, void *data)
{
	(void)id;
	(void)events;
	struct tf_window *w = data;
	if (w->later != 0 || w->over)
		return;
	int64_t wait = w->looked + LOOK_MS - tam_monotonic_ms();
	if (wait > 0)
		w->later = atom_loop_timer(atom_main_loop(), (uint64_t)wait,
		                           on_later, w);
	if (w->later == 0)
		look_again(w);
}

static void watch_folder(struct tf_window *w)
{
	const char *path = w->ui->selected_dir;
	if (!path || !*path || strcmp(path, w->watched) == 0)
		return;
	snprintf(w->watched, sizeof w->watched, "%s", path);
	if (!w->watch)
		w->watch = tam_watch_new(atom_main_loop(), 0);
	if (!w->watch)
		return;
	tam_watch_remove(w->watch, w->watch_id);
	w->watch_id = tam_watch_add_dir(w->watch, path, on_folder, w);
}

static void on_job(int fd, unsigned events, void *data)
{
	(void)events;
	struct tf_window *w = data;
	atom_loop_unwatch(atom_main_loop(), fd);
	w->job_fd = -1;
	tf_ui_job_step(w->ui);
	update(w, w->ui->job.pid > 0 ? BY_POINTER : BY_KEY);
}

static void watch_job(struct tf_window *w)
{
	int fd = tf_ui_job_fd(w->ui);
	if (fd == w->job_fd)
		return;
	if (w->job_fd >= 0)
		atom_loop_unwatch(atom_main_loop(), w->job_fd);
	w->job_fd = -1;
	if (fd >= 0 && atom_loop_watch(atom_main_loop(), fd, ATOM_FD_READ,
	                               on_job, w) == 0)
		w->job_fd = fd;
}

static void work_on(void *data)
{
	struct tf_window *w = data;
	int64_t until = tam_monotonic_ms() + WORK_MS;
	while (!w->over && tf_ui_loading(w->ui) && tam_monotonic_ms() < until)
		tf_ui_step(w->ui);
	update(w, BY_POINTER);
}

static void update(struct tf_window *w, enum way way)
{
	if (!w->ui->running)
		finish(w, 0);
	if (w->over)
		return;
	int height = left_row_y(w->left_list, 1);
	int page = atom_geometry(w->left_scroll).h / height;
	if (page < 1)
		page = 1;
	for (int i = 0; i < TF_SEC_COUNT; i++)
		w->ui->sec_lists[i].page = page;
	w->ui->center_list.page = atom_rows_page_get(w->center_list);
	w->ui->view.page = (int)atom_reader_rows(w->reader, NULL, 0, NULL);
	show(w, way);
	watch_folder(w);
	watch_job(w);
	if (tf_ui_loading(w->ui))
		atom_loop_defer(atom_main_loop(), work_on, w);
}

/* ---- Face callbacks ------------------------------------------------- */

static int face_prompt(void *data, const char *label, const char *submit,
                       const char *initial)
{
	(void)submit;
	struct tf_window *w = data;
	atom_find_bar_open(w->bar, label, initial ? initial : "", false);
	return 0;
}

static void answered(atom_widget *owner, bool yes, void *data)
{
	(void)owner;
	struct tf_window *w = data;
	const tam_tui_event_t ev = { .type = TAM_TUI_EVENT_ANSWER, .yes = yes };
	if (w->over)
		return;
	tf_ui_event(w->ui, &ev);
	update(w, BY_KEY);
}

static int face_confirm(void *data, const char *question)
{
	struct tf_window *w = data;
	char text[NAME_MAX * 4 + 192];
	tam_render_label(text, sizeof text, 1000, question);
	return atom_confirm(w->win, "tam-file", text,
	                    w->ui->job.pid > 0 ? "Stop" : "Replace", answered, w);
}

static void act(struct tf_window *w, const char *id);

static void chosen(atom_widget *owner, const char *id, void *data)
{
	(void)owner;
	struct tf_window *w = data;
	if (strcmp(w->ui->selected_path, w->menu_for) != 0) {
		w->ui->paste_into[0] = '\0';
		tf_ui_message(w->ui, "Selection changed; choose again", true);
		update(w, BY_KEY);
		return;
	}
	act(w, id);
}

static bool one_of(const char *id, const char *const *ids)
{
	while (*ids && strcmp(id, *ids) != 0)
		ids++;
	return *ids != NULL;
}

static void open_commands(struct tf_window *w, bool all)
{
	static const char *const never[] = {
		"execute", "guidance", "clear-screen", NULL
	};
	static const char *const last[] = {
		"cancel", "update", "reload-keys", "quit", NULL
	};
	const tam_tui_action_t *list[COMMANDS_MAX];
	struct atom_command commands[COMMANDS_MAX];
	char keys[COMMANDS_MAX][32], name[NAME_MAX * 4];
	size_t count = 0;
	size_t n = tam_tui_actions_list(w->actions, TF_VIEW, list, COMMANDS_MAX);
	for (int turn = 0; turn < 2; turn++) {
		for (size_t i = 0; i < n; i++) {
			const char *id = list[i]->id;
			if (one_of(id, never) || one_of(id, last) != (turn == 1) ||
			    (!all && !(list[i]->flags & TAM_TUI_MENU)))
				continue;
			bool bound = tam_tui_actions_key(w->actions, TF_VIEW, id,
			                                 keys[count], sizeof keys[count]);
			commands[count] = (struct atom_command){
				id, list[i]->title, bound ? keys[count] : NULL
			};
			count++;
		}
	}
	clean(name, sizeof name, !all ? tf_base_name(w->ui->selected_path) : "Commands");
	snprintf(w->menu_for, sizeof w->menu_for, "%s", w->ui->selected_path);
	if (atom_commands_open_for(w->win, name, commands, count, chosen, w) < 0)
		tf_ui_message(w->ui, "Cannot open the commands", true);
}

static void close_guide(atom_widget *button, void *data)
{
	(void)button;
	atom_dialog_close(data, false);
}

static void face_help(void *data)
{
	struct tf_window *w = data;
	atom_widget *body = atom_dialog_add(w->win, 590, NULL, NULL);
	if (!body)
		return;
	atom_style(atom_label_add(body, "tam-file Guide"), "heading");
	atom_widget *scroll = atom_scroller_add(body);
	atom_scroller_keyboard_set(scroll, true);
	atom_expand(scroll, 1, 1);
	atom_widget *content = atom_box_add(scroll, ATOM_VERTICAL);
	for (int i = 0; i < TF_GUIDE_COUNT; i++) {
		atom_widget *line = atom_label_add(content, tf_guide_lines[i]);
		atom_label_wrap_set(line, true);
		if (i == 0 || i == 4)
			atom_style(line, "heading");
	}
	atom_style(atom_label_add(content, "Keyboard shortcuts"), "heading");
	const tam_tui_action_t *list[COMMANDS_MAX];
	size_t count = tam_tui_actions_list(w->actions, TF_VIEW, list, COMMANDS_MAX);
	for (size_t i = 0; i < count; i++) {
		char key[64], line[192];
		if (tam_tui_actions_key(w->actions, TF_VIEW, list[i]->id, key, sizeof key)) {
			snprintf(line, sizeof line, "%s  %s", key, list[i]->title);
			atom_label_wrap_set(atom_label_add(content, line), true);
		}
	}
	atom_widget *close = atom_button_add(body, "Close");
	atom_on(close, ATOM_CLICKED, close_guide, body);
	atom_dialog_open(body, scroll);
}

static void face_menu(void *data, bool all)
{
	open_commands(data, all);
}

static bool face_menu_open(void *data)
{
	return ((struct tf_window *)data)->menu_press;
}

static void face_redraw(void *data)
{
	(void)data;
}

static bool face_open(void *data, const char *path, char *why, size_t cap)
{
	(void)data;
	return tf_open_beside(path, why, cap);
}

static bool face_copy_text(void *data, const char *text)
{
	struct tf_window *w = data;
	return atom_clipboard_set(w->win, text) == 0;
}

/* ---- Actions & keys ------------------------------------------------- */

static void make_hints(struct tf_window *w)
{
	static const char *const ids[] = { "execute", "find", "guidance", "quit" };
	static const char *const names[] = { "Commands", "Find", "Guide", "Quit" };
	w->hints[0] = '\0';
	for (int i = 0; i < 4; i++) {
		char key[32];
		size_t used = strlen(w->hints);
		if (tam_tui_actions_key(w->actions, TF_VIEW, ids[i], key, sizeof key))
			snprintf(w->hints + used, sizeof w->hints - used, "%s%s %s",
			         used ? "   " : "", key, names[i]);
	}
}

static void reload_keys(struct tf_window *w)
{
	char err[256];
	if (tam_tui_actions_reload(w->actions, err, sizeof err) < 0)
		tf_ui_message(w->ui, err, true);
	else
		tf_ui_message(w->ui, "Keys reloaded", false);
	make_hints(w);
}

static void act(struct tf_window *w, const char *id)
{
	struct tf_ui *ui = w->ui;
	off_t from, to;
	if (strcmp(id, "reload-keys") == 0) {
		reload_keys(w);
	} else if (strcmp(id, "copy") == 0 && ui->focus == TF_FOCUS_CENTER &&
	           !tf_ui_selected_is_dir(ui) &&
	           atom_reader_selection_get(w->reader, &from, &to)) {
		bool copied = atom_reader_copy(w->reader) == 0;
		tf_ui_message(ui, copied ? "Copied the selected text" :
		              "Cannot copy the selected text", !copied);
	} else {
		tf_ui_action_run(ui, id);
	}
	if (strcmp(id, "find") == 0)
		w->focus_kind = -1;
	update(w, BY_KEY);
}

void tf_window_action(struct tf_window *w, const char *id)
{
	w->ui->paste_into[0] = '\0';
	act(w, id);
}

bool tf_window_key(void *data, const tam_key_event_t *key)
{
	struct tf_window *w = data;
	if (w->over)
		return true;
	bool second = tam_tui_press_waiting(&w->press);
	const char *id = tam_tui_actions_press(w->actions, TF_VIEW, &w->press, key);
	if (id) {
		tf_window_action(w, id);
		return true;
	}
	if (!second && !tam_tui_press_waiting(&w->press))
		return false;
	show_status(w);
	return true;
}

/* Global key filter: guarantees exact Req 7 Tab / Shift+Tab focus ring
 * and top Find shortcuts without fighting default widget traversal. */
static bool key_filter(atom_widget *win, uint32_t code, unsigned mods,
                       const char *keysym, bool pressed, void *data)
{
	(void)win;
	struct tf_window *w = data;
	if (!pressed || w->over || atom_find_bar_is_open(w->bar))
		return false;
	if (code == ATOM_KEY_TAB && (mods & ~(unsigned)ATOM_MOD_SHIFT) == 0) {
		tf_ui_focus_step(w->ui, (mods & ATOM_MOD_SHIFT) ? -1 : 1);
		w->focus_kind = -1;
		update(w, BY_KEY);
		return true;
	}
	if (code == ATOM_KEY_F && mods == ATOM_MOD_CTRL) {
		tf_ui_focus_set(w->ui, TF_FOCUS_FIND);
		w->focus_kind = -1;
		update(w, BY_KEY);
		return true;
	}
	if (keysym && strcmp(keysym, "g") == 0 &&
	    (mods == ATOM_MOD_CTRL || (mods == 0 && !atom_focused(w->find_entry))) &&
	    !tam_tui_press_waiting(&w->press)) {
		const tam_key_event_t key = {
			.type = TAM_KEY_CHAR, .codepoint = 'g',
			.mods = mods == ATOM_MOD_CTRL ? TAM_MOD_CTRL : 0
		};
		const char *action = tam_tui_actions_lookup(w->actions, TF_VIEW, &key);
		if (action && strcmp(action, "guidance") == 0) {
			tf_window_action(w, action);
			return true;
		}
	}
	if (code == ATOM_KEY_R && mods == ATOM_MOD_ALT) {
		tf_ui_toggle_regex(w->ui);
		update(w, BY_KEY);
		return true;
	}
	if (code == ATOM_KEY_V && mods == ATOM_MOD_ALT) {
		tf_ui_set_render(w->ui, !w->ui->render_mode);
		update(w, BY_KEY);
		return true;
	}
	if (code == ATOM_KEY_ESC && atom_focused(w->find_entry) &&
	    w->ui->find_query[0] != '\0') {
		tf_ui_set_find(w->ui, "");
		update(w, BY_KEY);
		return true;
	}
	if (w->ui->focus == TF_FOCUS_ACTION &&
	    (code == ATOM_KEY_UP || code == ATOM_KEY_DOWN) && mods == 0) {
		const char *id = code == ATOM_KEY_UP ? "up" : "down";
		tf_ui_action_run(w->ui, id);
		w->focus_kind = -1;
		update(w, BY_KEY);
		return true;
	}
	return false;
}

/* ---- Widget signal handlers ----------------------------------------- */

static void on_find_changed(atom_widget *entry, void *data)
{
	struct tf_window *w = data;
	if (w->over || w->syncing_find)
		return;
	if (atom_focused(entry))
		tf_ui_focus_set(w->ui, TF_FOCUS_FIND);
	tf_ui_set_find(w->ui, atom_entry_text_get(entry));
	update(w, BY_KEY);
}

static void on_find_enter(atom_widget *entry, void *data)
{
	(void)entry;
	struct tf_window *w = data;
	if (w->over)
		return;
	if (tf_ui_left_count(w->ui, TF_SEC_MATCHES) > 0) {
		tf_ui_focus_set(w->ui, TF_FOCUS_MATCHES);
		tf_ui_left_hover(w->ui, TF_SEC_MATCHES, 0);
		w->focus_kind = -1;
	}
	update(w, BY_KEY);
}

static void on_regex_click(atom_widget *btn, void *data)
{
	(void)btn;
	struct tf_window *w = data;
	if (w->over)
		return;
	tf_ui_focus_set(w->ui, TF_FOCUS_REGEX);
	tf_ui_toggle_regex(w->ui);
	update(w, BY_KEY);
}

static void on_clear_click(atom_widget *btn, void *data)
{
	(void)btn;
	struct tf_window *w = data;
	if (w->over)
		return;
	tf_ui_set_find(w->ui, "");
	tf_ui_focus_set(w->ui, TF_FOCUS_FIND);
	w->focus_kind = -1;
	update(w, BY_KEY);
}

static void on_raw_click(atom_widget *btn, void *data)
{
	(void)btn;
	struct tf_window *w = data;
	if (w->over)
		return;
	tf_ui_set_render(w->ui, false);
	update(w, BY_KEY);
}

static void on_render_click(atom_widget *btn, void *data)
{
	(void)btn;
	struct tf_window *w = data;
	if (w->over)
		return;
	tf_ui_set_render(w->ui, true);
	update(w, BY_KEY);
}

static void on_action_click(atom_widget *btn, void *data)
{
	struct tf_window *w = data;
	if (w->over)
		return;
	size_t idx = (size_t)(uintptr_t)atom_data_get(btn);
	if (idx < w->ui->action_count && w->ui->actions[idx].enabled) {
		w->ui->focus = TF_FOCUS_ACTION;
		w->ui->action_index = idx;
		w->ui->paste_into[0] = '\0';
		tf_ui_panel_action(w->ui, idx);
		update(w, BY_KEY);
	}
}

void tf_window_answer(struct tf_window *w, const char *text)
{
	if (w->over)
		return;
	const tam_tui_event_t ev = {
		.type = text ? TAM_TUI_EVENT_SUBMIT : TAM_TUI_EVENT_CANCEL,
		.text = text, .len = text ? strlen(text) : 0
	};
	tf_ui_event(w->ui, &ev);
	w->focus_kind = -1;
	update(w, BY_KEY);
}

static void bar_done(atom_widget *bar, const char *text, void *data)
{
	struct tf_window *w = data;
	char line[PATH_MAX];
	if (w->over)
		return;
	snprintf(line, sizeof line, "%s", text ? text : "");
	atom_find_bar_close(bar);
	w->focus_kind = -1;
	tf_window_answer(w, text ? line : NULL);
}

static void on_keys_file(int fd, unsigned events, void *data)
{
	(void)events;
	struct tf_window *w = data;
	if (tam_tui_keys_signaled(w->actions, fd))
		reload_keys(w);
	update(w, BY_POINTER);
}

static void on_close(atom_widget *win, void *data)
{
	(void)win;
	struct tf_window *w = data;
	if (!w->over)
		tf_window_action(w, "quit");
}

static void after_layout(void *data)
{
	struct tf_window *w = data;
	if (!w->over)
		update(w, BY_POINTER);
}

static void open_side(atom_widget *panes, atom_widget *side, bool first,
                      bool open, double *share)
{
	if (!open)
		*share = atom_panes_ratio_get(panes);
	atom_visible_set(side, open);
	atom_panes_ratio_set(panes, open ? *share : first ? 0.0 : 1.0);
}

static void on_layout(atom_widget *win, int width, void *data)
{
	struct tf_window *w = data;
	struct tf_ui *ui = w->ui;
	bool right = width >= atom_widget_px(win, RIGHT_FROM);
	bool left = width >= atom_widget_px(win, LEFT_FROM);
	bool changed = (right != ui->open[2]) || (left != ui->open[0]);
	if (right != ui->open[2])
		open_side(w->inner, atom_panes_second(w->inner), false, right,
		          &w->shares[1]);
	if (left != ui->open[0])
		open_side(w->outer, atom_panes_first(w->outer), true, left,
		          &w->shares[0]);
	ui->open[2] = right;
	ui->open[0] = left;
	if (changed)
		atom_loop_defer(atom_main_loop(), after_layout, w);
}

/* ---- Build widget tree ---------------------------------------------- */

static atom_widget *plain_box(atom_widget *parent, enum atom_orient way)
{
	atom_widget *box = atom_box_add(parent, way);
	atom_box_padding_set(box, 0);
	atom_box_spacing_set(box, 0);
	atom_expand(box, 1, 1);
	return box;
}

static bool build(struct tf_window *w)
{
	const struct atom_find_bar_model bar = {
		.changed = NULL, .done = bar_done, .data = w
	};
	const struct atom_reader_model reader = {
		.read = text_read, .size = text_size, .click = text_click,
		.key = tf_window_key, .columns = on_reader_cols, .data = w
	};
	atom_style(w->win, "flush");
	atom_widget *all = plain_box(w->win, ATOM_VERTICAL);

	/* a) Window title bar */
	w->header = atom_win_header_add(all, "tam-file", TAM_FILE_VERSION);

	/* b) Persistent Find files and folders bar */
	atom_widget *find_row = atom_box_add(all, ATOM_HORIZONTAL);
	atom_box_padding_set(find_row, 6);
	atom_box_spacing_set(find_row, 6);
	atom_label_add(find_row, "Find");
	w->find_entry = atom_entry_add(find_row);
	atom_style(w->find_entry, "search");
	atom_entry_placeholder_set(w->find_entry, "Find files and folders...");
	atom_expand(w->find_entry, 1, 0);
	w->regex_btn = atom_button_add(find_row, "Regexp Off");
	atom_tooltip_set(w->regex_btn, "Toggle regular expression search (Alt+R)");
	w->clear_btn = atom_button_add(find_row, "Clear");
	atom_tooltip_set(w->clear_btn, "Clear find");
	atom_widget *scope_row = atom_box_add(all, ATOM_HORIZONTAL);
	atom_box_padding_set(scope_row, 6);
	w->find_scope = atom_label_add(scope_row, "");
	atom_expand(w->find_scope, 1, 0);
	atom_style(w->find_scope, "small");
	w->find_note = atom_label_add(scope_row, "");
	atom_style(w->find_note, "small");
	atom_separator_add(all);

	/* c-e) Three-column main area */
	w->outer = atom_panes_add(all, ATOM_HORIZONTAL);
	atom_expand(w->outer, 1, 1);
	w->inner = atom_panes_add(atom_panes_second(w->outer), ATOM_HORIZONTAL);
	atom_expand(w->inner, 1, 1);

	/* c) Left column: unified Matches, Explorer, History canvas */
	atom_widget *left = atom_panes_first(w->outer);
	atom_box_padding_set(left, 0);
	atom_box_spacing_set(left, 0);
	w->left_scroll = atom_scroller_add(left);
	atom_expand(w->left_scroll, 1, 1);
	w->left_list = atom_canvas_add(w->left_scroll, left_draw, w);
	atom_canvas_input_set(w->left_list, left_input, w);
	atom_canvas_cursor_set(w->left_list, ATOM_CANVAS_CURSOR_DEFAULT);
	atom_expand(w->left_list, 1, 1);

	/* d) Center column: sortable folder OR raw/rendered file viewer */
	atom_widget *center = atom_panes_first(w->inner);
	atom_box_padding_set(center, 0);
	atom_box_spacing_set(center, 0);
	w->center_bar = atom_box_add(center, ATOM_HORIZONTAL);
	atom_box_padding_set(w->center_bar, 4);
	atom_box_spacing_set(w->center_bar, 6);
	w->center_info = atom_label_add(w->center_bar, "");
	atom_style(w->center_info, "small");
	atom_expand(w->center_info, 1, 0);
	w->raw_btn = atom_button_add(w->center_bar, "Raw");
	w->render_btn = atom_button_add(w->center_bar, "Rendered");
	atom_separator_add(center);

	w->center_rows = (struct tf_win_rows){ .window = w, .kind = 3,
	                                       .count = SIZE_MAX };
	const struct atom_rows_model cm = {
		center_count, center_fill, row_hover, row_press, center_title,
		row_key, &w->center_rows
	};
	w->center_list = atom_rows_add(center, &cm);
	atom_expand(w->center_list, 1, 1);

	w->reader = atom_reader_add(center, &reader);
	atom_reader_wrap_set(w->reader, false);
	atom_expand(w->reader, 1, 1);

	/* e) Right column: Details and Actions */
	atom_widget *right = atom_panes_second(w->inner);
	atom_box_padding_set(right, 8);
	atom_box_spacing_set(right, 4);
	atom_widget *act_scroll = atom_scroller_add(right);
	atom_expand(act_scroll, 1, 1);
	atom_widget *act_box = atom_box_add(act_scroll, ATOM_VERTICAL);
	atom_box_padding_set(act_box, 0);
	atom_box_spacing_set(act_box, 4);
	atom_style(atom_label_add(act_box, "Details"), "heading");
	atom_widget *about = atom_table_add(act_box, 2, TF_DETAIL_COUNT);
	atom_table_spacing_set(about, 8, 2);
	atom_table_column_expand_set(about, 1, 1);
	for (int i = 0; i < TF_DETAIL_COUNT; i++) {
		atom_widget *label = atom_table_cell_add(about, 0, (size_t)i, 1, 1);
		atom_widget *value = atom_table_cell_add(about, 1, (size_t)i, 1, 1);
		w->detail_labels[i] = atom_label_add(label, tf_detail_labels[i]);
		atom_style(w->detail_labels[i], "small");
		atom_align(w->detail_labels[i], ATOM_END, ATOM_START);
		w->details[i] = atom_label_add(value, "");
		atom_label_wrap_set(w->details[i], true);
	}
	atom_separator_add(act_box);
	atom_style(atom_label_add(act_box, "Actions"), "heading");
	for (size_t i = 0; i < TF_ACTIONS_MAX; i++) {
		w->action_groups[i] = atom_label_add(act_box, "");
		atom_style(w->action_groups[i], "small");
		w->action_btns[i] = atom_button_add(act_box, "");
		atom_data_set(w->action_btns[i], (void *)(uintptr_t)i);
		atom_on(w->action_btns[i], ATOM_CLICKED, on_action_click, w);
	}

	/* Transient prompt bar & bottom status */
	w->bar = atom_find_bar_add(all, &bar);
	w->status = atom_status_add(all);

	/* Ratios: give Explorer a comfortable default share */
	atom_panes_ratio_set(w->outer, 0.24);
	atom_panes_ratio_set(w->inner, 0.68);

	return atom_on(w->find_entry, ATOM_CHANGED, on_find_changed, w) == 0 &&
	       atom_on(w->find_entry, ATOM_ACTIVATED, on_find_enter, w) == 0 &&
	       atom_on(w->regex_btn, ATOM_CLICKED, on_regex_click, w) == 0 &&
	       atom_on(w->clear_btn, ATOM_CLICKED, on_clear_click, w) == 0 &&
	       atom_on(w->raw_btn, ATOM_CLICKED, on_raw_click, w) == 0 &&
	       atom_on(w->render_btn, ATOM_CLICKED, on_render_click, w) == 0 &&
	       atom_on(w->reader, ATOM_CHANGED, on_scroll, w) == 0 &&
	       atom_on(w->win, ATOM_CLOSE, on_close, w) == 0;
}

int tf_window_open(struct tf_window *w, atom_widget *win, struct tf_ui *ui,
                   tam_tui_actions_t *actions)
{
	*w = (struct tf_window){ .ui = ui, .win = win, .actions = actions,
	                         .focus_kind = -1, .job_fd = -1, .keys_fd = -1 };
	tam_render_buf_init(&w->rendered);
	ui->face = (struct tf_face){
		.prompt = face_prompt, .confirm = face_confirm, .help = face_help,
		.menu = face_menu, .menu_open = face_menu_open,
		.redraw = face_redraw, .open = face_open,
		.copy_text = face_copy_text, .data = w
	};
	ui->open[0] = ui->open[1] = ui->open[2] = true;
	if (!build(w))
		return -1;
	make_hints(w);
	atom_win_prepare_layout_set(win, on_layout, w);
	atom_win_button_press_set(win, on_button, w);
	atom_win_key_filter_set(win, key_filter, w);
	w->keys_fd = tam_tui_keys_watch(actions);
	if (w->keys_fd >= 0)
		(void)atom_loop_watch(atom_main_loop(), w->keys_fd, ATOM_FD_READ,
		                      on_keys_file, w);
	tf_ui_step(ui);
	w->looked = tam_monotonic_ms();
	update(w, BY_KEY);
	return 0;
}

void tf_window_close(struct tf_window *w)
{
	struct atom_loop *loop = atom_main_loop();
	w->over = true;
	if (w->job_fd >= 0)
		atom_loop_unwatch(loop, w->job_fd);
	if (w->keys_fd >= 0) {
		atom_loop_unwatch(loop, w->keys_fd);
		close(w->keys_fd);
	}
	atom_loop_timer_cancel(loop, w->later);
	tam_loop_defer_cancel(loop, work_on, w);
	tam_loop_defer_cancel(loop, after_layout, w);
	tam_loop_defer_cancel(loop, restore_left, w);
	tam_loop_defer_cancel(loop, open_wanted, w);
	tam_watch_free(w->watch);
	tam_render_buf_free(&w->rendered);
	atom_del(w->win);
	tam_tui_actions_free(w->actions);
}

int tf_window_run(const struct tf_config *cfg, tam_tui_actions_t *actions,
                  const char *startup_dir, const char *note, char *why,
                  size_t cap)
{
	static struct tf_ui ui;
	static struct tf_window w;
	atom_widget *win = atom_init() == 0 ?
		atom_win_add("tam-file", APP_ID, WIDTH, HEIGHT) : NULL;
	if (!win) {
		snprintf(why, cap, "%s", atom_error());
		atom_shutdown();
		return TF_NO_WINDOW;
	}
	(void)tam_ui_pass_on(TAM_UI_GUI);
	tf_ui_init(&ui, cfg, startup_dir);
	if (*note)
		tf_ui_message(&ui, note, true);
	int code = 1;
	if (tf_window_open(&w, win, &ui, actions) == 0) {
		code = atom_run();
		if (w.over)
			code = w.code;
		else if (code != 0 && atom_display_closed())
			code = 0;
		else if (code != 0)
			fprintf(stderr, "tam-file: %s\n", atom_error());
	} else {
		fprintf(stderr, "tam-file: out of memory\n");
	}
	tf_window_close(&w);
	tf_ui_close(&ui);
	atom_shutdown();
	return code;
}

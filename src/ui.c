/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-file: the PH01 three-pane shell.
 *
 * No directory is read here: PH01 proves the layout, keys and drawing.
 * Each pane holds ten numbered placeholders so cursor movement can be
 * seen. PH02 replaces them with a real folder model.
 */
#include "ui.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <tam.h>
#include <tam_uni.h>

#ifndef TAM_FILE_VERSION
#define TAM_FILE_VERSION "unknown"
#endif

enum { ITEM_COUNT = 10 };

static const char *pane_names[3] = { "parent", "current", "preview" };

static void write_str(tam_tty_t *t, const char *s)
{
	if (t && s && *s)
		(void)tam_tty_write(t, s, strlen(s));
}

static void writef(tam_tty_t *t, const char *fmt, ...) TAM_PRINTF(2, 3);

static void writef(tam_tty_t *t, const char *fmt, ...)
{
	char buf[128];
	va_list ap;
	va_start(ap, fmt);
	int n = vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	if (n < 0)
		return;
	if ((size_t)n >= sizeof buf)
		n = (int)sizeof buf - 1;
	(void)tam_tty_write(t, buf, (size_t)n);
}

static void move(tam_tty_t *t, int x, int y)
{
	if (x < 0 || y < 0)
		return;
	writef(t, "\033[%d;%dH", y + 1, x + 1);
}

static void set_attr(tam_tty_t *t, enum tf_highlight highlight, bool on)
{
	if (!on) {
		write_str(t, "\033[0m");
		return;
	}
	switch (highlight) {
	case TF_HIGHLIGHT_NONE:
		return;
	case TF_HIGHLIGHT_REVERSE:
		write_str(t, "\033[7m");
		break;
	case TF_HIGHLIGHT_UNDERLINE:
		write_str(t, "\033[4m");
		break;
	case TF_HIGHLIGHT_BOLD:
		write_str(t, "\033[1m");
		break;
	}
}

static void draw_line(struct tf_ui *ui, int x, int y, int w,
                      const char *text, bool selected)
{
	if (!ui->tty || w <= 0 || y < 0 || x < 0)
		return;
	char fit[256];
	int used = tam_uni_fit(text ? text : "", strlen(text ? text : ""),
	                       w, fit, sizeof fit);
	move(ui->tty, x, y);
	set_attr(ui->tty, ui->cfg->highlight, selected);
	write_str(ui->tty, fit);
	int pad = w - used;
	if (pad > 0) {
		char spaces[64];
		memset(spaces, ' ', sizeof spaces);
		while (pad > 0) {
			int n = pad < (int)sizeof spaces ? pad : (int)sizeof spaces;
			(void)tam_tty_write(ui->tty, spaces, (size_t)n);
			pad -= n;
		}
	}
	set_attr(ui->tty, ui->cfg->highlight, selected);
}

static void draw_box(struct tf_ui *ui, const struct tf_rect *r,
                     const char *title, bool active, int cursor)
{
	if (!r || r->w <= 0 || r->h <= 0)
		return;
	char text[192];
	snprintf(text, sizeof text, " %s", title);
	draw_line(ui, r->x, r->y, r->w, text, active);

	for (int i = 0; i < ITEM_COUNT; i++) {
		int y = r->y + 1 + i;
		if (y >= r->y + r->h)
			break;
		snprintf(text, sizeof text, "  %02d  placeholder", i + 1);
		draw_line(ui, r->x, y, r->w, text,
		          active && i == cursor);
	}
}

static void draw_tabs(struct tf_ui *ui)
{
	if (ui->tty->cols <= 0)
		return;
	int seg = ui->tty->cols / 3;
	char label[64];
	for (int i = 0; i < 3; i++) {
		int w = i == 2 ? ui->tty->cols - 2 * seg : seg;
		snprintf(label, sizeof label, "[%d] %s", i + 1, pane_names[i]);
		draw_line(ui, i * seg, 0, w, label, i == ui->active);
	}
}

static void draw_separators(struct tf_ui *ui)
{
	const struct tf_layout *l = &ui->layout;
	const char *sep = ui->cfg->borders == TF_BORDERS_UNICODE ?
		"\342\224\202" : "|";
	int xs[2] = { l->parent.x + l->parent.w,
	              l->current.x + l->current.w };
	for (int i = 0; i < 2; i++) {
		if (l->parent.w == 0 || xs[i] >= ui->tty->cols)
			continue;
		for (int y = l->parent.y; y < l->parent.y + l->parent.h; y++)
			draw_line(ui, xs[i], y, 1, sep, false);
	}
}

static void draw_status(struct tf_ui *ui)
{
	if (ui->tty->cols <= 0)
		return;
	const char *text = ui->message;
	if (ui->guidance)
		text = "Keys: Up/Down cursor, Left/Right pane, Enter open, "
		       "Ctrl+Q quit, Ctrl+G hide";
	int width = ui->tty->cols;
	if (width >= 48) {
		int right_w = 18;
		char version[32];
		snprintf(version, sizeof version, "tam-file %s", TAM_FILE_VERSION);
		draw_line(ui, 0, ui->layout.status_y,
		          width - right_w, text, false);
		draw_line(ui, width - right_w,
		          ui->layout.status_y, right_w, version, false);
	} else {
		draw_line(ui, 0, ui->layout.status_y, width, text, false);
	}
}

void tf_ui_draw(struct tf_ui *ui, bool clear_screen)
{
	if (!ui || !ui->tty)
		return;
	if (tam_tty_frame_begin(ui->tty) == 0) {
		if (clear_screen)
			write_str(ui->tty, "\033[2J");
		draw_tabs(ui);
		draw_box(ui, &ui->layout.parent, ".. (placeholder)",
		         ui->active == 0, ui->cursor[0]);
		draw_box(ui, &ui->layout.current,
		         ui->startup_dir ? ui->startup_dir : ". (placeholder)",
		         ui->active == 1, ui->cursor[1]);
		draw_box(ui, &ui->layout.preview, "preview (placeholder)",
		         ui->active == 2, ui->cursor[2]);
		draw_separators(ui);
		draw_status(ui);
		(void)tam_tty_frame_end(ui->tty);
	}
}

void tf_ui_message(struct tf_ui *ui, const char *text)
{
	if (!ui)
		return;
	if (!text)
		text = "";
	snprintf(ui->message, sizeof ui->message, "%s", text);
}

void tf_ui_init(struct tf_ui *ui, tam_tty_t *tty,
                const struct tf_config *cfg, const char *startup_dir)
{
	memset(ui, 0, sizeof *ui);
	ui->cfg = cfg;
	ui->tty = tty;
	ui->startup_dir = startup_dir;
	ui->running = true;
	tf_ui_message(ui, "PH01 shell: directory reading arrives in 0.2.0");
	tf_ui_resize(ui);
}

void tf_ui_resize(struct tf_ui *ui)
{
	if (!ui || !ui->tty)
		return;
	(void)tam_tty_size(ui->tty, &ui->tty->rows, &ui->tty->cols);
	tf_layout_compute(&ui->layout, ui->tty->rows, ui->tty->cols,
	                  ui->cfg->ratios);
}

static bool named(const char *name, const tam_key_event_t *ev)
{
	tam_key_event_t key;
	return tam_key_name_parse(name, &key) && tf_key_equal(&key, ev);
}

static bool bare(const tam_key_event_t *ev, tam_key_type_t type)
{
	return ev->type == type && ev->mods == 0;
}

static void move_cursor(struct tf_ui *ui, int delta)
{
	int i = ui->active;
	int n = ui->cursor[i] + delta;
	if (n < 0)
		n = 0;
	if (n >= ITEM_COUNT)
		n = ITEM_COUNT - 1;
	ui->cursor[i] = n;
}

void tf_ui_key(struct tf_ui *ui, const tam_key_event_t *ev)
{
	if (!ui || !ev)
		return;
	if (tf_action_matches(ui->cfg, TF_ACT_QUIT, ev)) {
		ui->running = false;
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_GUIDANCE, ev)) {
		ui->guidance = !ui->guidance;
		tf_ui_message(ui, ui->guidance ? "Guidance shown" : "Guidance hidden");
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_REFRESH, ev)) {
		tf_ui_message(ui, "View refreshed (placeholders; scan in 0.2.0)");
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_REDRAW, ev)) {
		tf_ui_draw(ui, true);
		tf_ui_message(ui, "Screen cleared and redrawn");
		return;
	}
	if (tf_action_matches(ui->cfg, TF_ACT_OPEN, ev) ||
	    named("Ctrl+O", ev)) {
		tf_ui_message(ui, "Open arrives with the browser in 0.2.0");
		return;
	}
	if (bare(ev, TAM_KEY_UP)) {
		move_cursor(ui, -1);
		return;
	}
	if (bare(ev, TAM_KEY_DOWN)) {
		move_cursor(ui, 1);
		return;
	}
	if (bare(ev, TAM_KEY_HOME)) {
		ui->cursor[ui->active] = 0;
		return;
	}
	if (bare(ev, TAM_KEY_END)) {
		ui->cursor[ui->active] = ITEM_COUNT - 1;
		return;
	}
	if (bare(ev, TAM_KEY_PAGE_UP)) {
		int step = ui->layout.parent.h > 4 ? ui->layout.parent.h - 3 : 1;
		move_cursor(ui, -step);
		return;
	}
	if (bare(ev, TAM_KEY_PAGE_DOWN)) {
		int step = ui->layout.parent.h > 4 ? ui->layout.parent.h - 3 : 1;
		move_cursor(ui, step);
		return;
	}
	if (bare(ev, TAM_KEY_LEFT) && ui->active > 0) {
		ui->active--;
		return;
	}
	if (bare(ev, TAM_KEY_RIGHT) && ui->active < 1) {
		ui->active++;
		return;
	}
	if (bare(ev, TAM_KEY_ESC)) {
		ui->guidance = false;
		tf_ui_message(ui, "Prompt cancelled (no prompt in PH01)");
		return;
	}
	if (bare(ev, TAM_KEY_CHAR) && ev->codepoint == 'q') {
		tf_ui_message(ui, "q is not bound; use Ctrl+Q to quit");
	}
}

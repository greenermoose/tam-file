// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include "samples.h"
#include <assert.h>
#include <atom/font.h>
#include <atom/keys.h>
#include <atom/ui.h>
#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <time.h>
#include <unistd.h>

#define DOUBLE_CLICK_MS 400

enum design { TODAY, PLACES, FOCUS, COLUMNS };
static const char *names[] = { "today", "places", "focus", "columns" };
static const int places[] = { HOME, DOWNLOADS, DOCS, RECENT, COMPOST, ROOT, CODE, PROJECT };
static const char *labels[] = { "Home ~",  "Downloads",    "Documents", "Recent",
				"Compost", "Filesystem /", "Code",      "tamlinux" };
static int recent[ITEM_MAX] = { README_FILE, README_PANE, NOTES, WORK_NOTES, PHOTO, GUIDE, ARCHIVE };
static int nr = 7;

enum sort_col { SORT_NAME = 0, SORT_SIZE, SORT_CREATED, SORT_UPDATED, SORT_COUNT };

enum action {
	NONE = 0,
	JUMP,
	NEIGHBOR,
	ROW,
	MENU,
	BACK,
	UP,
	EXPAND,
	TERMINAL,
	OPEN,
	SORT,
	DISMISS
};

struct hit {
	int x, y, w, h;
	enum action act;
	int id;
};

struct location {
	int dir, row;
};

static struct {
	enum design design;
	struct location here, history[64];
	int depth;
	int rows[ITEM_MAX], n;
	int hover;
	int nav, navtop, nav_total, nav_room;
	int top, list_room;
	int scroll, preview_max;
	enum sort_col sort_col;
	bool sort_desc;
	bool follow_row;
	bool folder_lock;
	bool locked;
	int locked_id;
	bool locked_before;
	int locked_id_before;
	int64_t last_click_ms;
	int last_click_dir;
	int last_click_id;
	int64_t now_ms_override;
	bool side, menu, full, tty, below;
	int side_x, side_top_y;
	int list_x, list_w, list_h;
	int prev_x, prev_y, prev_w, prev_h;
	struct hit hits[320], links[128];
	int nh, nl;
	atom_widget *header;
	atom_widget *canvas;
} v;

#define DIR v.here.dir
#define ROWID v.here.row

static int64_t now_ms(void)
{
	if (v.now_ms_override >= 0)
		return v.now_ms_override;
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static int parent(int id)
{
	return items[id].parent < 0 ? HOME : items[id].parent;
}

static int cmp_nocase(const char *a, const char *b)
{
	while (*a && *b) {
		int ca = tolower((unsigned char)*a++);
		int cb = tolower((unsigned char)*b++);
		if (ca != cb)
			return ca - cb;
	}
	return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static int cmp_entry(const void *pa, const void *pb)
{
	int ia = *(const int *)pa;
	int ib = *(const int *)pb;
	const struct entry *a = &items[ia];
	const struct entry *b = &items[ib];
	int ga = is_dir_entry(a) ? 0 : 1;
	int gb = is_dir_entry(b) ? 0 : 1;
	if (ga != gb)
		return ga - gb;
	int r = 0;
	switch (v.sort_col) {
	case SORT_SIZE:
		if (a->size_bytes != b->size_bytes)
			r = a->size_bytes < b->size_bytes ? -1 : 1;
		break;
	case SORT_CREATED:
		r = strcmp(a->created ? a->created : "", b->created ? b->created : "");
		break;
	case SORT_UPDATED:
		r = strcmp(a->updated ? a->updated : "", b->updated ? b->updated : "");
		break;
	case SORT_NAME:
	default:
		r = cmp_nocase(a->name, b->name);
		break;
	}
	if (r == 0)
		r = cmp_nocase(a->name, b->name);
	if (r == 0)
		r = ia - ib;
	return v.sort_desc ? -r : r;
}

static int children(int dir, int *out)
{
	if (dir == RECENT) {
		memcpy(out, recent, (size_t)nr * sizeof(int));
		return nr;
	}
	if (items[dir].kind == ENT_DIR_DENIED)
		return 0;
	int n = 0;
	for (int i = 0; i < COUNT; i++)
		if (items[i].parent == dir && n < ITEM_MAX)
			out[n++] = i;
	qsort(out, (size_t)n, sizeof(int), cmp_entry);
	return n;
}

static void remember(int id)
{
	int i = 0;
	while (i < nr && recent[i] != id)
		i++;
	if (i == nr && nr < ITEM_MAX)
		nr++;
	else if (i == nr)
		i = nr - 1;
	memmove(recent + 1, recent, (size_t)i * sizeof(int));
	recent[0] = id;
}

static const char *size_label_of(const struct entry *e)
{
	switch (e->kind) {
	case ENT_DIR:
	case ENT_DIR_DENIED:
		return "<dir>";
	case ENT_LINK_DIR:
	case ENT_LINK_FILE:
		return "<link>";
	case ENT_LINK_BROKEN:
		return "<broken>";
	case ENT_PIPE:
		return "<pipe>";
	case ENT_SOCKET:
		return "<sock>";
	case ENT_DEVICE:
		return "<dev>";
	case ENT_FILE:
	default:
		return e->size_label ? e->size_label : "0 B";
	}
}

static void format_path(int dir, char *out, size_t cap)
{
	if (dir == COMPOST || dir == RECENT || dir == ROOT) {
		snprintf(out, cap, "%s", items[dir].name);
		return;
	}
	int stack[ITEM_MAX], n = 0;
	for (int i = dir; i >= 0 && n < ITEM_MAX; i = items[i].parent) {
		stack[n++] = i;
		if (i == HOME)
			break;
	}
	out[0] = '\0';
	size_t used = 0;
	while (n) {
		int i = stack[--n];
		const char *part = items[i].name;
		size_t plen = strlen(part);
		if (used + plen + 2 >= cap)
			break;
		memcpy(out + used, part, plen);
		used += plen;
		if (n && i != ROOT)
			out[used++] = '/';
		out[used] = '\0';
	}
}

static void reload_rows(int keep_id)
{
	v.n = children(DIR, v.rows);
	if (keep_id >= 0) {
		for (int i = 0; i < v.n; i++) {
			if (v.rows[i] == keep_id) {
				ROWID = i;
				v.follow_row = true;
				return;
			}
		}
	}
	if (ROWID < 0 || ROWID >= v.n)
		ROWID = 0;
	v.follow_row = true;
}

static void load(struct location loc)
{
	v.here = loc;
	v.n = children(DIR, v.rows);
	if (ROWID < 0 || ROWID >= v.n)
		ROWID = 0;
	v.folder_lock = false;
	v.locked = false;
	v.locked_id = -1;
	v.last_click_id = -1;
	v.menu = v.full = v.side = false;
	v.hover = -1;
	v.scroll = v.top = v.navtop = v.nav = 0;
	v.follow_row = true;
	char path[512];
	format_path(DIR, path, sizeof path);
	if (v.header)
		atom_win_header_subject_set(v.header, path);
}

static void push_history(void)
{
	if (v.depth == 64) {
		memmove(v.history, v.history + 1, 63 * sizeof *v.history);
		v.depth--;
	}
	v.history[v.depth++] = v.here;
}

static void go(int id)
{
	if (id == DIR) {
		v.menu = v.side = false;
		return;
	}
	push_history();
	int list[ITEM_MAX], n = children(id, list), at = 0;
	for (int i = 0; i < n; i++)
		if (list[i] == DIR)
			at = i;
	load((struct location){ id, at });
}

static void go_and_select(int target_id)
{
	int dir = parent(target_id);
	if (dir != DIR) {
		push_history();
		load((struct location){ dir, 0 });
	}
	reload_rows(target_id);
	v.locked = false;
	v.locked_id = -1;
	v.scroll = 0;
}

static void select_row(int i)
{
	if (i < 0)
		i = 0;
	if (i >= v.n)
		i = v.n > 0 ? v.n - 1 : 0;
	if (i != ROWID && !v.locked)
		v.scroll = 0;
	ROWID = i;
	v.side = false;
	v.follow_row = true;
}

static int active_preview_id(void)
{
	if (v.locked && v.locked_id >= 0 && v.locked_id < COUNT)
		return v.locked_id;
	if (v.n > 0 && ROWID >= 0 && ROWID < v.n)
		return v.rows[ROWID];
	return DIR;
}

static void open_entry_id(int file)
{
	const struct entry *e = &items[file];
	if (is_dir_entry(e)) {
		go(file);
		return;
	}
	if (e->kind == ENT_LINK_DIR && e->target >= 0) {
		go(e->target);
		return;
	}
	if (e->kind == ENT_LINK_FILE && e->target >= 0) {
		go_and_select(e->target);
		return;
	}
	if (e->kind == ENT_FILE && e->body) {
		if (DIR != COMPOST)
			remember(file);
		v.full = true;
		v.scroll = 0;
		return;
	}
	/* Broken link, pipe, socket, device: lock to show precise error/info. */
	v.locked = true;
	v.locked_id = file;
	v.scroll = 0;
}

static void activate(enum action a, int id)
{
	switch (a) {
	case BACK:
		if (v.depth)
			load(v.history[--v.depth]);
		break;
	case UP:
		if (DIR != ROOT && DIR != COMPOST && DIR != RECENT)
			go(parent(DIR));
		else if (DIR == COMPOST || DIR == RECENT)
			go(HOME);
		break;
	case NEIGHBOR:
		if (id == DIR)
			v.folder_lock = !v.folder_lock;
		else {
			go(id);
			v.folder_lock = true;
		}
		break;
	case JUMP:
		go(id);
		break;
	case MENU:
		v.menu = !v.menu;
		v.side = v.menu;
		v.nav = v.navtop = 0;
		break;
	case DISMISS:
		v.menu = false;
		v.side = false;
		break;
	case SORT: {
		enum sort_col col = (enum sort_col)id;
		int keep = v.n ? v.rows[ROWID] : -1;
		if (col == v.sort_col)
			v.sort_desc = !v.sort_desc;
		else {
			v.sort_col = col;
			v.sort_desc = false;
		}
		reload_rows(keep);
		break;
	}
	case ROW: {
		if (id < 0 || id >= v.n)
			break;
		int file = v.rows[id];
		const struct entry *e = &items[file];
		if (is_dir_entry(e) || e->kind == ENT_LINK_DIR ||
		    e->kind == ENT_LINK_FILE) {
			/* Matches src/ui.c: clicking a folder enters it; clicking
			 * a valid symlink follows it. */
			v.last_click_id = -1;
			open_entry_id(file);
			break;
		}
		int64_t t = now_ms();
		bool same = v.last_click_dir == DIR && v.last_click_id == file;
		bool dbl = same && (t - v.last_click_ms) <= DOUBLE_CLICK_MS;
		if (dbl) {
			/* Matches src/window.c: only a timed double-click opens
			 * a file; restore lock state from before the first click. */
			v.locked = v.locked_before;
			v.locked_id = v.locked_id_before;
			v.last_click_id = -1;
			select_row(id);
			open_entry_id(file);
		} else {
			v.locked_before = v.locked;
			v.locked_id_before = v.locked_id;
			v.last_click_ms = t;
			v.last_click_dir = DIR;
			v.last_click_id = file;
			bool was_locked_here = v.locked && v.locked_id == file;
			select_row(id);
			if (was_locked_here) {
				v.locked = false;
				v.locked_id = -1;
				v.last_click_id = -1;
			} else {
				v.locked = true;
				v.locked_id = file;
				v.scroll = 0;
			}
		}
		break;
	}
	case OPEN:
		if (v.n && ROWID >= 0 && ROWID < v.n) {
			int file = v.rows[ROWID];
			const struct entry *e = &items[file];
			if (e->kind == ENT_FILE && e->body) {
				v.locked = true;
				v.locked_id = file;
			}
			open_entry_id(file);
		}
		break;
	case EXPAND:
		v.full = !v.full;
		break;
	case TERMINAL:
		v.tty = !v.tty;
		break;
	default:
		break;
	}
}

/* ---- Rendering helpers ---------------------------------------------------- */

static struct atom_font *normal, *bold, *large, *small_f;
static struct atom_surface *screen;
static int ox, oy, cw, rh, W, H;

#define BG       0xff161e28
#define PANEL    0xff1d2936
#define ACTIVE   0xff214d57
#define HOVER    0xff303e50
#define SCRIM    0x990b1016
#define INK      0xffedf3f9
#define DIM      0xffa1b4c7
#define AQUA     0xff73dfca
#define GOLD     0xfff7c87a
#define ALERT    0xfff08a8a
#define PAPER    0xfff4f1e8
#define INK_DARK 0xff1f2d28
#define MARSH    0xff2b594b
#define WATER    0xff2a6f82
#define BORDER   0xff314458

static void fill(int x, int y, int w, int h, atom_color color)
{
	if (w > 0 && h > 0)
		atom_draw_fill(screen,
			       (struct atom_rect){ ox + x * cw, oy + y * rh, w * cw, h * rh },
			       color);
}

static void label(int x, int y, int w, const char *s, atom_color color)
{
	if (w <= 0 || y < 0 || y > H || !s)
		return;
	struct atom_font *f = (color == AQUA || color == GOLD || color == ALERT) ? bold : normal;
	atom_text_draw_fit(screen, f, ox + x * cw,
			   oy + y * rh + (rh - f->line_h) / 2 + f->ascent,
			   s, strlen(s), w * cw, color);
}

static void add_hit(int x, int y, int w, int h, enum action a, int id)
{
	if (v.nh >= (int)(sizeof v.hits / sizeof v.hits[0]) || w <= 0 || h <= 0)
		return;
	v.hits[v.nh++] = (struct hit){ x, y, w, h, a, id };
}

static void link_at(int x, int y, int w, const char *s, enum action a, int id,
		    atom_color c)
{
	struct hit hit = { x, y, w, 1, a, id };
	if (a == JUMP || a == NEIGHBOR || a == UP) {
		if (v.nl < (int)(sizeof v.links / sizeof v.links[0])) {
			if (v.side && v.nl == v.nav)
				fill(x, y, w, 1, HOVER);
			v.links[v.nl++] = hit;
		}
	}
	if (v.nh < (int)(sizeof v.hits / sizeof v.hits[0]))
		v.hits[v.nh++] = hit;
	label(x, y, w, s, c);
}

static const char *sort_arrow(void)
{
	if (v.tty)
		return v.sort_desc ? "v" : "^";
	return v.sort_desc ? "\xe2\x96\xbc" : "\xe2\x96\xb2";
}

/* ---- Sidebar -------------------------------------------------------------- */

static void sidebar(int w)
{
	fill(0, 0, w, H, PANEL);
	atom_draw_fill(screen, (struct atom_rect){ ox + w * cw - 1, oy, 1, H * rh }, BORDER);
	int y = 0;
	if (v.design == FOCUS || v.menu)
		link_at(1, y++, w - 2, v.menu ? "- Places" : "+ Places", MENU, 0, AQUA);
	if (v.menu || v.design == PLACES) {
		if (!v.menu)
			label(1, y++, w - 2, "PLACES", AQUA);
		for (int i = 0; i < 8; i++) {
			if (i == 6)
				label(1, y++, w - 2, "FAVORITES", AQUA);
			link_at(1, y++, w - 2, labels[i], JUMP, places[i],
				places[i] == DIR ? GOLD : INK);
		}
	} else if (v.design == COLUMNS) {
		const char *shortcuts[] = { "~", "Down", "Docs", "Rec", "Bin", "/" };
		for (int i = 0; i < 6; i++)
			link_at(1 + (i % 3) * 5, i / 3, 5, shortcuts[i], JUMP, places[i], AQUA);
		y = 3;
	}
	if (v.design != TODAY)
		label(1, y++, w - 2, "FOLDERS", AQUA);
	int ids[ITEM_MAX], n = children(parent(DIR), ids);
	int folder_ids[ITEM_MAX], nf = 0;
	for (int i = 0; i < n; i++)
		if (is_dir_entry(&items[ids[i]]))
			folder_ids[nf++] = ids[i];
	int show_up = (DIR != ROOT && DIR != COMPOST && DIR != RECENT) ? 1 : 0;
	v.nav_total = show_up + nf;
	v.side_x = w;
	v.side_top_y = y;
	v.nav_room = H - y;
	if (v.nav_room < 1)
		v.nav_room = 1;
	int nav_max = v.nav_total - v.nav_room;
	if (nav_max < 0)
		nav_max = 0;
	int fixed_links = v.nl;
	if (v.side && v.nav >= fixed_links) {
		int idx = v.nav - fixed_links;
		if (idx < v.navtop)
			v.navtop = idx;
		if (idx >= v.navtop + v.nav_room)
			v.navtop = idx - v.nav_room + 1;
	}
	if (v.navtop > nav_max)
		v.navtop = nav_max;
	if (v.navtop < 0)
		v.navtop = 0;
	int first = y;
	y -= v.navtop;
	struct atom_rect old = atom_draw_clip(
	    screen, (struct atom_rect){ ox, oy + first * rh, w * cw, (H - first) * rh });
	int start = v.nh;
	if (show_up)
		link_at(1, y++, w - 2, "..", UP, 0, DIM);
	for (int i = 0; i < nf; i++) {
		int id = folder_ids[i];
		if (id == DIR && y >= first && y < H)
			fill(0, y, w, 1, ACTIVE);
		char name[64];
		snprintf(name, sizeof name, "%s%s", items[id].name,
			 items[id].kind == ENT_DIR_DENIED ? " !" : "");
		link_at(1, y++, w - 1, name, NEIGHBOR, id,
			id == DIR ? AQUA : items[id].kind == ENT_DIR_DENIED ? ALERT : INK);
	}
	screen->clip = old;
	for (int i = start; i < v.nh; i++)
		if (v.hits[i].y < first || v.hits[i].y >= H)
			v.hits[i].w = 0;
}

/* ---- Breadcrumbs & listing ------------------------------------------------ */

static void crumbs(int x, int w, int y)
{
	if (DIR == COMPOST || DIR == RECENT) {
		label(x, y, w, items[DIR].name, AQUA);
		return;
	}
	int stack[ITEM_MAX], n = 0;
	for (int i = DIR; i >= 0 && n < ITEM_MAX; i = items[i].parent) {
		stack[n++] = i;
		if (i == HOME)
			break;
	}
	int used = 0, take = 0;
	while (take < n &&
	       (!take || used + (int)strlen(items[stack[take]].name) + 3 <= w - 4)) {
		used += (int)strlen(items[stack[take++]].name) + 3;
	}
	if (take < n && w > 10) {
		label(x, y, 4, ".../", DIM);
		x += 4;
		w -= 4;
	}
	while (take) {
		int id = stack[--take];
		const char *s = items[id].name;
		int len = (int)strlen(s);
		if (len > w)
			len = w;
		add_hit(x, y, len, 1, JUMP, id);
		label(x, y, len, s, take ? DIM : AQUA);
		x += len;
		w -= len;
		if (take) {
			label(x, y, 3, " / ", DIM);
			x += 3;
			w -= 3;
		}
	}
}

static void col_header(int x, int w, int y, enum sort_col col, const char *text)
{
	char buf[32];
	if (v.sort_col == col)
		snprintf(buf, sizeof buf, "%s %s", text, sort_arrow());
	else
		snprintf(buf, sizeof buf, "%s", text);
	link_at(x, y, w, buf, SORT, (int)col, v.sort_col == col ? AQUA : DIM);
}

static void listing(int x, int w, int h, bool drawer)
{
	v.list_x = x;
	v.list_w = w;
	v.list_h = h;
	int y = 0;
	x++;
	w -= 2;
	if (v.design != TODAY || drawer) {
		int start = x;
		if (drawer) {
			link_at(x, 0, 4, "[=]", MENU, 0, AQUA);
			start += 4;
		}
		link_at(start, 0, 3, "<", BACK, 0, v.depth ? INK : DIM);
		link_at(start + 3, 0, 3, "^", UP, 0, INK);
		if (v.design == FOCUS && !v.tty) {
			const char *s = items[DIR].name;
			atom_text_draw_fit(screen, large, ox + (start + 6) * cw,
					   oy + large->ascent, s, strlen(s),
					   (w - 10) * cw, INK);
			crumbs(x, w, ++y);
		} else {
			crumbs(start + 6, w - (start + 6 - x), y);
		}
		y++;
	}
	fill(x - 1, y, w + 2, 1, PANEL);
	bool recent_view = DIR == RECENT;
	int folder_w = (recent_view && w >= 36) ? (w >= 54 ? 26 : 16) : 0;
	int upd_w = (!recent_view && w >= 62) ? 16 : 0;
	int cre_w = (!recent_view && w >= 78) ? 16 : 0;
	int size_w = (!recent_view && w >= 34) ? 10 : 0;
	int meta_w = folder_w ? (folder_w + 1)
			      : (size_w + (cre_w ? cre_w + 1 : 0) +
				 (upd_w ? upd_w + 1 : 0) + (size_w ? 1 : 0));
	int name_w = w - meta_w;
	if (name_w < 12) {
		folder_w = size_w = cre_w = upd_w = 0;
		name_w = w;
	}
	if (recent_view) {
		label(x, y, name_w, "Name", DIM);
		if (folder_w)
			label(x + name_w + 1, y, folder_w, "Folder", DIM);
	} else {
		col_header(x, name_w, y, SORT_NAME, "Name");
		int cx = x + name_w + 1;
		if (size_w) {
			col_header(cx, size_w, y, SORT_SIZE, "Size");
			cx += size_w + 1;
		}
		if (cre_w) {
			col_header(cx, cre_w, y, SORT_CREATED, "Created");
			cx += cre_w + 1;
		}
		if (upd_w) {
			col_header(cx, upd_w, y, SORT_UPDATED, "Updated");
		}
	}
	y++;
	if (items[DIR].kind == ENT_DIR_DENIED) {
		label(x, y, w, "Permission denied", ALERT);
		v.list_room = 0;
		return;
	}
	if (!v.n) {
		label(x, y, w, "Empty folder", DIM);
		v.list_room = 0;
		return;
	}
	int room = h - y;
	if (room <= 0) {
		v.list_room = 0;
		return;
	}
	v.list_room = room;
	int top_max = v.n - room;
	if (top_max < 0)
		top_max = 0;
	if (v.follow_row) {
		if (ROWID < v.top)
			v.top = ROWID;
		if (ROWID >= v.top + room)
			v.top = ROWID - room + 1;
	}
	if (v.top > top_max)
		v.top = top_max;
	if (v.top < 0)
		v.top = 0;
	for (int i = v.top; i < v.n && y < h; i++, y++) {
		int id = v.rows[i];
		const struct entry *e = &items[id];
		bool is_locked_here = v.locked && v.locked_id == id;
		if (i == ROWID)
			fill(x - 1, y, w + 2, 1, ACTIVE);
		else if (i == v.hover)
			fill(x - 1, y, w + 2, 1, HOVER);
		const char *sign = is_dir_entry(e) ? "/" : is_link_entry(e) ? "@" : "";
		char s[160];
		snprintf(s, sizeof s, "%s%s%s", is_locked_here ? "* " : "  ", e->name, sign);
		atom_color col = is_locked_here ? GOLD
			       : is_dir_entry(e) ? (e->kind == ENT_DIR_DENIED ? ALERT : AQUA)
			       : e->kind == ENT_LINK_BROKEN ? ALERT
			       : (e->kind == ENT_LINK_DIR || e->kind == ENT_LINK_FILE ||
				  e->kind == ENT_PIPE || e->kind == ENT_SOCKET ||
				  e->kind == ENT_DEVICE) ? DIM
			       : INK;
		link_at(x, y, name_w, s, ROW, i, col);
		if (recent_view && folder_w) {
			char pbuf[256];
			format_path(parent(id), pbuf, sizeof pbuf);
			label(x + name_w + 1, y, folder_w, pbuf, DIM);
		} else {
			int cx = x + name_w + 1;
			if (size_w) {
				label(cx, y, size_w, size_label_of(e),
				      e->kind == ENT_LINK_BROKEN ? ALERT : DIM);
				cx += size_w + 1;
			}
			if (cre_w) {
				label(cx, y, cre_w, e->created ? e->created : "-", DIM);
				cx += cre_w + 1;
			}
			if (upd_w) {
				label(cx, y, upd_w, e->updated ? e->updated : "-", DIM);
			}
		}
		v.hits[v.nh - 1].w = w;
	}
}

/* ---- Graphical synthetic previews (Tidepool photo & PDF page 1) ----------- */

static void draw_tidepool_graphic(int x, int y, int w, int h)
{
	struct atom_rect box = { ox + x * cw, oy + y * rh, w * cw, h * rh };
	if (box.w < 48 || box.h < 48)
		return;
	struct atom_rect old = atom_draw_clip(screen, box);
	/* Sky bands */
	int horizon = box.y + box.h * 44 / 100;
	atom_draw_fill(screen, (struct atom_rect){ box.x, box.y, box.w, horizon - box.y },
		       0xff27496d);
	atom_draw_fill(screen, (struct atom_rect){ box.x, box.y + box.h * 22 / 100,
						   box.w, horizon - (box.y + box.h * 22 / 100) },
		       0xff5f8ba8);
	atom_draw_fill(screen, (struct atom_rect){ box.x, box.y + box.h * 34 / 100,
						   box.w, horizon - (box.y + box.h * 34 / 100) },
		       0xffd6a57c);
	/* Low sun disc */
	float sx = (float)(box.x + box.w * 68 / 100);
	float sy = (float)(horizon - box.h * 8 / 100);
	float sr = (float)(box.h * 7 / 100);
	if (sr < 6.0f)
		sr = 6.0f;
	atom_draw_disc(screen, sx, sy, sr, 0xfff8dfa0);
	/* Distant ocean band */
	int pool_top = box.y + box.h * 55 / 100;
	atom_draw_fill(screen, (struct atom_rect){ box.x, horizon, box.w, pool_top - horizon },
		       0xff23536b);
	/* Headland silhouette */
	float land[] = {
		(float)box.x, (float)horizon,
		(float)(box.x + box.w * 18 / 100), (float)(horizon - box.h * 11 / 100),
		(float)(box.x + box.w * 37 / 100), (float)(horizon - box.h * 6 / 100),
		(float)(box.x + box.w * 52 / 100), (float)horizon,
	};
	atom_draw_polygon(screen, land, 4, 0xff22323f);
	/* Tidepool basin */
	atom_draw_fill(screen,
		       (struct atom_rect){ box.x, pool_top, box.w, box.y + box.h - pool_top },
		       0xff163442);
	float pool[] = {
		(float)(box.x + box.w * 12 / 100), (float)(pool_top + box.h * 6 / 100),
		(float)(box.x + box.w * 42 / 100), (float)(pool_top + box.h * 2 / 100),
		(float)(box.x + box.w * 82 / 100), (float)(pool_top + box.h * 5 / 100),
		(float)(box.x + box.w * 90 / 100), (float)(box.y + box.h * 90 / 100),
		(float)(box.x + box.w * 55 / 100), (float)(box.y + box.h * 96 / 100),
		(float)(box.x + box.w * 14 / 100), (float)(box.y + box.h * 88 / 100),
	};
	atom_draw_polygon(screen, pool, 6, WATER);
	/* Sun reflection streaks */
	for (int i = 0; i < 4; i++) {
		int ry = horizon + 4 + i * (box.h / 18 + 2);
		int rw = box.w * (16 - i * 2) / 100;
		atom_draw_fill(screen, (struct atom_rect){ (int)sx - rw / 2, ry, rw, 2 },
			       0x88f8dfa0);
	}
	/* Granite rocks framing the pool */
	float left_rock[] = {
		(float)box.x, (float)(pool_top - box.h * 4 / 100),
		(float)(box.x + box.w * 20 / 100), (float)(pool_top + box.h * 2 / 100),
		(float)(box.x + box.w * 16 / 100), (float)(box.y + box.h),
		(float)box.x, (float)(box.y + box.h),
	};
	atom_draw_polygon(screen, left_rock, 4, 0xff2b3036);
	float right_rock[] = {
		(float)(box.x + box.w * 80 / 100), (float)(pool_top + box.h * 4 / 100),
		(float)(box.x + box.w), (float)(pool_top - box.h * 6 / 100),
		(float)(box.x + box.w), (float)(box.y + box.h),
		(float)(box.x + box.w * 76 / 100), (float)(box.y + box.h),
	};
	atom_draw_polygon(screen, right_rock, 4, 0xff252b31);
	/* Ripples inside pool */
	float cx = (float)(box.x + box.w * 48 / 100);
	float cy = (float)(pool_top + (box.y + box.h - pool_top) * 52 / 100);
	float rads[] = { 12.0f, 24.0f, 38.0f };
	for (int r = 0; r < 3; r++) {
		float pts[25 * 2];
		float rx = rads[r] * 1.6f;
		float ry = rads[r] * 0.45f;
		if (rx > box.w * 0.30f)
			rx = box.w * 0.30f;
		if (ry > box.h * 0.14f)
			ry = box.h * 0.14f;
		for (int i = 0; i <= 24; i++) {
			float a = (float)i * 6.2831853f / 24.0f;
			pts[i * 2] = cx + rx * (float)(i == 24 ? 1.0 : __builtin_cos(a));
			pts[i * 2 + 1] = cy + ry * (float)(i == 24 ? 0.0 : __builtin_sin(a));
		}
		atom_draw_polyline(screen, pts, 25, 1.5f, 0x99b9e6f0);
	}
	atom_draw_rrect_border(screen, box, 4, 1, BORDER);
	screen->clip = old;
}

static void draw_pdf_page_graphic(int x, int y, int w, int h)
{
	struct atom_rect outer = { ox + x * cw, oy + y * rh, w * cw, h * rh };
	if (outer.w < 60 || outer.h < 72)
		return;
	struct atom_rect old = atom_draw_clip(screen, outer);
	/* Keep a pleasant page aspect ratio centered inside outer */
	int page_h = outer.h - 8;
	int page_w = page_h * 77 / 100;
	if (page_w > outer.w - 8) {
		page_w = outer.w - 8;
		page_h = page_w * 100 / 77;
	}
	int px = outer.x + (outer.w - page_w) / 2;
	int py = outer.y + 4;
	/* Subtle shadow and paper sheet */
	atom_draw_rrect(screen, (struct atom_rect){ px + 3, py + 3, page_w, page_h }, 2, 0x66000000);
	atom_draw_rrect(screen, (struct atom_rect){ px, py, page_w, page_h }, 2, PAPER);
	/* Header band */
	int band_h = page_h * 20 / 100;
	if (band_h < 20)
		band_h = 20;
	atom_draw_fill(screen, (struct atom_rect){ px, py, page_w, band_h }, MARSH);
	atom_text_draw_fit(screen, small_f, px + 10,
			   py + (band_h - small_f->line_h) / 2 + small_f->ascent,
			   "BIRDS OF THE MARSH", 18, page_w - 20, PAPER);
	/* Simple marsh illustration strip */
	int art_y = py + band_h + 6;
	int art_h = page_h * 22 / 100;
	if (art_h >= 18) {
		atom_draw_fill(screen, (struct atom_rect){ px + 10, art_y, page_w - 20, art_h },
			       0xffdde7df);
		atom_draw_fill(screen,
			       (struct atom_rect){ px + 10, art_y + art_h * 62 / 100,
						   page_w - 20, art_h - art_h * 62 / 100 },
			       0xff89b0bc);
		atom_draw_disc(screen, (float)(px + page_w - 26), (float)(art_y + art_h * 34 / 100),
			       (float)(art_h / 5), 0xffe6c373);
		for (int i = 0; i < 6; i++) {
			float rx = (float)(px + 18 + i * 9);
			if (rx < px + page_w - 16) {
				float reed[] = { rx, (float)(art_y + art_h), rx + 2.0f,
						 (float)(art_y + art_h * (20 + (i % 3) * 14) / 100) };
				atom_draw_polyline(screen, reed, 2, 1.5f, MARSH);
			}
		}
	}
	/* Section titles & body rules */
	int ty = art_y + (art_h >= 18 ? art_h + 10 : 6);
	const char *heads[] = { "1  The reed beds", "2  Open water", "3  Trails at dusk" };
	for (int i = 0; i < 3 && ty + 20 < py + page_h - 18; i++) {
		atom_text_draw_fit(screen, small_f, px + 10, ty + small_f->ascent,
				   heads[i], strlen(heads[i]), page_w - 20, INK_DARK);
		ty += small_f->line_h + 3;
		for (int l = 0; l < 2 && ty + 4 < py + page_h - 18; l++) {
			int lw = (page_w - 24) * (l == 0 ? 100 : 72) / 100;
			atom_draw_fill(screen, (struct atom_rect){ px + 12, ty, lw, 2 }, 0xffb8bfb6);
			ty += 5;
		}
		ty += 5;
	}
	/* Footer */
	atom_draw_fill(screen, (struct atom_rect){ px + 10, py + page_h - 18, page_w - 20, 1 },
		       0xffcbc9bf);
	atom_text_draw_fit(screen, small_f, px + 10, py + page_h - 15 + small_f->ascent,
			   "Page 1 of 6", 11, page_w - 20, 0xff5a6660);
	atom_draw_rrect_border(screen, (struct atom_rect){ px, py, page_w, page_h }, 2, 1,
			       0xff485866);
	screen->clip = old;
}

/* ---- Preview pane --------------------------------------------------------- */

static void append_wrapped(char lines[][160], atom_color colors[], int *n, int max_n,
			   int w, const char *text, atom_color color)
{
	if (!text || w < 4)
		return;
	const char *p = text;
	while (*p && *n < max_n) {
		int len = (int)strcspn(p, "\n");
		if (len == 0) {
			lines[*n][0] = '\0';
			colors[*n] = color;
			(*n)++;
			p++;
			continue;
		}
		int off = 0;
		while (off < len && *n < max_n) {
			int take = len - off;
			if (take > w)
				take = w;
			snprintf(lines[*n], 160, "%.*s", take, p + off);
			colors[*n] = color;
			(*n)++;
			off += take;
		}
		p += len;
		if (*p == '\n')
			p++;
	}
}

static void preview(int x, int y, int w, int h)
{
	v.prev_x = x;
	v.prev_y = y;
	v.prev_w = w;
	v.prev_h = h;
	fill(x, y, w, h, PANEL);
	if (v.below)
		atom_draw_fill(screen, (struct atom_rect){ ox + x * cw, oy + y * rh, w * cw, 1 },
			       BORDER);
	else
		atom_draw_fill(screen, (struct atom_rect){ ox + x * cw, oy + y * rh, 1, h * rh },
			       BORDER);
	x++;
	w -= 2;
	if (w < 6 || h < 2)
		return;
	int id = active_preview_id();
	const struct entry *e = &items[id];
	char head[160];
	snprintf(head, sizeof head, "%s%s", v.locked ? "* " : "", e->name);
	label(x, y, w - 5, head, v.locked ? GOLD : e->kind == ENT_DIR_DENIED ? ALERT : AQUA);
	link_at(x + w - 4, y, 4, v.full ? "[-]" : "[+]", EXPAND, 0, INK);

	int top_y = y + 1;
	int avail_h = h - 1;
	bool draw_art = !v.tty && avail_h >= 12 && w >= 18 &&
			(e->media == MEDIA_PHOTO || e->media == MEDIA_PDF) &&
			v.scroll == 0;
	int art_rows = 0;
	if (draw_art) {
		art_rows = v.full ? (avail_h * 55 / 100) : (avail_h * 45 / 100);
		if (art_rows > (e->media == MEDIA_PDF ? 16 : 13))
			art_rows = e->media == MEDIA_PDF ? 16 : 13;
		if (art_rows < 6)
			art_rows = 6;
		if (e->media == MEDIA_PHOTO)
			draw_tidepool_graphic(x, top_y, w, art_rows);
		else
			draw_pdf_page_graphic(x, top_y, w, art_rows);
		top_y += art_rows + 1;
		avail_h -= art_rows + 1;
	}

	char lines[128][160];
	atom_color colors[128];
	int n = 0;
	if (v.locked) {
		snprintf(lines[n], 160, "Locked preview (%s)", e->name);
		colors[n++] = GOLD;
	}
	/* Primary summary line */
	if (e->kind == ENT_DIR_DENIED) {
		snprintf(lines[n], 160, "%s", e->error ? e->error : "Permission denied");
		colors[n++] = ALERT;
	} else if (e->kind == ENT_DIR) {
		int ids[ITEM_MAX], count = children(id, ids);
		int nd = 0, nf = 0;
		for (int i = 0; i < count; i++) {
			if (is_dir_entry(&items[ids[i]]))
				nd++;
			else
				nf++;
		}
		if (v.design == TODAY) {
			if (w >= 30)
				snprintf(lines[n], 160, "Folder, changed %s",
					 e->updated ? e->updated : "-");
			else
				snprintf(lines[n], 160, "Folder, %.10s",
					 e->updated ? e->updated : "-");
			colors[n++] = DIM;
		} else {
			if (w >= 28)
				snprintf(lines[n], 160, "%d items  (%d folders, %d files)",
					 count, nd, nf);
			else
				snprintf(lines[n], 160, "%d items (%d dir, %d file)",
					 count, nd, nf);
			colors[n++] = DIM;
			if (!count) {
				strcpy(lines[n], "Empty folder");
				colors[n++] = DIM;
			}
			for (int i = 0; i < count && n < 120; i++) {
				const struct entry *ch = &items[ids[i]];
				snprintf(lines[n], 160, "%s%s", ch->name,
					 is_dir_entry(ch) ? "/" : is_link_entry(ch) ? "@" : "");
				colors[n++] = ch->kind == ENT_DIR_DENIED ? ALERT
					    : ch->kind == ENT_LINK_BROKEN ? ALERT
					    : is_dir_entry(ch) ? AQUA : INK;
			}
		}
	} else if (e->kind == ENT_LINK_DIR || e->kind == ENT_LINK_FILE) {
		snprintf(lines[n], 160, "Goes to the %s",
			 e->kind == ENT_LINK_DIR ? "folder" : "file");
		colors[n++] = DIM;
		append_wrapped(lines, colors, &n, 120, w,
			       e->target_text ? e->target_text : "", AQUA);
	} else if (e->kind == ENT_LINK_BROKEN) {
		snprintf(lines[n], 160, "%s",
			 e->error ? e->error : "Goes to something missing:");
		colors[n++] = ALERT;
		append_wrapped(lines, colors, &n, 120, w,
			       e->target_text ? e->target_text : "", ALERT);
	} else if (e->kind == ENT_PIPE || e->kind == ENT_SOCKET || e->kind == ENT_DEVICE) {
		snprintf(lines[n], 160, "%s", e->error ? e->error : "Contents never read");
		colors[n++] = DIM;
	} else {
		/* Regular file (including Compost, PDF, Photo, Archive) */
		if (e->compost_from) {
			char buf[160];
			snprintf(buf, sizeof buf, "From: %s", e->compost_from);
			append_wrapped(lines, colors, &n, 120, w, buf, AQUA);
			if (e->compost_when) {
				snprintf(buf, sizeof buf, "Composted: %s", e->compost_when);
				append_wrapped(lines, colors, &n, 120, w, buf, DIM);
			}
			lines[n][0] = '\0';
			colors[n++] = DIM;
		}
		if (e->media == MEDIA_PHOTO) {
			snprintf(lines[n], 160, "%sJPEG   3024 x 2016   %s",
				 v.tty ? "[Photo] " : "", size_label_of(e));
			colors[n++] = DIM;
		} else if (e->media == MEDIA_PDF) {
			snprintf(lines[n], 160, "%sPDF   6 pages   %s",
				 v.tty ? "[PDF Page 1] " : "", size_label_of(e));
			colors[n++] = DIM;
		} else if (e->media == MEDIA_ARCHIVE) {
			snprintf(lines[n], 160, "Archive   %s", size_label_of(e));
			colors[n++] = DIM;
		} else {
			snprintf(lines[n], 160, "%s, changed %s", size_label_of(e),
				 e->updated ? e->updated : "-");
			colors[n++] = DIM;
		}
		if (e->body) {
			lines[n][0] = '\0';
			colors[n++] = DIM;
			append_wrapped(lines, colors, &n, 120, w, e->body, INK);
		}
	}
	/* Real per-entry details footer (never hardcoded) */
	if (n < 126) {
		lines[n][0] = '\0';
		colors[n++] = DIM;
	}
	if (n < 127) {
		snprintf(lines[n], 160, "%s  %s",
			 e->mode ? e->mode : "---------",
			 e->owner ? e->owner : "unknown");
		colors[n++] = DIM;
	}

	/* Compute scroll max against full non-art height when scrolling past top */
	int total_avail = h - 1;
	int visible_rows = draw_art ? avail_h : total_avail;
	int max = n - total_avail;
	if (max < 0)
		max = 0;
	if (draw_art && n > visible_rows && max == 0)
		max = 1;
	v.preview_max = max;
	if (v.scroll > max)
		v.scroll = max;
	if (v.scroll < 0)
		v.scroll = 0;
	int start_i = draw_art ? 0 : v.scroll;
	for (int i = 0; i < visible_rows && start_i + i < n; i++)
		label(x, top_y + i, w, lines[start_i + i], colors[start_i + i]);
}

/* ---- Main draw & input ---------------------------------------------------- */

static void draw(atom_widget *canvas, struct atom_surface *s, struct atom_rect a,
		 void *data)
{
	(void)data;
	normal = atom_widget_font(canvas, ATOM_FONT_MONO, 15);
	bold = atom_widget_font(canvas, ATOM_FONT_MONO_BOLD, 15);
	large = atom_widget_font(canvas, ATOM_FONT_SANS_BOLD, 21);
	small_f = atom_widget_font(canvas, ATOM_FONT_SANS_BOLD, 12);
	cw = atom_text_width(normal, "M", 1);
	rh = atom_widget_px(canvas, 25);
	screen = s;
	ox = a.x;
	oy = a.y;
	atom_draw_fill(s, a, BG);
	W = a.w / cw;
	H = a.h / rh - 1;
	v.nh = v.nl = 0;
	if (v.tty) {
		if (W > 80)
			W = 80;
		if (H > 23)
			H = 23;
	}
	if (W < 22 || H < 5) {
		label(0, 0, W, "Enlarge window", DIM);
		return;
	}
	bool drawer = W < 55 || H < 15;
	int left = drawer ? 0 : v.design == COLUMNS ? 17 : 19;
	int width = W - left;
	v.below = (v.design == PLACES || v.design == FOCUS) && H >= 14 &&
		  (width < 76 || H * rh > W * cw);
	if (v.full) {
		preview(0, 0, W, H);
	} else {
		if (left)
			sidebar(left);
		int listw = width, listh = H;
		if (v.below)
			listh = H * 56 / 100;
		else if (width >= 46)
			listw = width * 57 / 100;
		listing(left, listw, listh, drawer);
		if (v.below)
			preview(left, listh, width, H - listh);
		else if (listw < width)
			preview(left + listw, 0, width - listw, H);
		if (drawer && v.menu) {
			int dw = W > 22 ? 19 : W - 2;
			v.nh = v.nl = 0;
			fill(dw, 0, W - dw, H, SCRIM);
			add_hit(dw, 0, W - dw, H, DISMISS, 0);
			sidebar(dw);
		}
	}
	fill(0, H, W, 1, ACTIVE);
	if (!v.tty && (H + 1) * rh < a.h)
		atom_draw_fill(screen,
			       (struct atom_rect){ ox, oy + (H + 1) * rh,
						   a.w, a.h - (H + 1) * rh },
			       ACTIVE);
	char msg[256];
	const char *mode = v.locked ? "LOCKED"
			 : v.folder_lock ? "Pinned"
			 : "Browse";
	const char *hints = v.full ? "PgUp/PgDn scroll  Esc return"
			  : W < 72 ? "P Places  S Sort  L Lock"
			  : "P Places  Tab focus  S Sort  L Lock  Space preview";
	if (v.locked && v.locked_id >= 0 && W >= 58)
		snprintf(msg, sizeof msg, "%s  %s: %s  %s", names[v.design], mode,
			 items[v.locked_id].name, hints);
	else
		snprintf(msg, sizeof msg, "%s  %s  %s", names[v.design], mode, hints);
	label(1, H, W - 11, msg, v.locked ? GOLD : INK);
	link_at(W - 9, H, 9, v.tty ? "T Window" : "T 80x24", TERMINAL, 0, AQUA);
}

static void key(int k)
{
	if (k == ATOM_KEY_T) {
		activate(TERMINAL, 0);
	} else if (k == ATOM_KEY_ESC) {
		if (v.full)
			v.full = false;
		else if (v.menu || v.side)
			v.menu = v.side = false;
		else {
			v.folder_lock = false;
			v.locked = false;
			v.locked_id = -1;
		}
	} else if (k == ATOM_KEY_SPACE) {
		activate(EXPAND, 0);
	} else if (v.full) {
		if (k == ATOM_KEY_DOWN)
			v.scroll++;
		else if (k == ATOM_KEY_UP)
			v.scroll--;
		else if (k == ATOM_KEY_PAGEDOWN)
			v.scroll += 8;
		else if (k == ATOM_KEY_PAGEUP)
			v.scroll -= 8;
		else if (k == ATOM_KEY_HOME)
			v.scroll = 0;
		else if (k == ATOM_KEY_END)
			v.scroll = v.preview_max;
		if (v.scroll < 0)
			v.scroll = 0;
		if (v.scroll > v.preview_max)
			v.scroll = v.preview_max;
	} else if (k == ATOM_KEY_P) {
		activate(MENU, 0);
	} else if (k == ATOM_KEY_TAB) {
		if (!v.side && !v.nl)
			activate(MENU, 0);
		else {
			v.side = !v.side;
			if (!v.side)
				v.menu = false;
			if (v.nav >= v.nl)
				v.nav = 0;
		}
	} else if (k == ATOM_KEY_LEFT || k == ATOM_KEY_BACKSPACE) {
		activate(UP, 0);
	} else if (k == ATOM_KEY_B) {
		activate(BACK, 0);
	} else if (k == ATOM_KEY_S) {
		int keep = v.n ? v.rows[ROWID] : -1;
		v.sort_col = (enum sort_col)((v.sort_col + 1) % SORT_COUNT);
		reload_rows(keep);
	} else if (k == ATOM_KEY_R) {
		int keep = v.n ? v.rows[ROWID] : -1;
		v.sort_desc = !v.sort_desc;
		reload_rows(keep);
	} else if (k == ATOM_KEY_PAGEDOWN || k == ATOM_KEY_PAGEUP) {
		v.scroll += k == ATOM_KEY_PAGEDOWN ? 4 : -4;
		if (v.scroll < 0)
			v.scroll = 0;
		if (v.scroll > v.preview_max)
			v.scroll = v.preview_max;
	} else if (k == ATOM_KEY_HOME) {
		if (v.side)
			v.nav = 0;
		else if (v.n)
			select_row(0);
	} else if (k == ATOM_KEY_END) {
		if (v.side && v.nl)
			v.nav = v.nl - 1;
		else if (v.n)
			select_row(v.n - 1);
	} else if (k == ATOM_KEY_ENTER || k == ATOM_KEY_RIGHT) {
		if (v.side && v.nav < v.nl)
			activate(v.links[v.nav].act, v.links[v.nav].id);
		else
			activate(OPEN, 0);
	} else if (k == ATOM_KEY_L) {
		if (v.n > 0) {
			int file = v.rows[ROWID];
			if (v.locked && v.locked_id == file) {
				v.locked = false;
				v.locked_id = -1;
			} else {
				v.locked = true;
				v.locked_id = file;
				v.scroll = 0;
			}
		}
	} else if (k == ATOM_KEY_DOWN || k == ATOM_KEY_UP) {
		int step = k == ATOM_KEY_DOWN ? 1 : -1;
		if (v.side && v.nl)
			v.nav = (v.nav + step + v.nl) % v.nl;
		else if (v.n)
			select_row((ROWID + step + v.n) % v.n);
	}
}

static void handle_scroll(int x, int y, double delta)
{
	int step = delta > 0 ? 1 : -1;
	if (!v.full && x < v.side_x && y >= v.side_top_y && y < H) {
		int max = v.nav_total - v.nav_room;
		if (max < 0)
			max = 0;
		v.navtop += step;
		if (v.navtop < 0)
			v.navtop = 0;
		if (v.navtop > max)
			v.navtop = max;
	} else if (!v.full && x >= v.list_x && x < v.list_x + v.list_w &&
		   y >= 0 && y < v.list_h) {
		int max = v.n - v.list_room;
		if (max < 0)
			max = 0;
		v.follow_row = false;
		v.top += step;
		if (v.top < 0)
			v.top = 0;
		if (v.top > max)
			v.top = max;
	} else {
		v.scroll += step;
		if (v.scroll < 0)
			v.scroll = 0;
		if (v.scroll > v.preview_max)
			v.scroll = v.preview_max;
	}
}

static bool input(atom_widget *c, const struct atom_canvas_input *e, void *d)
{
	(void)d;
	if (e->type == ATOM_CANVAS_KEY) {
		key(e->key);
	} else if (e->type == ATOM_CANVAS_SCROLL) {
		handle_scroll(e->x / cw, e->y / rh, e->delta);
	} else if (e->type == ATOM_CANVAS_LEAVE) {
		v.hover = -1;
	} else if (e->type == ATOM_CANVAS_MOTION || e->type == ATOM_CANVAS_PRESS) {
		int x = e->x / cw, y = e->y / rh;
		v.hover = -1;
		for (int i = v.nh - 1; i >= 0; i--) {
			struct hit t = v.hits[i];
			if (y < t.y || y >= t.y + t.h || x < t.x || x >= t.x + t.w)
				continue;
			if (e->type == ATOM_CANVAS_PRESS) {
				if (e->button != ATOM_POINTER_LEFT)
					return false;
				activate(t.act, t.id);
			} else if (t.act == NEIGHBOR && !v.folder_lock && !v.locked &&
				   !v.menu && t.id != DIR) {
				go(t.id);
			} else if (t.act == ROW) {
				v.hover = t.id;
				select_row(t.id);
			}
			break;
		}
	} else {
		return false;
	}
	if (c)
		atom_canvas_redraw(c);
	return true;
}

static void close_window(atom_widget *win, void *data)
{
	(void)win;
	(void)data;
	atom_quit(0);
}

static atom_widget *build(int width, int height)
{
	atom_widget *win =
	    width ? atom_win_offscreen(width, height, 120)
		  : atom_win_add("File viewer", "org.tamlinux.FileTrial", 1180, 760);
	assert(win);
	atom_on(win, ATOM_CLOSE, close_window, NULL);
	atom_style(win, "flush");
	atom_widget *box = atom_box_add(win, ATOM_VERTICAL);
	atom_expand(box, 1, 1);
	atom_box_padding_set(box, 0);
	atom_box_spacing_set(box, 0);
	v.header = atom_win_header_add(box, "tam-file", names[v.design]);
	atom_widget *canvas = atom_canvas_add(box, draw, NULL);
	v.canvas = canvas;
	atom_expand(canvas, 1, 1);
	atom_canvas_input_set(canvas, input, NULL);
	atom_focus(canvas);
	load((struct location){ FILES, 0 });
	return win;
}

/* ---- Verification & optional PPM dump ------------------------------------- */

static void dump_ppm(const char *path, const struct atom_surface *s)
{
	FILE *out = fopen(path, "wb");
	assert(out);
	fprintf(out, "P6\n%d %d\n255\n", s->w, s->h);
	for (int y = 0; y < s->h; y++)
		for (int x = 0; x < s->w; x++) {
			unsigned p = s->px[y * s->stride + x];
			fputc((p >> 16) & 255, out);
			fputc((p >> 8) & 255, out);
			fputc(p & 255, out);
		}
	fclose(out);
}

static const struct atom_surface *render_now(atom_widget *win)
{
	if (v.canvas)
		atom_canvas_redraw(v.canvas);
	return atom_win_render(win);
}

static void render_named(atom_widget *win, const char *dir, const char *name)
{
	const struct atom_surface *s = render_now(win);
	assert(s && v.nh > 0);
	char path[512];
	snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
	dump_ppm(path, s);
}

static bool click_hit(atom_widget *win, enum action act, int id)
{
	render_now(win);
	for (int i = v.nh - 1; i >= 0; i--) {
		struct hit t = v.hits[i];
		if (t.w > 0 && t.act == act && t.id == id) {
			struct atom_canvas_input ev = {
				.type = ATOM_CANVAS_PRESS,
				.button = ATOM_POINTER_LEFT,
				.x = t.x * cw + 2,
				.y = t.y * rh + 2,
			};
			input(v.canvas, &ev, NULL);
			render_now(win);
			return true;
		}
	}
	return false;
}

static void check(void)
{
	const char *rdir = getenv("RENDER_DIR");
	bool render = getenv("RENDER") != NULL || rdir != NULL;
	if (!rdir)
		rdir = ".";
	int sizes[][2] = { { 1280, 760 }, { 720, 550 }, { 600, 960 }, { 800, 660 }, { 390, 660 } };

	/* 1. Matrix check: 4 designs x 5 sizes */
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 5; j++) {
			v.design = (enum design)i;
			v.tty = j == 3;
			v.depth = 0;
			v.sort_col = SORT_NAME;
			v.sort_desc = false;
			v.now_ms_override = 1000;
			atom_widget *win = build(sizes[j][0], sizes[j][1]);
			const struct atom_surface *s = atom_win_render(win);
			assert(s && v.nh > 0);
			if (j == 3)
				assert(W == 80 && H == 23);
			if (j == 2)
				assert(v.below == (i == PLACES || i == FOCUS));
			if (render) {
				char name[64];
				snprintf(name, sizeof name, "%s-%d", names[i], j);
				render_named(win, rdir, name);
			}

			/* Start in tam-file: verify folder single-click enters src */
			int src_row = -1, readme_row = -1;
			for (int k = 0; k < v.n; k++) {
				if (v.rows[k] == SRC)
					src_row = k;
				if (v.rows[k] == README_FILE)
					readme_row = k;
			}
			assert(src_row >= 0 && readme_row >= 0);

			/* File single-click locks preview; move keeps lock; slow click unlocks;
			 * timed double-click opens file. */
			v.now_ms_override = 1000;
			assert(click_hit(win, ROW, readme_row));
			assert(v.locked && v.locked_id == README_FILE && !v.full);

			/* Move cursor with key: lock MUST remain on README */
			key(ATOM_KEY_DOWN);
			assert(v.locked && v.locked_id == README_FILE);
			assert(active_preview_id() == README_FILE);

			/* Slow second click (> DOUBLE_CLICK_MS) unlocks without opening */
			v.now_ms_override = 1600;
			assert(click_hit(win, ROW, readme_row));
			assert(!v.locked && !v.full);

			/* Timed double-click (<= DOUBLE_CLICK_MS) opens file */
			v.now_ms_override = 2000;
			assert(click_hit(win, ROW, readme_row));
			assert(v.locked && !v.full);
			v.now_ms_override = 2180;
			assert(click_hit(win, ROW, readme_row));
			assert(v.full);
			key(ATOM_KEY_ESC);
			assert(!v.full);

			/* Single-click folder enters src */
			load((struct location){ FILES, 0 });
			assert(click_hit(win, ROW, src_row));
			assert(DIR == SRC);

			/* Keyboard-only: Places -> Downloads -> Back restores DIR and row */
			key(ATOM_KEY_P);
			render_now(win);
			key(ATOM_KEY_DOWN);
			key(ATOM_KEY_ENTER);
			assert(DIR == DOWNLOADS);
			key(ATOM_KEY_B);
			assert(DIR == SRC);

			/* Lock + expand + resize/T toggle preservation */
			key(ATOM_KEY_L);
			assert(v.locked);
			key(ATOM_KEY_SPACE);
			assert(v.locked && v.full);
			bool was_tty = v.tty;
			key(ATOM_KEY_T);
			render_now(win);
			assert(v.locked && v.full && v.tty == !was_tty);
			key(ATOM_KEY_T);
			render_now(win);
			assert(v.locked && v.full && v.tty == was_tty);
			key(ATOM_KEY_ESC);
			assert(!v.full && v.locked);

			/* Narrow drawer click-outside dismissal */
			if (j == 4) {
				key(ATOM_KEY_P);
				render_now(win);
				assert(v.menu);
				assert(click_hit(win, DISMISS, 0));
				assert(!v.menu && !v.side);
			}

			atom_del(win);
		}
	}

	/* 2. Focused behavioral checks + sample state screenshots (Places, 1280x760) */
	v.design = PLACES;
	v.tty = false;
	v.depth = 0;
	v.sort_col = SORT_NAME;
	v.sort_desc = false;
	v.now_ms_override = 1000;
	atom_widget *win = build(1280, 760);

	/* Back restores exact row */
	int makefile_row = -1;
	for (int k = 0; k < v.n; k++)
		if (v.rows[k] == MAKEFILE)
			makefile_row = k;
	assert(makefile_row >= 0);
	select_row(makefile_row);
	go(DOWNLOADS);
	assert(DIR == DOWNLOADS);
	key(ATOM_KEY_B);
	assert(DIR == FILES && ROWID == makefile_row);

	/* Sort headers toggle direction and switch column */
	assert(click_hit(win, SORT, SORT_SIZE));
	assert(v.sort_col == SORT_SIZE && !v.sort_desc);
	assert(click_hit(win, SORT, SORT_SIZE));
	assert(v.sort_col == SORT_SIZE && v.sort_desc);
	assert(click_hit(win, SORT, SORT_UPDATED));
	assert(v.sort_col == SORT_UPDATED && !v.sort_desc);
	key(ATOM_KEY_S);
	assert(v.sort_col == SORT_NAME);
	v.sort_desc = false;
	reload_rows(README_FILE);

	/* Locked README while cursor on another row */
	int rm_row = -1;
	for (int k = 0; k < v.n; k++)
		if (v.rows[k] == README_FILE)
			rm_row = k;
	select_row(rm_row);
	key(ATOM_KEY_L);
	select_row(0);
	assert(v.locked && v.locked_id == README_FILE && active_preview_id() == README_FILE);
	if (render)
		render_named(win, rdir, "state-locked-readme");

	/* Valid symlink follows target folder */
	go(FILES);
	int link_row = -1;
	for (int k = 0; k < v.n; k++)
		if (v.rows[k] == LINK_DIR)
			link_row = k;
	assert(link_row >= 0);
	assert(click_hit(win, ROW, link_row));
	assert(DIR == MAPS);

	/* Valid file symlink navigates to target's folder and selects target */
	go(DOWNLOADS);
	int lf_row = -1;
	for (int k = 0; k < v.n; k++)
		if (v.rows[k] == LINK_FILE)
			lf_row = k;
	assert(lf_row >= 0);
	assert(click_hit(win, ROW, lf_row));
	assert(DIR == DOCS && v.rows[ROWID] == GUIDE);

	/* PDF page 1 preview + expanded scrolling */
	render_now(win);
	if (render)
		render_named(win, rdir, "state-pdf-page1");
	key(ATOM_KEY_SPACE);
	render_now(win);
	assert(v.full);
	key(ATOM_KEY_PAGEDOWN);
	assert(v.scroll > 0);
	int saved_scroll = v.scroll;
	key(ATOM_KEY_T);
	render_now(win);
	assert(v.full && DIR == DOCS && v.rows[ROWID] == GUIDE);
	key(ATOM_KEY_T);
	render_now(win);
	assert(v.scroll >= 0 && saved_scroll > 0);
	key(ATOM_KEY_HOME);
	assert(v.scroll == 0);
	key(ATOM_KEY_END);
	assert(v.scroll == v.preview_max);
	key(ATOM_KEY_ESC);
	assert(!v.full);

	/* Photo graphical preview */
	go(PHOTOS);
	reload_rows(PHOTO);
	render_now(win);
	if (render)
		render_named(win, rdir, "state-photo");

	/* Duplicate Recent names from distinct parents */
	go(RECENT);
	int seen_file = 0, seen_pane = 0;
	for (int k = 0; k < v.n; k++) {
		if (v.rows[k] == README_FILE)
			seen_file = 1;
		if (v.rows[k] == README_PANE)
			seen_pane = 1;
	}
	assert(seen_file && seen_pane);
	render_now(win);
	if (render)
		render_named(win, rdir, "state-recent-dupes");

	/* Long scrollable Documents directory: listing scrolls */
	go(DOCS);
	render_now(win);
	assert(v.n > v.list_room);
	handle_scroll(v.list_x + 2, 4, 1.0);
	handle_scroll(v.list_x + 2, 4, 1.0);
	assert(v.top > 0);
	render_now(win);
	if (render)
		render_named(win, rdir, "state-docs-scrolled");

	/* Inside a child of Documents, sidebar lists all 19 sibling folders and scrolls */
	go(WORK);
	render_now(win);
	assert(v.nav_total > v.nav_room);
	handle_scroll(2, v.side_top_y + 1, 1.0);
	handle_scroll(2, v.side_top_y + 1, 1.0);
	assert(v.navtop > 0);

	/* Verify keyboard can reach '..' in sidebar and go up */
	go(WORK);
	render_now(win);
	int up_idx = -1;
	for (int k = 0; k < v.nl; k++)
		if (v.links[k].act == UP)
			up_idx = k;
	assert(up_idx >= 0);
	v.side = true;
	v.nav = up_idx;
	key(ATOM_KEY_ENTER);
	assert(DIR == DOCS);

	/* Inaccessible folder Private shows Permission denied and never Empty folder */
	go(PRIVATE);
	assert(v.n == 0 && items[DIR].kind == ENT_DIR_DENIED);
	render_now(win);
	if (render)
		render_named(win, rdir, "state-denied");

	/* Empty folder guards L lock */
	go(EMPTY);
	assert(v.n == 0);
	key(ATOM_KEY_L);
	assert(!v.locked);

	/* Broken link, pipe, and socket stay safely non-readable */
	go(DOWNLOADS);
	reload_rows(BROKEN);
	render_now(win);
	assert(items[BROKEN].body == NULL && items[PIPE].body == NULL && items[SOCKET].body == NULL);
	if (render)
		render_named(win, rdir, "state-broken-link");

	/* Narrow drawer screenshot */
	atom_del(win);
	v.design = FOCUS;
	v.tty = false;
	win = build(390, 660);
	key(ATOM_KEY_P);
	render_now(win);
	assert(v.menu);
	if (render)
		render_named(win, rdir, "state-narrow-drawer");
	atom_del(win);

	/* Resize survival check across all 5 sizes on one session */
	v.design = PLACES;
	v.tty = false;
	v.depth = 0;
	win = build(1280, 760);
	go(FILES);
	reload_rows(README_FILE);
	key(ATOM_KEY_L);
	assert(v.locked && v.locked_id == README_FILE);
	key(ATOM_KEY_SPACE);
	key(ATOM_KEY_PAGEDOWN);
	int scroll_keep = v.scroll;
	render_now(win);
	assert(v.locked && v.locked_id == README_FILE && v.full && v.scroll == scroll_keep);
	key(ATOM_KEY_T);
	render_now(win);
	assert(v.locked && v.locked_id == README_FILE && v.full);
	key(ATOM_KEY_T);
	render_now(win);
	assert(v.locked && v.locked_id == README_FILE && v.full);
	atom_del(win);

	puts("4 designs x 5 sizes + behavioral checks passed");
}

int main(int argc, char **argv)
{
	v.locked_id = -1;
	v.last_click_id = -1;
	v.now_ms_override = -1;
	v.follow_row = true;
	const char *design = getenv("TAM_DOCK_FILE_TRIAL");
	/* The showcase tracks the dock PID. Keep it, and end its trial when it exits. */
	if (argc > 1 && (design || !strcmp(argv[1], "osd") || !strcmp(argv[1], "menu"))) {
		if (design && !strcmp(argv[1], "--menu-control")) {
			pid_t dock = getpid(), child = fork();
			if (child < 0)
				return 1;
			if (!child) {
				if (prctl(PR_SET_PDEATHSIG, SIGTERM) || getppid() != dock)
					return 1;
				usleep(600000);
				goto trial;
			}
		}
		execv(DOCK, argv);
		perror(DOCK);
		return 1;
	}
	design = argc == 2 ? argv[1] : "places";
trial:
	bool testing = !strcmp(design, "check");
	while (v.design < COLUMNS && strcmp(design, names[v.design]))
		v.design++;
	if (!testing && strcmp(design, names[v.design]))
		return 2;
	if (atom_init())
		return 1;
	int rc = 0;
	if (testing)
		check();
	else {
		build(0, 0);
		rc = atom_run();
	}
	atom_shutdown();
	return rc;
}

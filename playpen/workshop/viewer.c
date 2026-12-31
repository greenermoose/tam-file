// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include "samples.h"
#include <assert.h>
#include <atom/font.h>
#include <atom/keys.h>
#include <atom/ui.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <unistd.h>

enum design { TODAY, PLACES, FOCUS, COLUMNS };
static const char *names[] = {"today", "places", "focus", "columns"};
static const int places[] = {HOME, DOWNLOADS, DOCS, RECENT, COMPOST, ROOT, CODE, PROJECT};
static const char *labels[] = {"Home ~",  "Downloads",	  "Documents", "Recent",
			       "Compost", "Filesystem /", "Code",      "tamlinux"};
static int recent[COUNT] = {NOTES, PHOTO, GUIDE, ARCHIVE}, nr = 4;
static int children(int dir, int *out)
{
	if (dir == RECENT) {
		memcpy(out, recent, nr * sizeof(int));
		return nr;
	}
	int n = 0;
	for (int pass = 0; pass < 2; pass++)
		for (int i = 0; i < COUNT; i++)
			if (items[i].parent == dir && !!items[i].body == pass)
				out[n++] = i;
	return n;
}
static void remember(int id)
{
	int i = 0;
	while (i < nr && recent[i] != id)
		i++;
	if (i == nr)
		nr++;
	memmove(recent + 1, recent, i * sizeof(int));
	recent[0] = id;
}

enum action { NONE, JUMP, NEIGHBOR, ROW, MENU, BACK, UP, EXPAND, TERMINAL, OPEN };
struct hit {
	int x, y, w;
	enum action act;
	int id;
};
struct location {
	int dir, row;
};
static struct {
	enum design design;
	struct location here, history[64];
	int depth, rows[COUNT], n, hover, nav, navtop, top, scroll;
	bool folder_lock, locked, side, menu, full, tty, below;
	struct hit hits[160], links[80];
	int nh, nl;
	atom_widget *header;
} v;
#define DIR v.here.dir
#define ROWID v.here.row
static int parent(int id) { return items[id].parent < 0 ? HOME : items[id].parent; }
static void load(struct location loc)
{
	v.here = loc;
	v.n = children(DIR, v.rows);
	if (ROWID < 0 || ROWID >= v.n)
		ROWID = 0;
	v.folder_lock = false;
	v.locked = v.menu = v.full = v.side = false;
	v.hover = -1;
	v.scroll = v.top = v.navtop = v.nav = 0;
	char path[512] = "";
	int stack[COUNT], n = 0;
	for (int i = DIR; i >= 0; i = items[i].parent) {
		stack[n++] = i;
		if (i == HOME)
			break;
	}
	while (n) {
		int i = stack[--n];
		strcat(path, items[i].name);
		if (n && i != ROOT)
			strcat(path, "/");
	}
	atom_win_header_subject_set(v.header, path);
}
static void go(int id)
{
	if (id == DIR) {
		v.menu = v.side = false;
		return;
	}
	if (v.depth == 64) {
		memmove(v.history, v.history + 1, 63 * sizeof *v.history);
		v.depth--;
	}
	v.history[v.depth++] = v.here;
	int list[COUNT], n = children(id, list), at = 0;
	for (int i = 0; i < n; i++)
		if (list[i] == DIR)
			at = i;
	load((struct location){id, at});
}
static void select_row(int i)
{
	if (i != ROWID)
		v.scroll = 0;
	ROWID = i;
	v.side = false;
}
static void activate(enum action a, int id)
{
	switch (a) {
	case BACK:
		if (v.depth)
			load(v.history[--v.depth]);
		break;
	case UP:
		go(parent(DIR));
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
	case ROW:
		v.locked = !(v.locked && ROWID == id);
		select_row(id);
		break;
	case OPEN:
		if (v.n) {
			int file = v.rows[ROWID];
			if (items[file].body) {
				if (DIR != COMPOST)
					remember(file);
				v.full = true;
				v.locked = true;
			} else
				go(file);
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

// Use a character grid for the same hit targets in the 80-column trial.
static struct atom_font *normal, *bold, *large;
static struct atom_surface *screen;
static int ox, oy, cw, rh, W, H;
#define BG 0xff161e28
#define PANEL 0xff1d2936
#define ACTIVE 0xff214d57
#define HOVER 0xff303e50
#define INK 0xffedf3f9
#define DIM 0xffa1b4c7
#define AQUA 0xff73dfca
#define GOLD 0xfff7c87a
static void fill(int x, int y, int w, int h, atom_color color)
{
	if (w > 0 && h > 0)
		atom_draw_fill(
		    screen, (struct atom_rect){ox + x * cw, oy + y * rh, w * cw, h * rh},
		    color);
}
static void label(int x, int y, int w, const char *s, atom_color color)
{
	if (w <= 0 || y < 0 || y > H)
		return;
	struct atom_font *f = color == AQUA || color == GOLD ? bold : normal;
	atom_text_draw_fit(screen, f, ox + x * cw,
			   oy + y * rh + (rh - f->line_h) / 2 + f->ascent, s, strlen(s),
			   w * cw, color);
}
static void link_at(int x, int y, int w, const char *s, enum action a, int id,
		    atom_color c)
{
	struct hit hit = {x, y, w, a, id};
	if (a == JUMP || a == NEIGHBOR) {
		if (v.side && v.nl == v.nav)
			fill(x, y, w, 1, HOVER);
		v.links[v.nl++] = hit;
	}
	v.hits[v.nh++] = hit;
	label(x, y, w, s, c);
}
static void sidebar(int w)
{
	fill(0, 0, w, H, PANEL);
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
		const char *shortcuts[] = {"~", "Down", "Docs", "Rec", "Bin", "/"};
		for (int i = 0; i < 6; i++)
			link_at(1 + (i % 3) * 5, i / 3, 5, shortcuts[i], JUMP, places[i],
				AQUA);
		y = 3;
	}
	if (v.design != TODAY)
		label(1, y++, w - 2, "FOLDERS", AQUA);
	int ids[COUNT], n = children(parent(DIR), ids);
	if (v.side && v.nav >= v.nl) {
		int room = H - y - (DIR != ROOT);
		if (room < 1)
			room = 1;
		if (v.nav - v.nl < v.navtop)
			v.navtop = v.nav - v.nl;
		if (v.nav - v.nl >= v.navtop + room)
			v.navtop = v.nav - v.nl - room + 1;
	}
	int first = y;
	y -= v.navtop;
	struct atom_rect old = atom_draw_clip(
	    screen, (struct atom_rect){ox, oy + first * rh, w * cw, (H - first) * rh});
	int start = v.nh;
	if (DIR != ROOT)
		link_at(1, y++, w - 2, "..", UP, 0, DIM);
	for (int i = 0; i < n; i++) {
		int id = ids[i];
		if (items[id].body)
			continue;
		if (id == DIR && y >= first)
			fill(0, y, w, 1, ACTIVE);
		link_at(1, y++, w - 1, items[id].name, NEIGHBOR, id,
			id == DIR ? AQUA : INK);
	}
	screen->clip = old;
	for (int i = start; i < v.nh; i++)
		if (v.hits[i].y < first)
			v.hits[i].w = 0;
}
static void crumbs(int x, int w, int y)
{
	int stack[COUNT], n = 0;
	for (int i = DIR; i >= 0; i = items[i].parent) {
		stack[n++] = i;
		if (i == HOME)
			break;
	}
	int used = 0, take = 0;
	while (take < n &&
	       (!take || used + (int)strlen(items[stack[take]].name) + 3 <= w - 4)) {
		used += strlen(items[stack[take++]].name) + 3;
	}
	if (take < n && w > 10) {
		label(x, y, 4, ".../", DIM);
		x += 4;
		w -= 4;
	}
	while (take) {
		int id = stack[--take];
		const char *s = items[id].name;
		int len = strlen(s);
		if (len > w)
			len = w;
		struct hit h = {x, y, len, JUMP, id};
		v.hits[v.nh++] = h;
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
static void listing(int x, int w, int h, bool drawer)
{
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
		} else
			crumbs(start + 6, w - (start + 6 - x), y);
		y++;
	}
	fill(x - 1, y, w + 2, 1, PANEL);
	label(x, y, w, "Name  ^", DIM);
	if (w >= 36)
		label(x + w - 12, y, 12, DIR == RECENT ? "Folder" : "Type", DIM);
	y++;
	if (!v.n)
		label(x, y, w, "Empty folder", DIM);
	int room = h - y;
	if (room <= 0)
		return;
	if (ROWID < v.top)
		v.top = ROWID;
	if (ROWID >= v.top + room)
		v.top = ROWID - room + 1;
	for (int i = v.top; i < v.n && y < h; i++, y++) {
		int id = v.rows[i];
		const struct entry *e = &items[id];
		if (i == ROWID)
			fill(x - 1, y, w + 2, 1, ACTIVE);
		else if (i == v.hover)
			fill(x - 1, y, w + 2, 1, HOVER);
		char s[128];
		snprintf(s, sizeof s, "%s%s%s", i == ROWID && v.locked ? "* " : "  ",
			 e->name, e->body ? "" : "/");
		link_at(x, y, w - (w >= 36 ? 13 : 0), s, ROW, i, e->body ? INK : AQUA);
		if (w >= 36)
			label(x + w - 12, y, 12,
			      DIR == RECENT ? items[parent(id)].name
			      : e->kind	    ? e->kind
					    : "Folder",
			      DIM);
		v.hits[v.nh - 1].w = w;
	}
}
static void preview(int x, int y, int w, int h)
{
	fill(x, y, w, h, PANEL);
	x++;
	w -= 2;
	int id = v.n ? v.rows[ROWID] : DIR;
	const struct entry *e = &items[id];
	label(x, y, w - 5, e->name, AQUA);
	link_at(x + w - 4, y, 4, v.full ? "[-]" : "[+]", EXPAND, 0, INK);
	char lines[64][160];
	int n = 0;
	if (!e->body) {
		int ids[COUNT], count = children(id, ids);
		if (v.design == TODAY)
			strcpy(lines[n++], "Folder");
		else {
			snprintf(lines[n++], 160, "%d items   /   Today", count);
			if (!count)
				strcpy(lines[n++], "Empty folder");
			for (int i = 0; i < count; i++) {
				const struct entry *child = &items[ids[i]];
				snprintf(lines[n++], 160, "%s%s", child->name,
					 child->body ? "" : "/");
			}
		}
	} else {
		snprintf(lines[n++], 160, "%s", e->kind);
		const char *p = e->body;
		while (*p && n < 62) {
			int len = strcspn(p, "\n");
			if (len > w)
				len = w;
			snprintf(lines[n++], 160, "%.*s", len, p);
			p += len;
			if (*p == '\n')
				p++;
		}
	}
	strcpy(lines[n++], "fred   /   read, write");
	int max = n - h + 1;
	if (max < 0)
		max = 0;
	if (v.scroll > max)
		v.scroll = max;
	if (v.scroll < 0)
		v.scroll = 0;
	for (int i = v.scroll; i < n && i - v.scroll < h - 1; i++)
		label(x, y + 1 + i - v.scroll, w, lines[i],
		      i == 0 || i == n - 1 ? DIM : INK);
}

static void draw(atom_widget *canvas, struct atom_surface *s, struct atom_rect a,
		 void *data)
{
	(void)data;
	normal = atom_widget_font(canvas, ATOM_FONT_MONO, 15);
	bold = atom_widget_font(canvas, ATOM_FONT_MONO_BOLD, 15);
	large = atom_widget_font(canvas, ATOM_FONT_SANS_BOLD, 21);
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
	if (v.full)
		preview(0, 0, W, H);
	else {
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
			v.nh = 0;
			sidebar(19);
		}
	}
	fill(0, H, W, 1, ACTIVE);
	char msg[256];
	snprintf(msg, sizeof msg, "%s  %s  %s", names[v.design],
		 v.locked	 ? "LOCKED"
		 : v.folder_lock ? "Pinned"
				 : "Browse",
		 v.full	  ? "Esc return"
		 : W < 65 ? "P Places  L Lock"
			  : "P Places   Tab focus   Enter open   Space preview");
	label(1, H, W - 10, msg, v.locked ? GOLD : INK);
	link_at(W - 9, H, 9, v.tty ? "T Window" : "T 80x24", TERMINAL, 0, AQUA);
}
static void key(int k)
{
	if (k == ATOM_KEY_T)
		activate(TERMINAL, 0);
	else if (k == ATOM_KEY_ESC) {
		if (v.full)
			v.full = false;
		else if (v.menu || v.side)
			v.menu = v.side = false;
		else
			v.folder_lock = v.locked = false;
	} else if (k == ATOM_KEY_SPACE)
		activate(EXPAND, 0);
	else if (v.full)
		v.scroll += k == ATOM_KEY_DOWN ? 1 : k == ATOM_KEY_UP ? -1 : 0;
	else if (k == ATOM_KEY_P)
		activate(MENU, 0);
	else if (k == ATOM_KEY_TAB) {
		if (!v.side && !v.nl)
			activate(MENU, 0);
		else {
			v.side = !v.side;
			if (!v.side)
				v.menu = false;
			v.nav = 0;
		}
	} else if (k == ATOM_KEY_LEFT || k == ATOM_KEY_BACKSPACE)
		activate(UP, 0);
	else if (k == ATOM_KEY_B)
		activate(BACK, 0);
	else if (k == ATOM_KEY_PAGEDOWN || k == ATOM_KEY_PAGEUP)
		v.scroll += k == ATOM_KEY_PAGEDOWN ? 4 : -4;
	else if (k == ATOM_KEY_ENTER || k == ATOM_KEY_RIGHT) {
		if (v.side && v.nav < v.nl)
			go(v.links[v.nav].id);
		else
			activate(OPEN, 0);
	} else if (k == ATOM_KEY_L)
		v.locked = !v.locked;
	else if (k == ATOM_KEY_DOWN || k == ATOM_KEY_UP) {
		int step = k == ATOM_KEY_DOWN ? 1 : -1;
		if (v.side && v.nl)
			v.nav = (v.nav + step + v.nl) % v.nl;
		else if (v.n) {
			select_row((ROWID + step + v.n) % v.n);
			v.locked = false;
		}
	}
}
static bool input(atom_widget *c, const struct atom_canvas_input *e, void *d)
{
	(void)d;
	if (e->type == ATOM_CANVAS_KEY)
		key(e->key);
	else if (e->type == ATOM_CANVAS_SCROLL)
		v.scroll += e->delta > 0 ? 1 : -1;
	else if (e->type == ATOM_CANVAS_LEAVE)
		v.hover = -1;
	else if (e->type == ATOM_CANVAS_MOTION || e->type == ATOM_CANVAS_PRESS) {
		int x = e->x / cw, y = e->y / rh;
		v.hover = -1;
		for (int i = v.nh - 1; i >= 0; i--) {
			struct hit t = v.hits[i];
			if (t.y != y || x < t.x || x >= t.x + t.w)
				continue;
			if (e->type == ATOM_CANVAS_PRESS) {
				if (e->button != ATOM_POINTER_LEFT)
					return false;
				if (t.act == ROW && t.id == ROWID && v.locked)
					activate(OPEN, 0);
				else
					activate(t.act, t.id);
			} else if (t.act == NEIGHBOR && !v.folder_lock && !v.locked &&
				   !v.menu && t.id != DIR) {
				go(t.id);
			} else if (t.act == ROW) {
				v.hover = t.id;
				if (!v.locked)
					select_row(t.id);
			}
			break;
		}
	} else
		return false;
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
	atom_expand(canvas, 1, 1);
	atom_canvas_input_set(canvas, input, NULL);
	atom_focus(canvas);
	load((struct location){FILES, 0});
	return win;
}
static void check(void)
{
	int sizes[][2] = {{1280, 760}, {720, 550}, {600, 960}, {800, 660}, {390, 660}};
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 5; j++) {
			v.design = i;
			v.tty = j == 3;
			v.depth = 0;
			atom_widget *win = build(sizes[j][0], sizes[j][1]);
			const struct atom_surface *s = atom_win_render(win);
			assert(s && v.nh > 0);
			if (j == 3)
				assert(W == 80 && H == 23);
			if (j == 2)
				assert(v.below == (i == PLACES || i == FOCUS));
			if (getenv("RENDER")) {
				char path[64];
				snprintf(path, sizeof path, "%s-%d.ppm", names[i], j);
				FILE *out = fopen(path, "wb");
				assert(out);
				fprintf(out, "P6\n%d %d\n255\n", s->w, s->h);
				for (int y = 0; y < s->h; y++)
					for (int x = 0; x < s->w; x++) {
						unsigned p = s->px[y * s->stride + x];
						fputc(p >> 16, out);
						fputc(p >> 8, out);
						fputc(p, out);
					}
				fclose(out);
			}
			struct atom_canvas_input ev = {.type = ATOM_CANVAS_MOTION,
						       .button = ATOM_POINTER_LEFT};
			for (int k = 0; k < v.nh; k++) {
				struct hit t = v.hits[k];
				if (t.act == ROW && t.id == 1) {
					ev.x = t.x * cw;
					ev.y = t.y * rh;
					input(NULL, &ev, NULL);
					assert(ROWID == 1);
					ev.type = ATOM_CANVAS_PRESS;
					input(NULL, &ev, NULL);
					assert(v.locked);
					break;
				}
			}
			assert(v.locked);
			load((struct location){FILES, 0});
			key(ATOM_KEY_RIGHT);
			assert(DIR == SRC);
			key(ATOM_KEY_P);
			atom_win_render(win);
			key(ATOM_KEY_DOWN);
			key(ATOM_KEY_ENTER);
			assert(DIR == DOWNLOADS);
			key(ATOM_KEY_B);
			assert(DIR == SRC);
			key(ATOM_KEY_L);
			key(ATOM_KEY_SPACE);
			assert(v.locked && v.full);
			key(ATOM_KEY_ESC);
			assert(!v.full && v.locked);
			atom_del(win);
		}
	puts("4 designs x 5 sizes passed");
}
int main(int argc, char **argv)
{
	const char *design = getenv("TAM_DOCK_FILE_TRIAL");
	// The showcase tracks the dock PID. Keep it, and end its trial when it exits.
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

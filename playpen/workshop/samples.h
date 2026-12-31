// SPDX-License-Identifier: GPL-3.0-or-later
// Synthetic in-memory filesystem for the Workshop comparison.
// No real paths, host files, or file operations are used.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum entry_kind {
	ENT_DIR = 0,
	ENT_FILE,
	ENT_LINK_DIR,
	ENT_LINK_FILE,
	ENT_LINK_BROKEN,
	ENT_PIPE,
	ENT_SOCKET,
	ENT_DEVICE,
	ENT_DIR_DENIED
};

enum media_kind {
	MEDIA_NONE = 0,
	MEDIA_PHOTO,
	MEDIA_PDF,
	MEDIA_ARCHIVE
};

enum {
	ROOT = 0,
	HOME,
	CODE,
	PROJECT,
	FILES,
	SRC,
	TESTS,
	LINK_DIR,
	README_FILE,
	MAKEFILE,
	DOCS,
	DOWNLOADS,
	PHOTOS,
	EMPTY,
	PRIVATE,
	BIN,
	ETC,
	COMPOST,
	RECENT,
	PANE,
	README_PANE,
	VIEW,
	MAPS,
	WORK,
	WORK_NOTES,
	GUIDE,
	PHOTO,
	NOTES,
	ARCHIVE,
	LINK_FILE,
	BROKEN,
	PIPE,
	SOCKET,
	COMPOST_DRAFT,
	DOCS_START,
	ITEM_MAX = 96
};

struct entry {
	int parent;
	const char *name;
	enum entry_kind kind;
	enum media_kind media;
	int target;              /* valid symlink destination ID, else -1 */
	const char *target_text; /* link destination label */
	int64_t size_bytes;      /* file size for sorting */
	const char *size_label;  /* formatted size or NULL for derived label */
	const char *created;     /* YYYY-MM-DD HH:MM */
	const char *updated;     /* YYYY-MM-DD HH:MM */
	const char *mode;        /* permission bits, e.g. rw-r--r-- */
	const char *owner;       /* synthetic owner/group */
	const char *compost_from;
	const char *compost_when;
	const char *error;       /* precise error for denied/broken entries */
	const char *body;        /* preview text, or NULL for non-readable */
};

static inline bool is_dir_entry(const struct entry *e)
{
	return e->kind == ENT_DIR || e->kind == ENT_DIR_DENIED;
}

static inline bool is_link_entry(const struct entry *e)
{
	return e->kind == ENT_LINK_DIR || e->kind == ENT_LINK_FILE ||
	       e->kind == ENT_LINK_BROKEN;
}

static inline bool has_file_body(const struct entry *e)
{
	return e->kind == ENT_FILE && e->body != NULL;
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
static const struct entry items[] = {
	[ROOT] = { -1, "/", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		   "2026-01-10 08:00", "2026-12-28 09:15", "rwxr-xr-x", "root root" },
	[HOME] = { ROOT, "~", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		   "2026-01-10 08:05", "2026-12-30 14:22", "rwxr-x---", "fred fred" },
	[CODE] = { HOME, "Code", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		   "2026-02-01 10:00", "2026-12-29 19:40", "rwxr-xr-x", "fred fred" },
	[PROJECT] = { CODE, "tamlinux", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		      "2026-03-12 09:30", "2026-12-30 18:10", "rwxr-xr-x", "fred fred" },
	[FILES] = { PROJECT, "tam-file", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		    "2026-11-15 15:27", "2026-12-30 19:59", "rwxr-xr-x", "fred fred" },
	[SRC] = { FILES, "src", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		  "2026-11-15 15:27", "2026-12-30 12:54", "rwxr-xr-x", "fred fred" },
	[TESTS] = { FILES, "tests", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		    "2026-11-15 15:27", "2026-12-30 10:31", "rwxr-xr-x", "fred fred" },
	[LINK_DIR] = { FILES, "shared", ENT_LINK_DIR, MEDIA_NONE, MAPS,
		       "~/Documents/Maps", 0, NULL,
		       "2026-12-18 11:20", "2026-12-18 11:20", "rwxrwxrwx", "fred fred" },
	[README_FILE] = {
		FILES, "README", ENT_FILE, MEDIA_NONE, -1, NULL, 3140, "3.1 KiB",
		"2026-11-15 15:27", "2026-12-30 19:59", "rw-r--r--", "fred fred",
		NULL, NULL, NULL,
		"TAM-FILE\n\n"
		"File manager for the terminal and the desktop.\n\n"
		"Build and try\n\n"
		"  make\n"
		"  make test\n\n"
		"Columns\n\n"
		"  Left:   neighboring folders\n"
		"  Center: current folder contents\n"
		"  Right:  file preview and metadata\n\n"
		"Controls\n\n"
		"  Pointer selects a row as you move.\n"
		"  Click enters a folder or locks a file preview.\n"
		"  Double-click opens a file.\n"
		"  Escape releases the preview lock.\n\n"
		"Safety\n\n"
		"  Pipes, sockets, devices, and kernel files\n"
		"  are never read for preview."
	},
	[MAKEFILE] = {
		FILES, "Makefile", ENT_FILE, MEDIA_NONE, -1, NULL, 6564, "6.4 KiB",
		"2026-11-15 15:27", "2026-12-30 13:27", "rw-r--r--", "fred fred",
		NULL, NULL, NULL,
		"all: build/tam-file\n\n"
		"test: all\n"
		"    ./tests/run\n\n"
		"check: test\n"
		"    ./tests/cli.sh\n\n"
		"clean:\n"
		"    rm -rf build/"
	},
	[DOCS] = { HOME, "Documents", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		   "2026-01-10 08:10", "2026-12-29 17:04", "rwxr-xr-x", "fred fred" },
	[DOWNLOADS] = { HOME, "Downloads", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
			"2026-01-10 08:10", "2026-12-30 16:45", "rwxr-xr-x", "fred fred" },
	[PHOTOS] = { HOME, "Pictures", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		     "2026-01-10 08:10", "2026-12-21 15:18", "rwxr-xr-x", "fred fred" },
	[EMPTY] = { HOME, "Empty", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		    "2026-12-01 09:00", "2026-12-01 09:00", "rwxr-xr-x", "fred fred" },
	[PRIVATE] = { HOME, "Private", ENT_DIR_DENIED, MEDIA_NONE, -1, NULL, 0, NULL,
		      "2026-04-02 12:00", "2026-12-10 09:12", "---------", "root root",
		      NULL, NULL, "Permission denied", NULL },
	[BIN] = { ROOT, "bin", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		  "2026-01-10 08:00", "2026-12-20 06:15", "rwxr-xr-x", "root root" },
	[ETC] = { ROOT, "etc", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		  "2026-01-10 08:00", "2026-12-28 09:15", "rwxr-xr-x", "root root" },
	[COMPOST] = { -1, "Compost", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		      "2026-01-10 08:10", "2026-12-29 20:05", "rwx------", "fred fred" },
	[RECENT] = { -1, "Recent", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		     "2026-12-30 20:00", "2026-12-30 20:00", "rwx------", "fred fred" },
	[PANE] = { PROJECT, "tam-pane", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		   "2026-09-01 11:00", "2026-12-29 11:03", "rwxr-xr-x", "fred fred" },
	[README_PANE] = {
		PANE, "README", ENT_FILE, MEDIA_NONE, -1, NULL, 2410, "2.4 KiB",
		"2026-09-01 11:00", "2026-12-29 11:03", "rw-r--r--", "fred fred",
		NULL, NULL, NULL,
		"TAM-PANE\n\n"
		"Wayland compositor for Tamlinux.\n\n"
		"This README belongs to tam-pane, not tam-file.\n"
		"Use the parent path in Recent to tell duplicate\n"
		"filenames apart before opening.\n\n"
		"Layout\n\n"
		"  Tiled columns, floating windows, and rules."
	},
	[VIEW] = { PROJECT, "tam-view", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		   "2026-10-05 14:20", "2026-12-30 12:54", "rwxr-xr-x", "fred fred" },
	[MAPS] = { DOCS, "Maps", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		   "2026-05-12 09:00", "2026-11-18 16:30", "rwxr-xr-x", "fred fred" },
	[WORK] = { DOCS, "Work", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
		   "2026-02-14 08:45", "2026-12-27 17:10", "rwxr-xr-x", "fred fred" },
	[WORK_NOTES] = {
		WORK, "Notes.md", ENT_FILE, MEDIA_NONE, -1, NULL, 612, "612 B",
		"2026-11-02 10:15", "2026-12-27 17:10", "rw-r--r--", "fred fred",
		NULL, NULL, NULL,
		"Quarterly work notes\n\n"
		"This copy lives in ~/Documents/Work.\n"
		"Compare it with ~/Documents/Notes.md.\n\n"
		"- Review column sort defaults\n"
		"- Check narrow terminal wrapping\n"
		"- Confirm keyboard reachability"
	},
	[GUIDE] = {
		DOCS, "Field guide.pdf", ENT_FILE, MEDIA_PDF, -1, NULL, 2457600, "2.3 MiB",
		"2026-06-14 13:20", "2026-12-02 18:00", "rw-r--r--", "fred fred",
		NULL, NULL, NULL,
		"BIRDS OF THE MARSH\n"
		"Page 1 of 6\n\n"
		"1   The reed beds\n"
		"    Dawn calls along the tidal channels.\n"
		"    Listen for bitterns and marsh wrens.\n\n"
		"2   Open water\n"
		"    Loons and herons work the outer edge\n"
		"    where incoming tide slows against sand.\n\n"
		"3   Trails at dusk\n"
		"    Carry a dim lamp and keep to the planks.\n"
		"    Check wind speed before crossing.\n\n"
		"Field notes\n\n"
		"  Season:   Late autumn to early spring\n"
		"  Tide:     Best two hours before low water\n"
		"  Optics:   8x42 binoculars recommended\n\n"
		"Index\n\n"
		"  Plate 1   Great blue heron\n"
		"  Plate 2   Snowy egret\n"
		"  Plate 3   Northern harrier\n"
		"  Plate 4   Saltmarsh sparrow\n"
		"  Plate 5   Short-eared owl\n"
		"  Plate 6   Hooded merganser\n\n"
		"End of sample excerpt."
	},
	[PHOTO] = {
		PHOTOS, "Tidepool.jpg", ENT_FILE, MEDIA_PHOTO, -1, NULL, 3842048, "3.7 MiB",
		"2026-12-21 15:18", "2026-12-21 15:18", "rw-r--r--", "fred fred",
		NULL, NULL, NULL,
		"Tidepool at low water\n"
		"Cape Ann   Sunday"
	},
	[NOTES] = {
		DOCS, "Notes.md", ENT_FILE, MEDIA_NONE, -1, NULL, 386, "386 B",
		"2026-12-19 08:30", "2026-12-26 19:12", "rw-r--r--", "fred fred",
		NULL, NULL, NULL,
		"Saturday walk\n\n"
		"This copy lives in ~/Documents.\n\n"
		"Meet at the old bridge.\n"
		"Bring binoculars and a map.\n\n"
		"Check the tide before leaving."
	},
	[ARCHIVE] = {
		DOWNLOADS, "Sources.tar.gz", ENT_FILE, MEDIA_ARCHIVE, -1, NULL, 4299161, "4.1 MiB",
		"2026-12-15 09:44", "2026-12-15 09:44", "rw-r--r--", "fred fred",
		NULL, NULL, NULL,
		"src/\n"
		"src/main.c\n"
		"src/browser.c\n"
		"include/\n"
		"include/file.h\n"
		"README\n"
		"Makefile"
	},
	[LINK_FILE] = {
		DOWNLOADS, "Latest guide.pdf", ENT_LINK_FILE, MEDIA_NONE, GUIDE,
		"~/Documents/Field guide.pdf", 0, NULL,
		"2026-12-22 10:05", "2026-12-22 10:05", "rwxrwxrwx", "fred fred"
	},
	[BROKEN] = {
		DOWNLOADS, "Last report", ENT_LINK_BROKEN, MEDIA_NONE, -1,
		"~/Documents/old.pdf", 0, NULL,
		"2026-11-04 16:00", "2026-11-04 16:00", "rwxrwxrwx", "fred fred",
		NULL, NULL, "Goes to something missing:", NULL
	},
	[PIPE] = {
		DOWNLOADS, "Pipe", ENT_PIPE, MEDIA_NONE, -1, NULL, 0, NULL,
		"2026-12-10 12:12", "2026-12-10 12:12", "rw-r-----", "fred fred",
		NULL, NULL, "Named pipe: contents never read", NULL
	},
	[SOCKET] = {
		DOWNLOADS, "demo.sock", ENT_SOCKET, MEDIA_NONE, -1, NULL, 0, NULL,
		"2026-12-30 07:55", "2026-12-30 07:55", "rw-------", "fred fred",
		NULL, NULL, "Socket: contents never read", NULL
	},
	[COMPOST_DRAFT] = {
		COMPOST, "Draft.txt", ENT_FILE, MEDIA_NONE, -1, NULL, 248, "248 B",
		"2026-12-28 11:00", "2026-12-29 19:58", "rw-r--r--", "fred fred",
		"~/Documents/Draft.txt", "yesterday 19:58", NULL,
		"First draft\n\nMoved to Compost during cleanup.\nPress Undo to restore to ~/Documents."
	},
	/* src/ entries */
	{ SRC, "browser.c", ENT_FILE, MEDIA_NONE, -1, NULL, 14069, "13.7 KiB",
	  "2026-11-15 15:27", "2026-12-28 08:19", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "#include <dirent.h>\n\n/* Read the next folder in bounded batches. */\n"
	  "int read_batch(struct browser *b, int limit)\n{\n    return limit > 0 ? 0 : -1;\n}" },
	{ SRC, "preview.c", ENT_FILE, MEDIA_NONE, -1, NULL, 7571, "7.4 KiB",
	  "2026-11-15 15:27", "2026-12-26 18:38", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "/* Read a little at a time without blocking on pipes. */\n"
	  "#define PART (64 * 1024)\n" },
	{ SRC, "ui.c", ENT_FILE, MEDIA_NONE, -1, NULL, 37032, "36.2 KiB",
	  "2026-12-01 09:00", "2026-12-30 10:24", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "/* Shared browser state independent of terminal or window. */\n" },
	/* tests/ entries */
	{ TESTS, "test_ops.c", ENT_FILE, MEDIA_NONE, -1, NULL, 4820, "4.7 KiB",
	  "2026-12-29 07:10", "2026-12-29 08:58", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "/* Verify copy, move, rename, and Compost restore. */\n" },
	/* Downloads/ extra */
	{ DOWNLOADS, "December 2026 - shoreline survey and observations.csv",
	  ENT_FILE, MEDIA_NONE, -1, NULL, 94208, "92.0 KiB",
	  "2026-12-03 09:30", "2026-12-27 14:15", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "site,depth,time\nEast,4,09:30\nWest,7,11:00\nNorth,5,13:15\nSouth,6,15:40" },
	/* Maps/ and Home/ and etc/ */
	{ MAPS, "Harbor chart.txt", ENT_FILE, MEDIA_NONE, -1, NULL, 128, "128 B",
	  "2026-05-12 09:00", "2026-11-18 16:30", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "Harbor entrance depth markers\n\nBuoy 1: 4.2 m\nBuoy 2: 6.1 m" },
	{ HOME, "Music", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-01-10 08:10", "2026-09-12 18:00", "rwxr-xr-x", "fred fred" },
	{ HOME, "Videos", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-01-10 08:10", "2026-10-03 20:15", "rwxr-xr-x", "fred fred" },
	{ ETC, "hosts", ENT_FILE, MEDIA_NONE, -1, NULL, 21, "21 B",
	  "2026-01-10 08:00", "2026-01-10 08:00", "rw-r--r--", "root root",
	  NULL, NULL, NULL,
	  "127.0.0.1 localhost" },
	/* Long scrollable Documents/ directory (folders + files) */
	{ DOCS, "Archive 2024", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2025-01-04 10:00", "2025-01-04 10:00", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Archive 2025", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-01-05 10:00", "2026-01-05 10:00", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Checklists", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-03-01 09:00", "2026-11-20 08:40", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Clippings", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-04-12 14:00", "2026-12-01 12:10", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Field notes", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-02-10 07:30", "2026-12-18 16:45", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Invoices", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-01-15 11:00", "2026-12-15 09:00", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Journals", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-01-02 21:00", "2026-12-29 22:00", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Letters", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-02-20 13:15", "2026-10-14 15:20", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Manuals", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-03-19 10:10", "2026-11-02 10:10", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Projects", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-05-01 09:00", "2026-12-24 14:30", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Receipts", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-01-20 16:00", "2026-12-28 18:12", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Recipes", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-04-08 17:45", "2026-12-09 19:00", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Reference", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-06-03 12:00", "2026-12-11 08:30", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Research", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-07-17 15:00", "2026-12-20 11:25", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Sketches", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-08-09 10:30", "2026-12-05 17:00", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Templates", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-09-14 09:20", "2026-11-30 13:45", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Travel", ENT_DIR, MEDIA_NONE, -1, NULL, 0, NULL,
	  "2026-10-01 08:00", "2026-12-12 20:00", "rwxr-xr-x", "fred fred" },
	{ DOCS, "Budget 2026.csv", ENT_FILE, MEDIA_NONE, -1, NULL, 18432, "18.0 KiB",
	  "2026-01-12 09:00", "2026-12-28 10:15", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "category,planned,actual\nSupplies,120,104\nTravel,450,398\nBooks,80,76" },
	{ DOCS, "Field checklist.md", ENT_FILE, MEDIA_NONE, -1, NULL, 512, "512 B",
	  "2026-04-11 07:00", "2026-12-19 06:30", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "- Tide chart\n- Rain shell\n- Notebook\n- Pencil\n- Thermos" },
	{ DOCS, "Harbor log.txt", ENT_FILE, MEDIA_NONE, -1, NULL, 4096, "4.0 KiB",
	  "2026-05-09 06:40", "2026-12-22 07:15", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "06:40 Calm water, light fog east of the point.\n07:10 Breeze turning north." },
	{ DOCS, "Meeting notes.md", ENT_FILE, MEDIA_NONE, -1, NULL, 1536, "1.5 KiB",
	  "2026-08-18 14:00", "2026-12-23 15:30", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "Agenda\n\n1. Status review\n2. Open questions\n3. Next milestone" },
	{ DOCS, "Packing list.txt", ENT_FILE, MEDIA_NONE, -1, NULL, 320, "320 B",
	  "2026-09-02 18:00", "2026-12-08 19:20", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "Boots\nWool socks\nMap case\nFlashlight\nFirst aid kit" },
	{ DOCS, "Reading list.txt", ENT_FILE, MEDIA_NONE, -1, NULL, 56, "56 B",
	  "2026-02-02 20:00", "2026-12-14 21:00", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "Walden\nThe Outermost House" },
	{ DOCS, "Reading notes.md", ENT_FILE, MEDIA_NONE, -1, NULL, 2180, "2.1 KiB",
	  "2026-06-21 19:00", "2026-12-17 20:40", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "Notes on coastal ecosystems and seasonal bird movement." },
	{ DOCS, "Shoreline notes.txt", ENT_FILE, MEDIA_NONE, -1, NULL, 940, "940 B",
	  "2026-07-04 11:00", "2026-12-04 12:30", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "Low-tide pools on the granite shelf retain anemones and sea stars." },
	{ DOCS, "Trail guide.md", ENT_FILE, MEDIA_NONE, -1, NULL, 8192, "8.0 KiB",
	  "2026-10-10 08:30", "2026-12-16 09:45", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "North loop: 4.2 km, gentle grade through pine and marsh boardwalk." },
	{ DOCS, "Winter plan.txt", ENT_FILE, MEDIA_NONE, -1, NULL, 768, "768 B",
	  "2026-11-28 16:00", "2026-12-29 17:04", "rw-r--r--", "fred fred",
	  NULL, NULL, NULL,
	  "Check roof gutters, stack firewood, service snow shovel." },
};
#pragma GCC diagnostic pop

static const int COUNT = (int)(sizeof(items) / sizeof(items[0]));

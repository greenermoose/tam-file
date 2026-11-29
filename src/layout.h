/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Pixel-free three-pane column geometry, shared with the layout tests. */
#ifndef TAM_FILE_LAYOUT_H
#define TAM_FILE_LAYOUT_H

struct tf_rect { int x, y, w, h; };
struct tf_layout {
	struct tf_rect parent;
	struct tf_rect current;
	struct tf_rect preview;
	int status_y;
};

/* Work out pane rectangles for a terminal of rows x cols. One row at the
 * top is reserved for tabs and one at the bottom for status/prompt.
 * Ratios are the requested percentages for parent, current and preview.
 * A minimum pane width of 12 columns is kept when the terminal is at
 * least 40 x 12; smaller sizes collapse to one full-width pane. Provide
 * sensible rectangles even for zero-sized input. */
void tf_layout_compute(struct tf_layout *out, int rows, int cols,
                       const int ratios[3]);

#endif

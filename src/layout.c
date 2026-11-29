/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "layout.h"

#include <limits.h>

static void rect(struct tf_rect *r, int x, int y, int w, int h)
{
	r->x = x;
	r->y = y;
	r->w = w;
	r->h = h;
}

void tf_layout_compute(struct tf_layout *out, int rows, int cols,
                       const int ratios[3])
{
	if (rows < 0)
		rows = 0;
	if (cols < 0)
		cols = 0;
	int status_y = rows > 0 ? rows - 1 : 0;
	int content_h = rows > 1 ? rows - 2 : 0;
	int content_y = content_h > 0 ? 1 : 0;
	rect(&out->current, 0, content_y, cols, content_h);
	rect(&out->parent, 0, 0, 0, 0);
	rect(&out->preview, 0, 0, 0, 0);
	out->status_y = status_y;

	/* Three panes need 36 columns of minimum width plus two separators. */
	if (rows < 12 || cols < 40 || !ratios)
		return;
	int available = cols - 2;
	int widths[3] = { 0, 0, 0 };
	long sum = (long)ratios[0] + ratios[1] + ratios[2];
	if (sum <= 0)
		sum = 100;
	long assigned = 0;
	for (int i = 0; i < 3; i++) {
		long want = (long)available * ratios[i] / sum;
		if (want < 12)
			want = 12;
		widths[i] = (int)want;
		assigned += want;
	}
	/* Give or take entire columns so the separators fit exactly. */
	int extra = available - (int)assigned;
	while (extra > 0) {
		int best = 0;
		for (int i = 1; i < 3; i++)
			if (widths[i] < widths[best])
				best = i;
		widths[best]++;
		extra--;
	}
	while (extra < 0) {
		int best = 0;
		for (int i = 1; i < 3; i++)
			if (widths[i] > widths[best])
				best = i;
		widths[best]--;
		extra++;
	}
	int x = 0;
	rect(&out->parent, x, content_y, widths[0], content_h);
	x += widths[0] + 1;
	rect(&out->current, x, content_y, widths[1], content_h);
	x += widths[1] + 1;
	rect(&out->preview, x, content_y, widths[2], content_h);
}

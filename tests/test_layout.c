/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Pane geometry at normal, custom and console-sized terminals. */
#include "layout.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static void check(bool ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "test_layout: %s\n", what);
		exit(1);
	}
}

int main(void)
{
	static const int defaults[3] = { 20, 50, 30 };
	struct tf_layout l;

	tf_layout_compute(&l, 24, 80, defaults);
	check(l.status_y == 23, "status line on the last row");
	check(l.parent.y == 1 && l.current.y == 1 && l.preview.y == 1,
	      "panes start below the tab bar");
	check(l.parent.h == 22 && l.current.h == 22 && l.preview.h == 22,
	      "panes end above the status line");
	check(l.parent.w >= 12 && l.current.w >= 12 && l.preview.w >= 12,
	      "minimum pane width");
	check(l.parent.w + l.current.w + l.preview.w == 78,
	      "two separators are reserved");
	check(l.parent.x == 0 && l.current.x == l.parent.w + 1 &&
	      l.preview.x == l.current.x + l.current.w + 1,
	      "panes are in columns");
	check(l.preview.x + l.preview.w == 80, "panes fill the width");

	static const int wide_current[3] = { 10, 80, 10 };
	tf_layout_compute(&l, 24, 80, wide_current);
	check(l.parent.w >= 12 && l.current.w >= 12 && l.preview.w >= 12,
	      "ratios never squeeze a pane below its minimum");
	check(l.parent.w + l.current.w + l.preview.w == 78,
	      "custom ratios still fit");
	check(l.current.w > l.parent.w && l.current.w > l.preview.w,
	      "custom ratios favour the current pane");

	tf_layout_compute(&l, 10, 24, defaults);
	check(l.current.x == 0 && l.current.w == 24 && l.current.h == 8,
	      "small terminal collapses to one pane");
	check(l.parent.w == 0 && l.preview.w == 0, "no side panes when small");
	check(l.status_y == 9, "small terminal keeps its status line");

	tf_layout_compute(&l, 0, 0, defaults);
	check(l.status_y == 0 && l.current.w == 0 && l.current.h == 0,
	      "zero-sized terminal is safe");
	tf_layout_compute(&l, 24, 80, NULL);
	check(l.current.w == 80, "missing ratios still give one pane");

	puts("test_layout: ok");
	return 0;
}

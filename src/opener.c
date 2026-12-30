/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Opening a file: tam-open chooses the program. */
#include "opener.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <tam.h>

bool tf_open_here(tam_tui_t *tui, const char *path, char *why, size_t cap)
{
	/* tam-open waits for Enter when it leaves text to read: the next frame
	 * covers it. */
	static const char *const env[] = { "TAM_OPEN_HOLD=1", NULL };
	const tam_proc_opts_t opts = { .env = env };
	const char *const argv[] = { "tam-open", "--", path, NULL };
	int status = 0, error = 0;

	if (tam_tui_suspend(tui) < 0) {
		snprintf(why, cap, "Cannot hand over the terminal: %s",
		         strerror(errno));
		(void)tam_tui_resume(tui);
		return false;
	}
	if (tam_run_foreground_opts(argv, &opts, &status) < 0)
		error = errno;
	if (tam_tui_resume(tui) < 0) {
		snprintf(why, cap, "Cannot take the terminal back: %s",
		         strerror(errno));
		return false;
	}
	if (error == ENOENT)
		snprintf(why, cap, "Cannot open files: tam-open is not installed");
	else if (error != 0)
		snprintf(why, cap, "Cannot start tam-open: %s", strerror(error));
	else if (status != 0)
		snprintf(why, cap, "tam-open could not show it (status %d)",
		         status);
	return error == 0 && status == 0;
}

bool tf_open_beside(const char *path, char *why, size_t cap)
{
	const char *const argv[] = { "tam-open", "--", path, NULL };
	if (tam_spawn_detached(argv) == 0) {
		const char *slash = strrchr(path, '/');
		snprintf(why, cap, "Opening %.200s", slash ? slash + 1 : path);
		return true;
	}
	if (errno == ENOENT)
		snprintf(why, cap, "Cannot open files: tam-open is not installed");
	else
		snprintf(why, cap, "Cannot start tam-open: %s", strerror(errno));
	return false;
}

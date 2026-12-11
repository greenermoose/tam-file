/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "browser.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

static void check(bool ok, const char *what)
{
	if (!ok) {
		fprintf(stderr, "test_browser: %s\n", what);
		exit(1);
	}
}

static void scan(struct tf_browser *browser)
{
	while (!browser->complete)
		check(tf_browser_step(browser, 2), "scan step");
}

int main(void)
{
	char dir[] = "/tmp/tam-file-browser-XXXXXX";
	check(mkdtemp(dir) != NULL, "create fixture directory");
	check(mkdir(dir, 0700) == 0 || errno == EEXIST,
	      "fixture directory exists");
	char path[1024];
	check(snprintf(path, sizeof path, "%s/alpha", dir) < (int)sizeof path,
	      "alpha path fits");
	check(mkdir(path, 0700) == 0, "create alpha directory");
	check(snprintf(path, sizeof path, "%s/bravo", dir) < (int)sizeof path,
	      "bravo path fits");
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	check(fd >= 0, "create bravo file");
	check(write(fd, "hello", 5) == 5, "write bravo file");
	check(close(fd) == 0, "close bravo file");
	check(snprintf(path, sizeof path, "%s/.hidden", dir) < (int)sizeof path,
	      "hidden path fits");
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	check(fd >= 0, "create hidden file");
	check(close(fd) == 0, "close hidden file");
	check(snprintf(path, sizeof path, "%s/zeta", dir) < (int)sizeof path,
	      "zeta path fits");
	check(symlink("bravo", path) == 0, "create zeta symlink");

	struct tf_browser browser;
	memset(&browser, 0, sizeof browser);
	check(tf_browser_start(&browser, dir, false) == 0,
	      "start hidden=false scan");
	scan(&browser);
	check(!browser.failed, "hidden=false scan succeeds");
	check(browser.count == 3, "hidden entry excluded");
	check(tf_browser_get(&browser, 0)->kind == TF_ENTRY_DIRECTORY,
	      "directories sort before files");
	check(strcmp(tf_browser_get(&browser, 0)->name, "alpha") == 0,
	      "alphabetical first entry");
	check(tf_browser_get(&browser, 1)->kind == TF_ENTRY_FILE,
	      "bravo is a regular file");
	check(tf_browser_get(&browser, 2)->kind == TF_ENTRY_SYMLINK,
	      "zeta is an lstat symlink");

	tf_browser_cancel(&browser);
	check(tf_browser_start(&browser, dir, true) == 0,
	      "start hidden=true scan");
	scan(&browser);
	check(browser.count == 4, "hidden entry included");
	bool saw_hidden = false;
	for (size_t i = 0; i < browser.count; i++)
		if (strcmp(browser.entries[i].name, ".hidden") == 0)
			saw_hidden = true;
	check(saw_hidden, "dot name is present");
	tf_browser_cancel(&browser);

	check(tf_browser_start(&browser, "/tmp/tam-file-browser-missing",
	                        false) < 0,
	      "missing directory is reported");
	check(browser.failed && browser.complete,
	      "missing directory is marked failed");
	tf_browser_cancel(&browser);

	check(snprintf(path, sizeof path, "%s/.hidden", dir) < (int)sizeof path,
	      "hidden cleanup path fits");
	check(unlink(path) == 0, "remove hidden file");
	check(snprintf(path, sizeof path, "%s/zeta", dir) < (int)sizeof path,
	      "symlink cleanup path fits");
	check(unlink(path) == 0, "remove symlink");
	check(snprintf(path, sizeof path, "%s/bravo", dir) < (int)sizeof path,
	      "file cleanup path fits");
	check(unlink(path) == 0, "remove file");
	check(snprintf(path, sizeof path, "%s/alpha", dir) < (int)sizeof path,
	      "directory cleanup path fits");
	check(rmdir(path) == 0, "remove alpha directory");
	check(rmdir(dir) == 0, "remove fixture directory");

	puts("test_browser: ok");
	return 0;
}

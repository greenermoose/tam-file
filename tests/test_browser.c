/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "browser.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <utime.h>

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
	check(snprintf(path, sizeof path, "%s/broken", dir) < (int)sizeof path,
	      "broken path fits");
	check(symlink("missing-target", path) == 0, "create broken symlink");
	check(snprintf(path, sizeof path, "%s/pipe", dir) < (int)sizeof path,
	      "pipe path fits");
	check(mkfifo(path, 0600) == 0, "create pipe fifo");

	struct tf_browser browser;
	memset(&browser, 0, sizeof browser);
	check(tf_browser_start(&browser, dir, false) == 0,
	      "start hidden=false scan");
	scan(&browser);
	check(!browser.failed, "hidden=false scan succeeds");
	check(browser.count == 5, "hidden entry excluded");
	check(tf_browser_get(&browser, 0)->kind == TF_ENTRY_DIRECTORY,
	      "directories sort before files");
	check(strcmp(tf_browser_get(&browser, 0)->name, "alpha") == 0,
	      "alphabetical first entry");
	check(tf_browser_get(&browser, 1)->kind == TF_ENTRY_FILE,
	      "bravo is a regular file");
	check(tf_browser_get(&browser, 2)->kind == TF_ENTRY_SYMLINK &&
	      tf_browser_get(&browser, 2)->broken_link,
	      "broken is a broken symlink");
	check(tf_browser_get(&browser, 3)->kind == TF_ENTRY_FIFO,
	      "pipe is a fifo");
	check(tf_browser_get(&browser, 4)->kind == TF_ENTRY_SYMLINK &&
	      !tf_browser_get(&browser, 4)->broken_link,
	      "zeta is a valid symlink");

	/* Size sort puts regular files before non-file entries, and toggling
	 * cycles ascending -> descending -> default (name ascending). */
	tf_browser_set_sort(&browser, TF_SORT_SIZE);
	check(browser.sort_desc, "size sort defaults to descending");
	check(strcmp(tf_browser_get(&browser, 0)->name, "alpha") == 0,
	      "directory stays first under size sort");
	check(strcmp(tf_browser_get(&browser, 1)->name, "bravo") == 0,
	      "regular file sorts before non-files under size sort");
	tf_browser_toggle_sort(&browser, TF_SORT_NAME);
	check(browser.sort_mode == TF_SORT_NAME && !browser.sort_desc,
	      "toggle to name starts ascending");
	tf_browser_toggle_sort(&browser, TF_SORT_NAME);
	check(browser.sort_mode == TF_SORT_NAME && browser.sort_desc,
	      "second toggle reverses name sort");
	check(strcmp(tf_browser_get(&browser, 1)->name, "zeta") == 0,
	      "descending name sort puts zeta first among non-dirs");
	tf_browser_toggle_sort(&browser, TF_SORT_NAME);
	check(browser.sort_mode == TF_SORT_NAME && !browser.sort_desc,
	      "third toggle returns name sort to ascending");
	tf_browser_toggle_sort(&browser, TF_SORT_SIZE);
	check(browser.sort_mode == TF_SORT_SIZE && !browser.sort_desc,
	      "first size toggle sorts ascending");
	tf_browser_toggle_sort(&browser, TF_SORT_SIZE);
	check(browser.sort_mode == TF_SORT_SIZE && browser.sort_desc,
	      "second size toggle sorts descending");
	tf_browser_toggle_sort(&browser, TF_SORT_SIZE);
	check(browser.sort_mode == TF_SORT_NAME && !browser.sort_desc,
	      "third size toggle returns to default name ascending");
	tf_browser_set_sort(&browser, TF_SORT_CREATED);
	check(browser.sort_desc, "created sort defaults to descending");

	tf_browser_cancel(&browser);
	check(tf_browser_start(&browser, dir, true) == 0,
	      "start hidden=true scan");
	scan(&browser);
	check(browser.count == 6, "hidden entry included");
	bool saw_hidden = false;
	for (size_t i = 0; i < browser.count; i++)
		if (strcmp(browser.entries[i].name, ".hidden") == 0)
			saw_hidden = true;
	check(saw_hidden, "dot name is present");
	tf_browser_cancel(&browser);

	/* Folders only, below a row for the folder itself, whatever the order;
	 * and a hidden one when it is asked for. */
	check(tf_browser_start(&browser, dir, false) == 0, "start folders");
	browser.dirs_only = true;
	tf_browser_add_up(&browser, "..");
	scan(&browser);
	check(browser.visible_count == 2 && tf_browser_up_rows(&browser) == 1,
	      "only folders and the way up");
	for (int mode = 0; mode < TF_SORT_COUNT; mode++) {
		tf_browser_set_sort(&browser, (enum tf_sort_mode)mode);
		check(tf_browser_get(&browser, 0)->up, "the way up is first");
	}
	check(tf_browser_index(&browser, "alpha") == 1, "find by name");
	check(tf_browser_index(&browser, "..") == SIZE_MAX, "it has no name");
	check(!tf_browser_include(&browser, "nothing"), "include what is missing");
	check(tf_browser_include(&browser, ".hidden") &&
	      tf_browser_include(&browser, ".hidden") &&
	      browser.visible_count == 3, "include a hidden entry once");
	tf_browser_set_filter(&browser, "alp");
	check(browser.visible_count == 1 && tf_browser_up_rows(&browser) == 0,
	      "narrowing leaves out the way up");
	tf_browser_cancel(&browser);

	char sort_dir[] = "/tmp/tam-file-sort-XXXXXX";
	check(mkdtemp(sort_dir) != NULL, "create sort fixture");
	char name[1024];
	check(snprintf(name, sizeof name, "%s/dir", sort_dir) < (int)sizeof name,
	      "directory name fits");
	check(mkdir(name, 0700) == 0, "create sort directory");
	check(snprintf(name, sizeof name, "%s/item10.txt", sort_dir) <
	      (int)sizeof name, "item10 name fits");
	fd = open(name, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	check(fd >= 0, "create item10");
	check(write(fd, "1234567890", 10) == 10, "write item10");
	check(close(fd) == 0, "close item10");
	check(snprintf(name, sizeof name, "%s/item2.txt", sort_dir) <
	      (int)sizeof name, "item2 name fits");
	fd = open(name, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	check(fd >= 0, "create item2");
	check(write(fd, "22", 2) == 2, "write item2");
	check(close(fd) == 0, "close item2");
	check(snprintf(name, sizeof name, "%s/item1.log", sort_dir) <
	      (int)sizeof name, "item1 name fits");
	fd = open(name, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	check(fd >= 0, "create item1");
	check(write(fd, "1", 1) == 1, "write item1");
	check(close(fd) == 0, "close item1");

	struct utimbuf times;
	check(snprintf(name, sizeof name, "%s/item10.txt", sort_dir) <
	      (int)sizeof name, "item10 mtime name fits");
	times.actime = 100;
	times.modtime = 100;
	check(utime(name, &times) == 0, "set item10 mtime");
	check(snprintf(name, sizeof name, "%s/item2.txt", sort_dir) <
	      (int)sizeof name, "item2 mtime name fits");
	times.actime = 200;
	times.modtime = 200;
	check(utime(name, &times) == 0, "set item2 mtime");
	check(snprintf(name, sizeof name, "%s/item1.log", sort_dir) <
	      (int)sizeof name, "item1 mtime name fits");
	times.actime = 300;
	times.modtime = 300;
	check(utime(name, &times) == 0, "set item1 mtime");

	check(tf_browser_start(&browser, sort_dir, false) == 0,
	      "start sort fixture");
	scan(&browser);
	check(browser.visible_count == 4, "sort fixture count");
	tf_browser_set_sort(&browser, TF_SORT_NATURAL);
	check(strcmp(tf_browser_get(&browser, 0)->name, "dir") == 0,
	      "natural sort keeps directory first");
	check(strcmp(tf_browser_get(&browser, 1)->name, "item1.log") == 0,
	      "natural sort places item1 first");
	check(strcmp(tf_browser_get(&browser, 2)->name, "item2.txt") == 0,
	      "natural sort places item2 next");
	check(strcmp(tf_browser_get(&browser, 3)->name, "item10.txt") == 0,
	      "natural sort places item10 last");

	tf_browser_set_sort(&browser, TF_SORT_NAME);
	check(strcmp(tf_browser_get(&browser, 1)->name, "item1.log") == 0,
	      "alphabetical sort puts item1 first");
	check(strcmp(tf_browser_get(&browser, 2)->name, "item10.txt") == 0,
	      "alphabetical sort puts item10 before item2");
	check(strcmp(tf_browser_get(&browser, 3)->name, "item2.txt") == 0,
	      "alphabetical sort puts item2 last");

	tf_browser_set_sort(&browser, TF_SORT_SIZE);
	check(strcmp(tf_browser_get(&browser, 1)->name, "item10.txt") == 0,
	      "size sort places largest file first");
	check(strcmp(tf_browser_get(&browser, 2)->name, "item2.txt") == 0,
	      "size sort tie uses name");
	check(strcmp(tf_browser_get(&browser, 3)->name, "item1.log") == 0,
	      "size sort places smallest file last");

	tf_browser_set_sort(&browser, TF_SORT_MTIME);
	check(strcmp(tf_browser_get(&browser, 1)->name, "item1.log") == 0,
	      "mtime sort puts newest file first");
	check(strcmp(tf_browser_get(&browser, 2)->name, "item2.txt") == 0,
	      "mtime sort puts middle file next");
	check(strcmp(tf_browser_get(&browser, 3)->name, "item10.txt") == 0,
	      "mtime sort puts oldest file last");

	tf_browser_set_sort(&browser, TF_SORT_EXTENSION);
	check(strcmp(tf_browser_get(&browser, 1)->name, "item1.log") == 0,
	      "extension sort puts log before txt");
	tf_browser_set_filter(&browser, "ITEM");
	check(browser.visible_count == 3,
	      "filter is case-insensitive");
	tf_browser_set_filter(&browser, "item2");
	check(browser.visible_count == 1,
	      "filter narrows visible entries");
	check(strcmp(tf_browser_get(&browser, 0)->name, "item2.txt") == 0,
	      "filter keeps matching entry");
	tf_browser_set_filter(&browser, "missing");
	check(browser.visible_count == 0,
	      "empty filter result has no visible entries");
	tf_browser_set_filter(&browser, "");
	check(browser.visible_count == 4,
	      "empty filter restores entries");
	tf_browser_cancel(&browser);

	check(snprintf(name, sizeof name, "%s/item1.log", sort_dir) <
	      (int)sizeof name, "item1 cleanup name fits");
	check(unlink(name) == 0, "remove item1");
	check(snprintf(name, sizeof name, "%s/item2.txt", sort_dir) <
	      (int)sizeof name, "item2 cleanup name fits");
	check(unlink(name) == 0, "remove item2");
	check(snprintf(name, sizeof name, "%s/item10.txt", sort_dir) <
	      (int)sizeof name, "item10 cleanup name fits");
	check(unlink(name) == 0, "remove item10");
	check(snprintf(name, sizeof name, "%s/dir", sort_dir) <
	      (int)sizeof name, "directory cleanup name fits");
	check(rmdir(name) == 0, "remove sort directory");
	check(rmdir(sort_dir) == 0, "remove sort fixture");

	check(tf_browser_start(&browser, "/tmp/tam-file-browser-missing",
	                        false) < 0,
	      "missing directory is reported");
	check(browser.failed && browser.complete,
	      "missing directory is marked failed");
	tf_browser_cancel(&browser);

	check(snprintf(path, sizeof path, "%s/.hidden", dir) < (int)sizeof path,
	      "hidden cleanup path fits");
	check(unlink(path) == 0, "remove hidden file");
	check(snprintf(path, sizeof path, "%s/pipe", dir) < (int)sizeof path,
	      "pipe cleanup path fits");
	check(unlink(path) == 0, "remove pipe");
	check(snprintf(path, sizeof path, "%s/broken", dir) < (int)sizeof path,
	      "broken cleanup path fits");
	check(unlink(path) == 0, "remove broken symlink");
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

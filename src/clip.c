/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "clip.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

static int hex_val(unsigned char ch)
{
	if (ch >= '0' && ch <= '9')
		return (int)(ch - '0');
	if (ch >= 'a' && ch <= 'f')
		return (int)(ch - 'a' + 10);
	if (ch >= 'A' && ch <= 'F')
		return (int)(ch - 'A' + 10);
	return -1;
}

static bool is_unreserved_uri_char(unsigned char ch)
{
	return (ch >= 'A' && ch <= 'Z') ||
	       (ch >= 'a' && ch <= 'z') ||
	       (ch >= '0' && ch <= '9') ||
	       ch == '-' || ch == '.' || ch == '_' || ch == '~' || ch == '/';
}

bool tf_clip_encode_uri(const char *path, char *out, size_t cap)
{
	static const char HEX[] = "0123456789ABCDEF";
	if (!path || path[0] != '/' || !out || cap < 9)
		return false;
	const char prefix[] = "file://";
	size_t pos = sizeof(prefix) - 1;
	memcpy(out, prefix, pos);
	for (const unsigned char *p = (const unsigned char *)path; *p; p++) {
		if (is_unreserved_uri_char(*p)) {
			if (pos + 2 > cap)
				return false;
			out[pos++] = (char)*p;
		} else {
			if (pos + 4 > cap)
				return false;
			out[pos++] = '%';
			out[pos++] = HEX[*p >> 4];
			out[pos++] = HEX[*p & 0x0f];
		}
	}
	out[pos] = '\0';
	return true;
}

bool tf_clip_decode_uri(const char *line, char *out, size_t cap)
{
	if (!line || !out || cap < 2)
		return false;
	while (*line && isspace((unsigned char)*line))
		line++;
	if (strncmp(line, "file://", 7) != 0)
		return false;
	const char *rest = line + 7;
	if (strncmp(rest, "localhost/", 10) == 0)
		rest += 9;
	if (*rest != '/')
		return false;
	size_t len = strlen(rest);
	while (len > 0 && isspace((unsigned char)rest[len - 1]))
		len--;
	size_t pos = 0;
	for (size_t i = 0; i < len; i++) {
		unsigned char ch = (unsigned char)rest[i];
		if (ch == '%') {
			if (i + 2 >= len)
				return false;
			int hi = hex_val((unsigned char)rest[i + 1]);
			int lo = hex_val((unsigned char)rest[i + 2]);
			if (hi >= 0 && lo >= 0) {
				unsigned char decoded = (unsigned char)((hi << 4) | lo);
				if (decoded == '\0')
					return false;
				if (pos + 2 > cap)
					return false;
				out[pos++] = (char)decoded;
				i += 2;
				continue;
			}
			return false;
		}
		if (pos + 2 > cap)
			return false;
		out[pos++] = (char)ch;
	}
	out[pos] = '\0';
	return pos > 0 && out[0] == '/';
}

bool tf_clip_parse_files(const char *payload, bool is_gnome_copied,
                         enum tf_clip_op *op_out,
                         char (*paths)[PATH_MAX], size_t max_paths,
                         size_t *count_out)
{
	if (op_out)
		*op_out = TF_CLIP_NONE;
	if (count_out)
		*count_out = 0;
	if (!payload || !*payload || !paths || max_paths == 0)
		return false;

	enum tf_clip_op op = TF_CLIP_COPY;
	bool need_header = is_gnome_copied;
	size_t count = 0;
	const char *cur = payload;
	while (*cur) {
		const char *nl = strchr(cur, '\n');
		size_t line_len = nl ? (size_t)(nl - cur) : strlen(cur);
		while (line_len > 0 && (cur[line_len - 1] == '\r' ||
		                        cur[line_len - 1] == ' ' ||
		                        cur[line_len - 1] == '\t'))
			line_len--;
		size_t start = 0;
		while (start < line_len && (cur[start] == ' ' || cur[start] == '\t'))
			start++;
		if (start < line_len && cur[start] != '#') {
			size_t trimmed_len = line_len - start;
			char line_buf[PATH_MAX * 3 + 16];
			if (trimmed_len >= sizeof(line_buf))
				return false;
			memcpy(line_buf, cur + start, trimmed_len);
			line_buf[trimmed_len] = '\0';
			if (need_header) {
				if (strcmp(line_buf, "cut") == 0)
					op = TF_CLIP_CUT;
				else if (strcmp(line_buf, "copy") == 0)
					op = TF_CLIP_COPY;
				else
					return false;
				need_header = false;
			} else {
				if (count == max_paths ||
				    !tf_clip_decode_uri(line_buf, paths[count], PATH_MAX))
					return false;
				count++;
			}
		}
		if (!nl)
			break;
		cur = nl + 1;
	}
	if (count == 0)
		return false;
	if (op_out)
		*op_out = op;
	if (count_out)
		*count_out = count;
	return true;
}

bool tf_clip_available(void)
{
	const char *wl = getenv("WAYLAND_DISPLAY");
	return wl && wl[0] != '\0';
}

static bool write_all(int fd, const char *buf, size_t len)
{
	size_t off = 0;
	while (off < len) {
		ssize_t n = send(fd, buf + off, len - off, MSG_NOSIGNAL);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return false;
		}
		off += (size_t)n;
	}
	return true;
}

static bool wait_ok(pid_t pid)
{
	int status = 0;
	while (waitpid(pid, &status, 0) < 0) {
		if (errno != EINTR)
			return false;
	}
	return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static bool run_write_stdin(char *const argv[], const char *data, size_t len)
{
	int fds[2];
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0)
		return false;
	int devnull = open("/dev/null", O_WRONLY | O_CLOEXEC);
	posix_spawn_file_actions_t fa;
	posix_spawn_file_actions_init(&fa);
	posix_spawn_file_actions_adddup2(&fa, fds[0], STDIN_FILENO);
	posix_spawn_file_actions_addclose(&fa, fds[0]);
	posix_spawn_file_actions_addclose(&fa, fds[1]);
	if (devnull >= 0) {
		posix_spawn_file_actions_adddup2(&fa, devnull, STDOUT_FILENO);
		posix_spawn_file_actions_adddup2(&fa, devnull, STDERR_FILENO);
		posix_spawn_file_actions_addclose(&fa, devnull);
	}
	pid_t pid = -1;
	int rc = posix_spawnp(&pid, argv[0], &fa, NULL, argv, environ);
	posix_spawn_file_actions_destroy(&fa);
	close(fds[0]);
	if (devnull >= 0)
		close(devnull);
	if (rc != 0) {
		close(fds[1]);
		return false;
	}
	bool wrote = (len == 0) || write_all(fds[1], data, len);
	close(fds[1]);
	bool ok = wait_ok(pid);
	return wrote && ok;
}

/* No offer, a complete offer, or an invalid/partial transfer. */
enum transfer { ABSENT, COMPLETE, INVALID };
static enum transfer run_read_stdout(char *const argv[], char *out, size_t cap)
{
	if (!out || cap < 2)
		return ABSENT;
	int fds[2];
	if (pipe(fds) != 0)
		return ABSENT;
	int devnull = open("/dev/null", O_RDWR | O_CLOEXEC);
	posix_spawn_file_actions_t fa;
	posix_spawn_file_actions_init(&fa);
	posix_spawn_file_actions_adddup2(&fa, fds[1], STDOUT_FILENO);
	posix_spawn_file_actions_addclose(&fa, fds[0]);
	posix_spawn_file_actions_addclose(&fa, fds[1]);
	if (devnull >= 0) {
		posix_spawn_file_actions_adddup2(&fa, devnull, STDIN_FILENO);
		posix_spawn_file_actions_adddup2(&fa, devnull, STDERR_FILENO);
		posix_spawn_file_actions_addclose(&fa, devnull);
	}
	pid_t pid = -1;
	int rc = posix_spawnp(&pid, argv[0], &fa, NULL, argv, environ);
	posix_spawn_file_actions_destroy(&fa);
	close(fds[1]);
	if (devnull >= 0)
		close(devnull);
	if (rc != 0) {
		close(fds[0]);
		return ABSENT;
	}
	size_t used = 0;
	while (used < cap) {
		ssize_t n = read(fds[0], out + used, cap - used);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			used = cap;
			break;
		}
		if (n == 0)
			break;
		used += (size_t)n;
	}
	close(fds[0]);
	bool ok = wait_ok(pid);
	if (!used)
		return ABSENT;
	if (!ok || used == cap || memchr(out, 0, used))
		return INVALID;
	out[used] = '\0';
	return COMPLETE;
}

static void run_quiet(char *const argv[])
{
	int devnull = open("/dev/null", O_RDWR | O_CLOEXEC);
	posix_spawn_file_actions_t fa;
	posix_spawn_file_actions_init(&fa);
	if (devnull >= 0) {
		posix_spawn_file_actions_adddup2(&fa, devnull, STDIN_FILENO);
		posix_spawn_file_actions_adddup2(&fa, devnull, STDOUT_FILENO);
		posix_spawn_file_actions_adddup2(&fa, devnull, STDERR_FILENO);
		posix_spawn_file_actions_addclose(&fa, devnull);
	}
	pid_t pid = -1;
	int rc = posix_spawnp(&pid, argv[0], &fa, NULL, argv, environ);
	posix_spawn_file_actions_destroy(&fa);
	if (devnull >= 0)
		close(devnull);
	if (rc == 0)
		(void)wait_ok(pid);
}

bool tf_clip_publish_file(enum tf_clip_op op, const char *path)
{
	if (!tf_clip_available() || (op != TF_CLIP_COPY && op != TF_CLIP_CUT) || !path)
		return false;
	char uri[PATH_MAX * 3 + 16];
	if (!tf_clip_encode_uri(path, uri, sizeof uri))
		return false;
	size_t len = strlen(uri);
	if (len + 2 > sizeof uri)
		return false;
	uri[len++] = '\n';
	uri[len] = '\0';
	char *const argv[] = {
		"tam-copy",
		"--file-op",
		(op == TF_CLIP_CUT) ? "cut" : "copy",
		NULL
	};
	return run_write_stdin(argv, uri, len);
}

bool tf_clip_read_files(enum tf_clip_op *op_out,
                        char (*paths)[PATH_MAX], size_t max_paths,
                        size_t *count_out)
{
	if (op_out)
		*op_out = TF_CLIP_NONE;
	if (count_out)
		*count_out = 0;
	if (!tf_clip_available() || !paths || max_paths == 0)
		return false;
	enum { BUF_CAP = 65536 };
	char *buf = malloc(BUF_CAP);
	if (!buf)
		return false;
	bool ok = false;
	char *const gnome_argv[] = {
		"tam-paste", "-n", "-t", "x-special/gnome-copied-files", NULL
	};
	enum transfer result = run_read_stdout(gnome_argv, buf, BUF_CAP);
	bool gnome = result != ABSENT;
	if (!gnome) {
		char *const uri_argv[] = {
			"tam-paste", "-n", "-t", "text/uri-list", NULL
		};
		result = run_read_stdout(uri_argv, buf, BUF_CAP);
	}
	if (result == COMPLETE)
		ok = tf_clip_parse_files(buf, gnome, op_out, paths, max_paths, count_out);
	if (!ok && result != ABSENT && op_out)
		*op_out = TF_CLIP_INVALID;
	free(buf);
	return ok;
}

void tf_clip_clear_cut(char *const *done, size_t count)
{
	if (!tf_clip_available() || !count)
		return;
	/* Another application may have copied something while the job ran. */
	char (*paths)[PATH_MAX] = calloc(count, sizeof(*paths));
	enum tf_clip_op op;
	size_t n;
	bool same = paths && tf_clip_read_files(&op, paths, count, &n) &&
	            op == TF_CLIP_CUT && n == count;
	for (size_t i = 0; same && i < count; i++)
		same = strcmp(paths[i], done[i]) == 0;
	free(paths);
	if (!same)
		return;
	char *const argv[] = { "tam-copy", "--clear", NULL };
	run_quiet(argv);
}

void tf_clip_notify_cut_done(const char *const *paths, size_t count)
{
	if (!tf_clip_available() || !paths || count == 0)
		return;
	size_t n = count > TF_CLIP_MAX_PATHS ? TF_CLIP_MAX_PATHS : count;
	char *argv[TF_CLIP_MAX_PATHS + 6];
	size_t idx = 0;
	argv[idx++] = "tam-shell";
	argv[idx++] = "-q";
	argv[idx++] = "clipboard";
	argv[idx++] = "cutDone";
	for (size_t i = 0; i < n; i++) {
		if (paths[i] && paths[i][0])
			argv[idx++] = (char *)paths[i];
	}
	argv[idx] = NULL;
	if (idx > 4)
		run_quiet(argv);
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "trash.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <time.h>
#include <unistd.h>

#define INFO_MAX (64 * 1024)
#define TRASHINFO_EXT ".trashinfo"
#define TRASHINFO_EXT_LEN 10

static void trim_slashes(char *path)
{
	size_t len = strlen(path);
	while (len > 1 && path[len - 1] == '/')
		path[--len] = '\0';
}

static bool join_path(char out[PATH_MAX], const char *dir, const char *name)
{
	if (strcmp(dir, "/") == 0)
		return snprintf(out, PATH_MAX, "/%s", name) < PATH_MAX;
	return snprintf(out, PATH_MAX, "%s/%s", dir, name) < PATH_MAX;
}

static bool is_same_or_under(const char *path, const char *prefix)
{
	size_t plen = strlen(prefix);
	if (strcmp(prefix, "/") == 0)
		return path[0] == '/';
	return strncmp(path, prefix, plen) == 0 &&
	       (path[plen] == '\0' || path[plen] == '/');
}

/* Split an absolute path into parent folder and last component. */
static bool split_abs(const char *path, char dir[PATH_MAX], const char **base)
{
	if (!path || path[0] != '/' || strlen(path) >= PATH_MAX)
		return false;
	const char *slash = strrchr(path, '/');
	if (!slash || !slash[1])
		return false;
	size_t dlen = slash == path ? 1 : (size_t)(slash - path);
	memcpy(dir, path, dlen);
	dir[dlen] = '\0';
	*base = slash + 1;
	return strcmp(*base, ".") != 0 && strcmp(*base, "..") != 0;
}

/* ---- Percent-encoding (RFC 2396, '/' kept literal) ------------------- */

static bool is_unreserved(unsigned char c)
{
	return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
	       (c >= '0' && c <= '9') || c == '-' || c == '.' ||
	       c == '_' || c == '~' || c == '/';
}

static bool percent_encode(const char *in, char *out, size_t cap)
{
	static const char hex[] = "0123456789ABCDEF";
	size_t pos = 0;
	for (const unsigned char *p = (const unsigned char *)in; *p; p++) {
		if (is_unreserved(*p)) {
			if (pos + 1 >= cap)
				return false;
			out[pos++] = (char)*p;
		} else {
			if (pos + 3 >= cap)
				return false;
			out[pos++] = '%';
			out[pos++] = hex[*p >> 4];
			out[pos++] = hex[*p & 0x0F];
		}
	}
	out[pos] = '\0';
	return true;
}

static int hex_val(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return -1;
}

static bool percent_decode(const char *in, char *out, size_t cap)
{
	size_t pos = 0;
	for (const char *p = in; *p; p++) {
		unsigned char ch;
		if (*p == '%') {
			int hi = hex_val(p[1]);
			int lo = hi >= 0 ? hex_val(p[2]) : -1;
			if (hi < 0 || lo < 0)
				return false;
			ch = (unsigned char)((hi << 4) | lo);
			if (ch == '\0')
				return false;
			p += 2;
		} else {
			ch = (unsigned char)*p;
		}
		if (pos + 1 >= cap)
			return false;
		out[pos++] = (char)ch;
	}
	out[pos] = '\0';
	return pos > 0;
}

/* Reject any ".." segment in a relative path from an external .trashinfo. */
static bool has_dotdot(const char *rel)
{
	const char *p = rel;
	while (*p) {
		const char *slash = strchr(p, '/');
		size_t len = slash ? (size_t)(slash - p) : strlen(p);
		if (len == 2 && p[0] == '.' && p[1] == '.')
			return true;
		p = slash ? slash + 1 : p + len;
	}
	return false;
}

/* ---- Compost locations ----------------------------------------------- */

bool tf_trash_dir(char out[PATH_MAX], char *why, size_t cap)
{
	const char *xdg = getenv("XDG_DATA_HOME");
	char base[PATH_MAX];
	if (xdg && xdg[0] == '/') {
		if (snprintf(base, sizeof base, "%s", xdg) >= (int)sizeof base)
			goto too_long;
		trim_slashes(base);
		if (!join_path(out, base, "Trash"))
			goto too_long;
		return true;
	}
	const char *home = getenv("HOME");
	if (home && home[0] == '/') {
		if (snprintf(base, sizeof base, "%s", home) >= (int)sizeof base)
			goto too_long;
		trim_slashes(base);
		if (!join_path(out, base, ".local/share/Trash"))
			goto too_long;
		return true;
	}
	if (why && cap)
		snprintf(why, cap, "Cannot find where Compost lives");
	errno = ENOENT;
	return false;

too_long:
	if (why && cap)
		snprintf(why, cap, "Compost path is too long");
	errno = ENAMETOOLONG;
	return false;
}

bool tf_trash_files_dir(char out[PATH_MAX], char *why, size_t cap)
{
	char root[PATH_MAX];
	if (!tf_trash_dir(root, why, cap))
		return false;
	if (!join_path(out, root, "files")) {
		if (why && cap)
			snprintf(why, cap, "Compost path is too long");
		errno = ENAMETOOLONG;
		return false;
	}
	return true;
}

bool tf_trash_ensure(char trash[PATH_MAX], char *why, size_t cap)
{
	char files[PATH_MAX], info[PATH_MAX];
	if (!tf_trash_dir(trash, why, cap))
		return false;
	if (!join_path(files, trash, "files") ||
	    !join_path(info, trash, "info")) {
		if (why && cap)
			snprintf(why, cap, "Compost path is too long");
		errno = ENAMETOOLONG;
		return false;
	}
	if (!tam_fs_mkdir_p(files, 0700) || !tam_fs_mkdir_p(info, 0700)) {
		if (why && cap)
			snprintf(why, cap, "Cannot create Compost: %s",
			         strerror(errno));
		return false;
	}
	struct stat sf, si;
	if (stat(files, &sf) != 0 || !S_ISDIR(sf.st_mode) ||
	    stat(info, &si) != 0 || !S_ISDIR(si.st_mode)) {
		if (why && cap)
			snprintf(why, cap, "Compost folder is not usable");
		errno = ENOTDIR;
		return false;
	}
	return true;
}

bool tf_trash_is_files_dir(const char *path)
{
	char files[PATH_MAX], real_a[PATH_MAX], real_b[PATH_MAX];
	if (!path || !*path || !tf_trash_files_dir(files, NULL, 0))
		return false;
	if (realpath(path, real_a) && realpath(files, real_b))
		return strcmp(real_a, real_b) == 0;
	return strcmp(path, files) == 0;
}

/* ---- Reading .trashinfo ---------------------------------------------- */

bool tf_trash_read_info(const char *trash_dir, const char *trash_name,
                        struct tf_trash_info *out, char *why, size_t cap)
{
	memset(out, 0, sizeof *out);
	if (!trash_dir || !*trash_dir || !trash_name || !*trash_name ||
	    strchr(trash_name, '/') || strcmp(trash_name, ".") == 0 ||
	    strcmp(trash_name, "..") == 0) {
		if (why && cap)
			snprintf(why, cap, "That is not a Compost entry");
		errno = EINVAL;
		return false;
	}
	char info_path[PATH_MAX];
	if (snprintf(info_path, sizeof info_path, "%s/info/%s" TRASHINFO_EXT,
	             trash_dir, trash_name) >= (int)sizeof info_path) {
		if (why && cap)
			snprintf(why, cap, "Compost path is too long");
		errno = ENAMETOOLONG;
		return false;
	}
	size_t len = 0;
	char *data = tam_fs_read(info_path, INFO_MAX, &len);
	if (!data) {
		if (why && cap)
			snprintf(why, cap, "No Compost record for %s", trash_name);
		return false;
	}
	bool in_section = false;
	bool saw_path = false;
	char decoded[PATH_MAX];
	char *p = data;
	while (*p) {
		char *nl = strchr(p, '\n');
		if (nl)
			*nl = '\0';
		size_t llen = strlen(p);
		if (llen > 0 && p[llen - 1] == '\r')
			p[--llen] = '\0';
		if (p[0] == '[') {
			in_section = strcmp(p, "[Trash Info]") == 0;
		} else if (in_section && strncmp(p, "Path=", 5) == 0 && !saw_path) {
			if (!percent_decode(p + 5, decoded, sizeof decoded)) {
				free(data);
				if (why && cap)
					snprintf(why, cap,
					         "Compost record for %s is damaged",
					         trash_name);
				errno = EINVAL;
				return false;
			}
			saw_path = true;
		} else if (in_section && strncmp(p, "DeletionDate=", 13) == 0 &&
		           !*out->deleted) {
			snprintf(out->deleted, sizeof out->deleted, "%s", p + 13);
		}
		if (!nl)
			break;
		p = nl + 1;
	}
	free(data);
	if (!saw_path) {
		if (why && cap)
			snprintf(why, cap, "Compost record for %s has no path",
			         trash_name);
		errno = EINVAL;
		return false;
	}
	if (decoded[0] == '/') {
		trim_slashes(decoded);
		if (strcmp(decoded, "/") == 0) {
			if (why && cap)
				snprintf(why, cap,
				         "Compost record for %s has an invalid path",
				         trash_name);
			errno = EINVAL;
			return false;
		}
		snprintf(out->path, sizeof out->path, "%s", decoded);
	} else {
		const char *home = getenv("HOME");
		char hcopy[PATH_MAX];
		if (!home || home[0] != '/' || has_dotdot(decoded) ||
		    snprintf(hcopy, sizeof hcopy, "%s", home) >= (int)sizeof hcopy) {
			if (why && cap)
				snprintf(why, cap,
				         "Compost record for %s has an unusable path",
				         trash_name);
			errno = EINVAL;
			return false;
		}
		trim_slashes(hcopy);
		if (!join_path(out->path, hcopy, decoded)) {
			if (why && cap)
				snprintf(why, cap, "Restored path is too long");
			errno = ENAMETOOLONG;
			return false;
		}
		trim_slashes(out->path);
	}
	return true;
}

/* ---- Preparing Compost and Restore operations ------------------------ */

/* Truncate `name` on a UTF-8 boundary to at most `max_bytes`. */
static void utf8_trunc(const char *name, char *out, size_t max_bytes)
{
	size_t n = strlen(name);
	if (n > max_bytes) {
		n = max_bytes;
		while (n > 0 && ((unsigned char)name[n] & 0xC0) == 0x80)
			n--;
	}
	memcpy(out, name, n);
	out[n] = '\0';
}

static bool write_all(int fd, const char *buf, size_t len)
{
	size_t off = 0;
	while (off < len) {
		ssize_t n = write(fd, buf + off, len - off);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			return false;
		off += (size_t)n;
	}
	return true;
}

bool tf_trash_prepare(const char *from, struct tf_op *op, char *why,
                      size_t cap)
{
	memset(op, 0, sizeof *op);
	if (why && cap)
		why[0] = '\0';

	char from_dir[PATH_MAX];
	const char *name = NULL;
	if (!split_abs(from, from_dir, &name)) {
		if (why && cap)
			snprintf(why, cap, "That cannot be moved to Compost");
		errno = EINVAL;
		return false;
	}
	struct stat st;
	if (lstat(from, &st) != 0) {
		if (why && cap)
			snprintf(why, cap, "%s: %s", name, strerror(errno));
		return false;
	}

	char trash[PATH_MAX];
	if (!tf_trash_ensure(trash, why, cap))
		return false;

	char real_parent[PATH_MAX], canon_from[PATH_MAX], canon_trash[PATH_MAX];
	if (!realpath(from_dir, real_parent) || !realpath(trash, canon_trash) ||
	    !join_path(canon_from, real_parent, name)) {
		if (why && cap)
			snprintf(why, cap, "%s: %s", name, strerror(errno));
		return false;
	}
	if (is_same_or_under(canon_from, canon_trash)) {
		if (why && cap)
			snprintf(why, cap, "It is already in Compost");
		errno = EINVAL;
		return false;
	}
	if (is_same_or_under(canon_trash, canon_from)) {
		if (why && cap)
			snprintf(why, cap, "Cannot move a folder that holds Compost");
		errno = EINVAL;
		return false;
	}

	char files_dir[PATH_MAX], info_dir[PATH_MAX];
	if (!join_path(files_dir, canon_trash, "files") ||
	    !join_path(info_dir, canon_trash, "info")) {
		if (why && cap)
			snprintf(why, cap, "Compost path is too long");
		errno = ENAMETOOLONG;
		return false;
	}
	int files_fd = open(files_dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	int info_fd = open(info_dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (files_fd < 0 || info_fd < 0) {
		int err = errno;
		if (files_fd >= 0)
			close(files_fd);
		if (info_fd >= 0)
			close(info_fd);
		if (why && cap)
			snprintf(why, cap, "Cannot open Compost: %s", strerror(err));
		errno = err;
		return false;
	}

	char encoded[PATH_MAX * 3];
	if (!percent_encode(canon_from, encoded, sizeof encoded)) {
		close(files_fd);
		close(info_fd);
		if (why && cap)
			snprintf(why, cap, "That path is too long");
		errno = ENAMETOOLONG;
		return false;
	}

	char when[32] = "1970-01-01T00:00:00";
	time_t now = time(NULL);
	struct tm tm_now;
	if (localtime_r(&now, &tm_now))
		(void)strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%S", &tm_now);

	char content[PATH_MAX * 3 + 128];
	int clen = snprintf(content, sizeof content,
	                    "[Trash Info]\nPath=%s\nDeletionDate=%s\n",
	                    encoded, when);
	if (clen < 0 || (size_t)clen >= sizeof content) {
		close(files_fd);
		close(info_fd);
		if (why && cap)
			snprintf(why, cap, "That path is too long");
		errno = ENAMETOOLONG;
		return false;
	}

	/* Leave room for ".trashinfo" (10 bytes) and up to ".1000000" (8 bytes). */
	char base_short[NAME_MAX - TRASHINFO_EXT_LEN - 8 + 1];
	utf8_trunc(name, base_short, sizeof base_short - 1);
	if (!base_short[0])
		snprintf(base_short, sizeof base_short, "entry");

	char cand[NAME_MAX - TRASHINFO_EXT_LEN + 1];
	char info_name[NAME_MAX + 1];
	int fd = -1;
	for (unsigned n = 1; n <= 1000000; n++) {
		if (n == 1)
			snprintf(cand, sizeof cand, "%s", base_short);
		else
			snprintf(cand, sizeof cand, "%s.%u", base_short, n);
		snprintf(info_name, sizeof info_name, "%s" TRASHINFO_EXT, cand);
		fd = openat(info_fd, info_name,
		            O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
		if (fd < 0) {
			if (errno == EEXIST)
				continue;
			break;
		}
		struct stat existing;
		if (fstatat(files_fd, cand, &existing, AT_SYMLINK_NOFOLLOW) == 0) {
			close(fd);
			fd = -1;
			(void)unlinkat(info_fd, info_name, 0);
			continue;
		}
		if (errno != ENOENT) {
			int err = errno;
			close(fd);
			fd = -1;
			(void)unlinkat(info_fd, info_name, 0);
			errno = err;
			break;
		}
		break;
	}
	if (fd < 0) {
		int err = errno ? errno : EEXIST;
		close(files_fd);
		close(info_fd);
		if (why && cap)
			snprintf(why, cap, "Cannot write Compost record: %s",
			         strerror(err));
		errno = err;
		return false;
	}

	bool ok = write_all(fd, content, (size_t)clen) && fsync(fd) == 0;
	int err = errno;
	if (close(fd) != 0 && ok) {
		ok = false;
		err = errno;
	}
	if (ok)
		(void)fsync(info_fd);
	else
		(void)unlinkat(info_fd, info_name, 0);
	close(files_fd);
	close(info_fd);

	if (!ok) {
		if (why && cap)
			snprintf(why, cap, "Cannot write Compost record: %s",
			         strerror(err));
		errno = err;
		return false;
	}

	op->kind = TF_OP_TRASH;
	op->move = true;
	op->replace = false;
	if (snprintf(op->from, sizeof op->from, "%s", canon_from) >=
	        (int)sizeof op->from ||
	    !join_path(op->to, files_dir, cand) ||
	    !join_path(op->info, info_dir, info_name)) {
		char info_full[PATH_MAX];
		if (join_path(info_full, info_dir, info_name))
			(void)unlink(info_full);
		if (why && cap)
			snprintf(why, cap, "Compost path is too long");
		errno = ENAMETOOLONG;
		return false;
	}
	return true;
}

bool tf_trash_restore_prepare(const char *trash_dir, const char *trash_name,
                              struct tf_op *op, char *why, size_t cap)
{
	memset(op, 0, sizeof *op);
	if (why && cap)
		why[0] = '\0';

	struct tf_trash_info info;
	if (!tf_trash_read_info(trash_dir, trash_name, &info, why, cap))
		return false;

	char from[PATH_MAX], info_path[PATH_MAX];
	if (snprintf(from, sizeof from, "%s/files/%s", trash_dir, trash_name) >=
	        (int)sizeof from ||
	    snprintf(info_path, sizeof info_path, "%s/info/%s" TRASHINFO_EXT,
	             trash_dir, trash_name) >= (int)sizeof info_path) {
		if (why && cap)
			snprintf(why, cap, "Compost path is too long");
		errno = ENAMETOOLONG;
		return false;
	}
	struct stat st;
	if (lstat(from, &st) != 0) {
		if (why && cap)
			snprintf(why, cap, "%s is no longer in Compost", trash_name);
		return false;
	}

	op->kind = TF_OP_RESTORE;
	op->move = true;
	op->replace = false;
	snprintf(op->from, sizeof op->from, "%s", from);
	snprintf(op->to, sizeof op->to, "%s", info.path);
	snprintf(op->info, sizeof op->info, "%s", info_path);
	return true;
}

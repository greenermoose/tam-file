/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copy, move and rename without losing data.
 *
 * A copy is built under a hidden temporary name beside its destination,
 * synced, then renamed into place. A move to another filesystem is such a
 * copy, after which each source entry is removed only once its copy has been
 * read back and found the same. Whatever stops a job, the source is whole or
 * the copy is.
 */
#ifndef TAM_FILE_OPS_H
#define TAM_FILE_OPS_H

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

enum tf_op_kind {
	TF_OP_COPY = 0,
	TF_OP_MOVE,
	TF_OP_TRASH,
	TF_OP_RESTORE
};

struct tf_op {
	enum tf_op_kind kind;
	bool move;
	bool replace; /* a file at `to` may be replaced: the person said yes */
	char from[PATH_MAX];
	char to[PATH_MAX];   /* the whole new path, not the folder it goes in */
	char info[PATH_MAX]; /* .trashinfo path for TRASH / RESTORE, or "" */
};

enum tf_check {
	TF_CHECK_OK = 0,
	TF_CHECK_EXISTS, /* a file is there: ask, then set `replace` */
	TF_CHECK_REFUSED
};

/* Look before starting. `why` says why not, or names what is there. */
enum tf_check tf_op_check(const struct tf_op *op, char *why, size_t cap);

enum tf_status {
	TF_DONE = 0,
	TF_CANCELLED,  /* nothing changed */
	TF_FAILED,     /* nothing changed */
	TF_INCOMPLETE  /* the copy is whole; some of the source was kept */
};

struct tf_result {
	enum tf_status status;
	int error;                /* errno, or 0 */
	char what[NAME_MAX + 64]; /* the entry or step concerned */
};

/* The points a job passes, for tests that stop it at each one. */
enum tf_stage {
	TF_STAGE_SCAN = 0,
	TF_STAGE_COPY,   /* before each entry and each block of a file */
	TF_STAGE_PLACE,  /* the copy is whole, not yet under its name */
	TF_STAGE_PLACED, /* under its name; the source is untouched */
	TF_STAGE_PRUNE,  /* before each source entry is removed */
	TF_STAGE_COUNT
};

struct tf_hooks {
	void (*stage)(void *ctx, enum tf_stage stage);
	void (*progress)(void *ctx, uint64_t done, uint64_t total);
	bool (*cancelled)(void *ctx);
	void *ctx;
	bool force_copy; /* move as between filesystems */
};

/* Do the job here and now. `hooks` may be NULL. */
void tf_op_run(const struct tf_op *op, const struct tf_hooks *hooks,
               struct tf_result *result);

/* ---- The same job in a child process --------------------------------- */

struct tf_job {
	pid_t pid; /* 0: none */
	int fd;    /* readable when there is news */
	uint64_t done, total;
	struct tf_op op;
};

/* 0, or -1 with errno. */
int tf_job_start(struct tf_job *job, const struct tf_op *op);
/* Take the news. True when the job has ended, with `result` filled. */
bool tf_job_read(struct tf_job *job, struct tf_result *result);
/* Ask it to stop. It cleans up and then ends. */
void tf_job_cancel(const struct tf_job *job);
/* Stop it and wait until it has. */
void tf_job_stop(struct tf_job *job, struct tf_result *result);

#endif

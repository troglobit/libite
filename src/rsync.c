/* Micro "rsync" implementation.
 *
 * Copyright (c) 2011-2021  Joachim Wiberg <troglobit@gmail.com>
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

/**
 * @file rsync.c
 * @author Joachim Wiberg
 * @date 2011-2021
 * @copyright ISC License
 */

#include <errno.h>
#include <fcntl.h>	/* AT_* macros */
#include <libgen.h>	/* dirname() */
#include <stdlib.h>	/* NULL, free() */
#include <string.h>	/* strlen() */
#include <strings.h>	/* rindex() */
#include <stdio.h>
#include <sys/param.h>	/* MAX(), isset(), setbit(), TRUE, FALSE, et consortes. :-) */
#include <sys/stat.h>
#include <sys/types.h>

#include "lite.h"

static int copy(char *src, char *dst, int opt);
static int failed(int *err);
static char *join(const char *dir, const char *name);
static char *mdir(char *dir, char *name, struct stat *st, int opt);
static int prune(char *dst, char **new_files, int new_num);
static int islink(const char *path);
static int set_mtime(char *fn, struct stat *st);


/**
 * Synchronize contents and optionally remove non-existing backups
 * @param src     Source directory
 * @param dst     Destination directory
 * @param opt     An option mask of ::LITE_FOPT_RSYNC_DELETE, ::LITE_FOPT_KEEP_MTIME,
 *                ::LITE_FOPT_RSYNC_LINKS, ::LITE_FOPT_RSYNC_DIRLINKS,
 *                ::LITE_FOPT_NOSUID
 * @param filter  Optional filtering function for source directory.
 *
 * This is a miniature implementation of the famous rsync for local use
 * only.  In fact, it is not even a true rsync since it copies all files
 * from @p src to @p dst.  The ::LITE_FOPT_RSYNC_DELETE @p opt flag is
 * useful for creating backups, when set all files removed from src
 * since last backup are pruned from the destination (backup) directory.
 *
 * The @p opt parameter to rsync() is an option mask for the most common
 * rsync(1) options.  Previously this argument was called @p delete and
 * to maintain backwards compatibility the value 1 is reserved:
 *
 * %LITE_FOPT_RSYNC_DELETE: Prune files from @p dst that no longer exist in @p src.
 * %LITE_FOPT_KEEP_MTIME:   Preserve modification time
 * %LITE_FOPT_RSYNC_LINKS:  Recreate symlinks to files in @p dst
 * %LITE_FOPT_RSYNC_DIRLINKS: Recreate symlinks to directories too
 * %LITE_FOPT_NOSUID:       Clear set-user-ID and set-group-ID bits on files
 *
 * Symlinks in @p src are followed by default, so @p dst gets a copy of
 * what they point to.  With ::LITE_FOPT_RSYNC_LINKS a symlink to a file,
 * or a dangling symlink, is recreated in @p dst with the same target
 * text, replacing any file or symlink already there.  Symlinks to
 * directories in @p src are still followed, and what they point to is
 * copied, which may be a lot, or even the tree being copied.  Add
 * ::LITE_FOPT_RSYNC_DIRLINKS to have them recreated as well.  It does
 * nothing on its own, and @p src itself is always followed.
 *
 * With ::LITE_FOPT_RSYNC_LINKS a symlink in @p dst is never followed.
 * If one sits where a file or directory from @p src goes, it is removed
 * first.
 *
 * When @p src is a directory, so is @p dst.  It is created if it does
 * not exist, also when it is given without a slash at the end.  If
 * something else is there, rsync() fails with @c ENOTDIR.
 *
 * The filter callback, @p filter, if provided, is used to determine
 * what files to include from the source directory when backing up.  If
 * a file is to be skipped the callback should simply return zero.
 *
 * Returns:
 * POSIX OK(0), or non-zero with @a errno set on error.
 * @ingroup file
 */
int rsync(char *src, char *dst, int opt, int (*filter)(const char *file))
{
	int delete = (opt & LITE_FOPT_RSYNC_DELETE) != 0;
	int keep_mtim = (opt & LITE_FOPT_KEEP_MTIME);
	int links = LITE_FOPT_RSYNC_LINKS | LITE_FOPT_RSYNC_DIRLINKS;
	int i = 0, num = 0, result = 0, err = 0;
	char *dest = NULL;	/* Set when @src itself is copied */
	char **files;		/* Array of file names. */
	struct stat st;

	errno = 0;

	if (stat(dst, &st) && fisslashdir(dst))
		makedir(dst, 0755);

	if (!fisdir(src)) {
		if (!fexist(src))
			return 1;

		if (copy(src, dst, opt))
			return 1;

		return 0;
	}

	/* A directory goes in a directory, with or without the slash */
	if (!fisdir(dst)) {
		if (!lstat(dst, &st)) {
			errno = ENOTDIR;
			return 1;
		}
		if (makedir(dst, 0755))
			return 1;
	}

	/* Copy dir as well? */
	if (!fisslashdir(src)) {
		char *ptr = rindex(src, '/');

		if (!ptr)
			ptr = src;
		else
			ptr++;

		if (stat(src, &st))
			return 1;

		dest = mdir(dst, ptr, &st, opt);
		if (!dest)
			return 1;
		dst = dest;
	}

	num = dir(src, "", filter, &files, 0);
	for (i = 0; i < num; i++) {
		char *source = join(src, files[i]);

		if (!source) {
			result += failed(&err);
			continue;
		}

		/* Recursively copy sub-directries, unless it is a link to keep */
		if (fisdir(source) && !((opt & links) == links && islink(source))) {
			char *subdir = join(source, "");
			char *dst2 = NULL;
			struct stat sb;

			if (!subdir || stat(subdir, &sb)              ||
			    !(dst2 = mdir(dst, files[i], &sb, opt))  ||
			    rsync(subdir, dst2, opt, filter))
				result += failed(&err);

			if (dst2 && keep_mtim)
				set_mtime(dst2, &sb);

			free(subdir);
			free(dst2);
		} else if (copy(source, dst, opt)) {
			result += failed(&err);
		}

		free(source);
	}

	if (dest && keep_mtim)
		set_mtime(dest, &st);

	/* We ignore any errors from the pruning, that phase albeit useful is only
	 * cosmetic. --Jocke 2011-03-24 */
	if (delete)
		prune(dst, files, num);

	if (num) {
		for (i = 0; i < num; i++)
			free(files[i]);
		free(files);
	}
	free(dest);

	/* Copying the entries that came after a failure cleared errno */
	if (err)
		errno = err;

	return result;
}

/* Leaves errno alone, a missing @path is not an error to rsync() */
static int islink(const char *path)
{
	int rc, saved_errno = errno;
	struct stat st;

	rc = !lstat(path, &st) && S_ISLNK(st.st_mode);
	errno = saved_errno;

	return rc;
}

static int copy(char *src, char *dst, int opt)
{
	char *dest = NULL, *temp = NULL, *file = NULL;
	int result = 1, saved_errno, made_temp = 0;
	int copt = opt & (LITE_FOPT_KEEP_MTIME | LITE_FOPT_NOSUID);

	if (!(opt & LITE_FOPT_RSYNC_LINKS)) {
		copyfile(src, dst, 0, copt);
		return errno ? 1 : 0;
	}
	copt |= LITE_FOPT_COPYFILE_SYM;

	if (fisdir(dst)) {
		char *base = strrchr(src, '/');

		if (asprintf(&dest, "%s%s%s", dst, fisslashdir(dst) ? "" : "/", base ? base + 1 : src) < 0)
			return 1;
	} else {
		dest = strdup(dst);
		if (!dest)
			return 1;
	}

	/*
	 * A link in the destination, e.g. from a previous run, may point
	 * anywhere.  Remove it so copyfile() cannot write through it.
	 */
	if (islink(dest) && !islink(src))
		unlink(dest);

	copyfile(src, dst, 0, copt);
	if (errno != EEXIST) {
		result = errno ? 1 : 0;
		goto exit;
	}

	/* Replace an existing destination only after the new link is ready. */
	if (asprintf(&temp, "%s/.rsync-XXXXXX", dirname(strdupa(dest))) < 0)
		goto exit;
	if (!mkdtemp(temp))
		goto exit;
	made_temp = 1;
	if (asprintf(&file, "%s/link", temp) < 0)
		goto exit;

	copyfile(src, file, 0, copt);
	if (errno)
		goto exit;
	result = rename(file, dest) != 0;

exit:
	saved_errno = errno;
	if (file)
		unlink(file);
	if (made_temp)
		rmdir(temp);
	free(file);
	free(temp);
	free(dest);
	errno = saved_errno;

	return result;
}

/* Returns dir/name in a malloc()'ed string, see paste() for details */
static char *join(const char *dir, const char *name)
{
	size_t len = strlen(dir) + strlen(name) + 2;
	char *path;

	path = malloc(len);
	if (path)
		paste(path, len, dir, name);

	return path;
}

/* Remember the first error, for rsync() to report when it is done */
static int failed(int *err)
{
	if (!*err)
		*err = errno;

	return 1;
}

/* Creates dir/name @mode, returns the path in a malloc()'ed string */
static char *mdir(char *dir, char *name, struct stat *st, int opt)
{
	char *path;

	path = join(dir, name);
	if (!path)
		return NULL;

	/* Same as in copy(), do not descend into a stale link. */
	if ((opt & LITE_FOPT_RSYNC_LINKS) && islink(path))
		unlink(path);

	if (mkdir(path, st->st_mode)) {
		if (EEXIST != errno) {
			int saved = errno;

			free(path);
			errno = saved;
			return NULL;
		}

		errno = 0;
	}

	return path;
}


static int find(char *file, char **files, int num)
{
	int n;

	for (n = 0; n < num; n++)
		if (!strncmp (files[n], file, MAX(strlen(files[n]), strlen(file))))
			return 1;

	return 0;
}


/* Prune old files, no longer existing on source, from destination directory. */
static int prune(char *dst, char **new_files, int new_num)
{
	int num, result = 0;
	char **files;

	num = dir(dst, "", NULL, &files, 0);
	if (num) {
		int i;

		for (i = 0; i < num; i++) {
			if (!find(files[i], new_files, new_num)) {
				char *name = join(dst, files[i]);

				if (name) {
					if (remove(name))
						result++;
					free(name);
				}
			}
			free(files[i]);
		}
		free(files);
	}

	return result;
}

static int set_mtime(char *fn, struct stat *st)
{
	struct timespec tv[2];

	tv[0] = st->st_atim;
	tv[1] = st->st_mtim;

	return utimensat(AT_FDCWD, fn, tv, AT_SYMLINK_NOFOLLOW);
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

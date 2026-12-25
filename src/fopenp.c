/* Open a file for writing, with a given mode and group
 *
 * Copyright (c) 2016-2026  Joachim Wiberg <troglobit@gmail.com>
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
 * @file fopenp.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <fcntl.h>
#include <grp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "lite.h"

/**
 * Open a file for writing, with a given mode and group
 * @param path   File to create, or truncate
 * @param mode   Mode of the file, e.g., 0640, not affected by the umask
 * @param group  Group to own the file, or @c NULL for no change
 *
 * A daemon running with a restrictive umask can use this for the few
 * files that others need to read, e.g., a configuration file for a
 * daemon running as another user.
 *
 * The file is opened like fopen() with mode "w".  If @p group does not
 * exist, or the mode or group cannot be set, the function fails.  In
 * the latter case the file exists and is empty.
 *
 * @returns A @c FILE pointer, or @c NULL with @a errno set on error.
 * @c ENOENT can also mean that @p group does not exist.
 * @ingroup file
 */
FILE *fopenp(const char *path, mode_t mode, const char *group)
{
	gid_t gid = -1;
	FILE *fp;
	int fd;

	if (!path) {
		errno = EINVAL;
		return NULL;
	}

	if (group) {
		struct group *gr;

		errno = 0;
		gr = getgrnam(group);
		if (!gr) {
			if (!errno)
				errno = ENOENT;
			return NULL;
		}
		gid = gr->gr_gid;
	}

	/* Created with @mode, less the umask, so never wider than asked for */
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);
	if (fd < 0)
		return NULL;

	if (fdperm(fd, mode, -1, gid) || !(fp = fdopen(fd, "w"))) {
		int saved = errno;

		close(fd);
		errno = saved;
		return NULL;
	}

	return fp;
}

/**
 * Open a file for writing, with formatted path, a given mode and group
 * @param mode   Mode of the file, e.g., 0640, not affected by the umask
 * @param group  Group to own the file, or @c NULL for no change
 * @param fmt    Formatted string to be composed into a pathname
 *
 * Like fopenp(), with the path composed from @p fmt and the arguments
 * that follow it.
 *
 * @returns A @c FILE pointer, or @c NULL with @a errno set on error.
 * @ingroup file
 */
FILE *fopenfp(mode_t mode, const char *group, const char *fmt, ...)
{
	va_list ap;
	char *path;
	FILE *fp;
	int len, saved;

	va_start(ap, fmt);
	len = vasprintf(&path, fmt, ap);
	va_end(ap);
	if (len < 0)
		return NULL;

	fp = fopenp(path, mode, group);
	saved = errno;
	free(path);
	errno = saved;

	return fp;
}

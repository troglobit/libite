/* mkpath() -- Create all components leading up to a given directory
 *
 * Copyright (c) 2013-2021  Joachim Wiberg <troglobit@gmail.com>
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
 * @file makepath.c
 * @author Joachim Wiberg
 * @date 2013-2021
 * @copyright ISC License
 */

#include <errno.h>
#include <libgen.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "lite.h"

/* With exact set, directories get mode whatever the umask */
static int do_mkpath(const char *dir, mode_t mode, int exact)
{
	struct stat sb;

	if (!dir) {
		errno = EINVAL;
		return -1;
	}

	if (!stat(dir, &sb)) {
		if (S_ISDIR(sb.st_mode))
			return 0;

		errno = ENOTDIR;
		return -1;
	}

	do_mkpath(dirname(strdupa(dir)), mode, exact);

	if (mkdir(dir, mode))
		return -1;

	return exact ? chmod(dir, mode) : 0;
}

/**
 * makepath() but takes a mode_t argument.
 * @param dir   Directory to created, relative or absolute
 * @param mode  A &mode_t mode to create @a dir with
 *
 * Directories are created with exactly @a mode, the process umask is
 * not applied like it is for mkdir(2).  If @a dir exists but is not a
 * directory, the call fails with @c ENOTDIR.
 *
 * @returns POSIX OK(0) on success, otherwise -1 with @a errno set.
 * @ingroup file
 */
int mkpath(const char *dir, mode_t mode)
{
	return do_mkpath(dir, mode, 1);
}

/**
 * Formatted version of mkpath().
 * @param mode  A mode_t mode to create directories with
 * @param fmt   Formatted string to be composed into a pathname
 *
 * @note Notice the swapped arguments, compared to mkpath()!
 *
 * @returns POSIX OK(0) on success, otherwise -1 with @a errno set.
 * @ingroup file
 */
int fmkpath(mode_t mode, const char *fmt, ...)
{
	va_list ap;
	char *path;
	int len;

	va_start(ap, fmt);
	len = vsnprintf(NULL, 0, fmt, ap);
	va_end(ap);

	path = alloca(len + 1);
	if (!path) {
		errno = ENOMEM;
		return -1;
	}

	va_start(ap, fmt);
	len = vsnprintf(path, len + 1, fmt, ap);
	va_end(ap);

	return mkpath(path, mode);
}

/**
 * Create all components of the specified directory.
 * @param dir  Directory to create.
 *
 * Directories are created with mode 0777 less the process umask, like
 * mkdir -p does.
 *
 * @note It is strongly recommended to use mkpath() over this function
 * since it has the @a mode argument, while the mode here depends on the
 * umask of the caller.
 *
 * @returns POSIX OK (0) on success, otherwise -1 and @a errno set
 * appropriately.
 * 
 * @exception EINVAL on bad argument, or
 * @exception ENOMEM when it fails allocating temporary memory.
 *
 * For other error codes see the mkdir(2) syscall description.
 * @ingroup file
 */
int makepath(const char *dir)
{
	return do_mkpath(dir, 0777, 0);
}

/**
 * Create the directory a file is to be created in
 * @param path  Path to a file, which does not have to exist
 * @param mode  A mode_t mode to create directories with
 *
 * Like mkpath() for the directory part of @p path, everything before
 * the last slash.  A @p path without a directory part needs nothing
 * created, which is not an error.
 *
 * @returns POSIX OK(0) on success, otherwise -1 with @a errno set.
 * @ingroup file
 */
int mkparent(const char *path, mode_t mode)
{
	int len;

	if (!path) {
		errno = EINVAL;
		return -1;
	}

	len = dirlen(path);
	if (!len)
		return 0;

	return mkpath(strndupa(path, len), mode);
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

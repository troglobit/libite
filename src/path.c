/* Path helpers: basename and joining of path components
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
 * @file path.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "lite.h"

/**
 * Find the file name in a path, without modifying the path
 * @param path  Path to a file
 *
 * Unlike basename(3) this function never modifies @p path, the result
 * points into it.  That also means a trailing slash cannot be skipped:
 * for "/usr/lib/" the result is the empty string.
 *
 * @returns Pointer to the character after the last slash in @p path,
 * @p path itself if it has no slash, or @c NULL if @p path is @c NULL.
 * @ingroup file
 */
const char *basenm(const char *path)
{
	const char *slash;

	if (!path)
		return NULL;

	slash = strrchr(path, '/');
	if (slash)
		return slash + 1;

	return path;
}

/**
 * Join a directory and a file name with exactly one slash
 * @param buf   Buffer for the resulting path
 * @param len   Size of @p buf, in bytes
 * @param dir   Directory, with or without trailing slash, may be @c NULL
 * @param file  File name, with or without leading slash, may be @c NULL
 *
 * A slash is added between @p dir and @p file only if neither brings
 * one.  The result is NUL terminated, provided @p len is not zero.
 *
 * @returns Like snprintf(), the length of the full path.  A value of
 * @p len or more means the result was truncated.
 * @ingroup file
 */
int paste(char *buf, size_t len, const char *dir, const char *file)
{
	int slashes;

	if (!dir)
		dir = "";
	if (!file)
		file = "";

	slashes = fisslashdir(dir) + (file[0] == '/');
	if (slashes == 2)
		file++;

	return snprintf(buf, len, "%s%s%s", dir, slashes ? "" : "/", file);
}

/**
 * Length of the directory part of a path
 * @param path  Path to a file
 *
 * The directory part is what precedes the last slash in @p path, so
 * for "/etc/fstab" the result is 4.  For a file in the root directory,
 * e.g., "/fstab", it is the slash itself and the result is 1.  Use with
 * the precision of printf(), "%.*s", or with strlcpy().  See dirnm()
 * for a copy of the directory part.
 *
 * The result is always shorter than @p path, so a loop that walks up
 * the directories of a path ends, with the root directory as its last
 * stop for an absolute path.
 *
 * @returns Number of characters in the directory part of @p path.  Zero
 * if it has no slash, is the root directory, or is @c NULL.
 * @ingroup file
 */
int dirlen(const char *path)
{
	const char *slash;

	if (!path)
		return 0;

	slash = strrchr(path, '/');
	if (!slash)
		return 0;

	/* The root is the directory of "/fstab", but has none itself */
	if (slash == path)
		return path[1] != 0;

	return slash - path;
}

/**
 * Copy the directory part of a path, without modifying the path
 * @param buf   Buffer for the directory
 * @param len   Size of @p buf, in bytes
 * @param path  Path to a file
 *
 * Like dirname(3), but never modifies @p path and never returns a
 * pointer to static memory.  The directory is what precedes the last
 * slash in @p path, see dirlen().  Like basenm() it does not skip a
 * trailing slash, so for "/usr/lib/" the result is "/usr/lib".
 *
 * A @p path without a slash, also @c NULL, gives ".", and the root
 * directory gives "/".
 *
 * @returns @p buf, or @c NULL with @a errno set to @c EINVAL if there
 * is no buffer, or @c ENAMETOOLONG if the directory does not fit, in
 * which case @p buf is the empty string.
 * @ingroup file
 */
char *dirnm(char *buf, size_t len, const char *path)
{
	const char *dir = path;
	size_t dlen = dirlen(path);

	if (!buf || !len) {
		errno = EINVAL;
		return NULL;
	}

	if (!dlen) {
		dir  = path && path[0] == '/' ? "/" : ".";
		dlen = 1;
	}

	if (dlen >= len) {
		buf[0] = 0;
		errno = ENAMETOOLONG;
		return NULL;
	}

	memcpy(buf, dir, dlen);
	buf[dlen] = 0;

	return buf;
}

/**
 * Check if a path is a directory, or below it
 * @param path  Path to check
 * @param dir   Directory, with or without trailing slashes
 *
 * Compares whole path components, so "/dev/shm" and "/dev" are below
 * "/dev", but "/devices" is not.  The strings are compared as they are,
 * nothing is looked up in the file system, so "..", symlinks, and
 * repeated slashes in @p path are not resolved.
 *
 * @returns @c TRUE(1) if @p path is @p dir or below it, otherwise
 * @c FALSE(0).
 * @ingroup file
 */
int below(const char *path, const char *dir)
{
	size_t len;

	if (!path || !dir || !dir[0])
		return 0;

	len = strlen(dir);
	while (len > 1 && dir[len - 1] == '/')
		len--;

	if (strncmp(path, dir, len))
		return 0;

	/* The root is above every absolute path */
	return dir[len - 1] == '/' || !path[len] || path[len] == '/';
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

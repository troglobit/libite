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
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

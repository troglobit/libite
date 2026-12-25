/* Check if a directory is empty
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
 * @file dirempty.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <dirent.h>
#include <string.h>

#include "lite.h"

/**
 * Check if a directory is empty
 * @param path  Path to a directory
 *
 * @returns @c TRUE(1) if @p path is a directory with nothing in it,
 * otherwise @c FALSE(0).  Also when @p path is not a directory, or
 * cannot be read.
 * @ingroup file
 */
int is_dir_empty(const char *path)
{
	struct dirent *d;
	int empty = 1;
	DIR *dir;

	if (!path)
		return 0;

	dir = opendir(path);
	if (!dir)
		return 0;

	while (empty && (d = readdir(dir)))
		empty = !strcmp(d->d_name, ".") || !strcmp(d->d_name, "..");
	closedir(dir);

	return empty;
}

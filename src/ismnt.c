/* Check if a directory is a mount point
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
 * @file ismnt.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <mntent.h>
#include <stdio.h>
#include <string.h>

#include "lite.h"

/**
 * Check if a directory is listed as a mount point
 * @param file  File to check, in fstab(5) format, e.g., @c /proc/mounts
 * @param dir   Mount point to look for
 * @param opt   Mount option the entry must have, e.g., "rw", or @c NULL
 *
 * If @p dir is listed more than once the last entry counts, which in
 * @c /proc/mounts is the mount on top, the one in effect.
 *
 * @returns @c TRUE(1) if @p dir is listed in @p file, with @p opt if
 * given, otherwise @c FALSE(0).  Also when @p file cannot be read.
 * @ingroup file
 */
int ismnt(const char *file, const char *dir, const char *opt)
{
	struct mntent mount, *mnt;
	char buf[BUFSIZ];
	int found = 0;
	FILE *fp;

	if (!file || !dir)
		return 0;

	fp = setmntent(file, "r");
	if (!fp)
		return 0;

	while ((mnt = getmntent_r(fp, &mount, buf, sizeof(buf)))) {
		if (strcmp(mnt->mnt_dir, dir))
			continue;

		found = !opt || hasmntopt(mnt, opt);
	}
	endmntent(fp);

	return found;
}

/**
 * Check if a directory is a mount point
 * @param dir  Directory to check
 *
 * Looks for @p dir in @c /proc/mounts, so @c /proc must be mounted.
 *
 * @returns @c TRUE(1) if @p dir is a mount point, otherwise @c FALSE(0).
 * @ingroup file
 */
int fismnt(const char *dir)
{
	return ismnt("/proc/mounts", dir, NULL);
}

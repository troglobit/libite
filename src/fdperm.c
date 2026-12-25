/* Set mode and owner of an open file, or a directory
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
 * @file fdperm.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "lite.h"

/**
 * Set mode and owner of an open file
 * @param fd    File descriptor
 * @param mode  New mode, or 0 to keep the current mode
 * @param uid   New owner, or -1 to keep the current owner
 * @param gid   New group, or -1 to keep the current group
 *
 * Only what differs from the current mode and owner is changed.  A file
 * that already is as requested is not touched, so the function works
 * also when the file is immutable or on a read-only file system.
 *
 * @returns POSIX OK(0) on success, or -1 with @a errno set on error.
 * @ingroup file
 */
int fdperm(int fd, mode_t mode, uid_t uid, gid_t gid)
{
	struct stat st;
	int chowned = 0;
	int rc;

	rc = fstat(fd, &st);
	if (!rc && ((uid != (uid_t)-1 && st.st_uid != uid) ||
		    (gid != (gid_t)-1 && st.st_gid != gid))) {
		rc = fchown(fd, uid, gid);
		chowned = 1;
	}

	/* fchown() may have cleared the set-user-ID and set-group-ID bits */
	if (!rc && mode && (chowned || (st.st_mode & 07777) != mode))
		rc = fchmod(fd, mode);

	return rc;
}

/**
 * Set mode and owner of a directory
 * @param path  Path to an existing directory
 * @param mode  New mode, or 0 to keep the current mode
 * @param uid   New owner, or -1 to keep the current owner
 * @param gid   New group, or -1 to keep the current group
 *
 * Like fdperm(), for a directory.  A symlink at @p path is not
 * followed, so the change can only land on the directory itself.
 *
 * @returns POSIX OK(0) on success, or -1 with @a errno set on error,
 * e.g., @c ENOTDIR if @p path is not a directory.  For a symlink it is
 * @c ENOTDIR on Linux and @c ELOOP on other systems.
 * @ingroup file
 */
int dirperm(const char *path, mode_t mode, uid_t uid, gid_t gid)
{
	int fd, rc, saved;

	if (!path) {
		errno = EINVAL;
		return -1;
	}

	fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (fd < 0)
		return -1;

	rc = fdperm(fd, mode, uid, gid);
	saved = errno;
	close(fd);
	errno = saved;

	return rc;
}

/* Change owner of a file or directory tree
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
 * @file chownr.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <dirent.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "lite.h"

/*
 * Change owner of name in dir, and of everything below it if it is a
 * directory.  An entry that fails does not stop the others, the first
 * error is the one reported.
 *
 * The entry is opened first, so that what is checked, changed, and
 * descended into is the same file even if name is replaced meanwhile.
 * A directory is changed last, when the new owner can no longer add to
 * what is being walked.
 */
static int chown_at(int dir, const char *name, uid_t uid, gid_t gid)
{
	int fd, saved = 0;
	struct stat st;

	fd = openat(dir, name, O_PATH | O_NOFOLLOW | O_CLOEXEC);
	if (fd == -1)
		return -1;

	if (fstat(fd, &st)) {
		saved = errno;
		goto done;
	}

	if (S_ISDIR(st.st_mode)) {
		int sub = openat(fd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
		DIR *dp = sub == -1 ? NULL : fdopendir(sub);
		struct dirent *d;

		if (!dp) {
			saved = errno;
			if (sub != -1)
				close(sub);
		}

		while (dp && (d = readdir(dp))) {
			if (!strcmp(d->d_name, ".") || !strcmp(d->d_name, ".."))
				continue;

			if (chown_at(sub, d->d_name, uid, gid) && !saved)
				saved = errno;
		}
		if (dp)
			closedir(dp);
	}

	if (((uid != (uid_t)-1 && st.st_uid != uid) ||
	     (gid != (gid_t)-1 && st.st_gid != gid)) &&
	    fchownat(fd, "", uid, gid, AT_EMPTY_PATH) && !saved)
		saved = errno;
done:
	close(fd);
	if (saved) {
		errno = saved;
		return -1;
	}

	return 0;
}

/**
 * Change owner of a file or directory tree, like chown -R
 * @param path  File or directory
 * @param uid   New owner, or -1 to keep the current owner
 * @param gid   New group, or -1 to keep the current group
 *
 * Changes the owner of @p path, and of everything below it if it is a
 * directory.  Symlinks are never followed, the owner of the link itself
 * is changed.  Only what differs is changed, see fdperm().
 *
 * If something cannot be changed, the function carries on with the
 * rest and reports the first error.
 *
 * @note A @p path ending with a slash is followed if it is a symlink,
 * like for any system call.  Hard links are changed like other files,
 * and a hard link changes the file it shares with links elsewhere.  On
 * a tree where an untrusted user can create files, rely on the
 * fs.protected_hardlinks sysctl being set, as it is by default on most
 * Linux systems, or do not use this function.
 *
 * @returns POSIX OK(0) on success, or -1 with @a errno set on error.
 * @ingroup file
 */
int chownr(const char *path, uid_t uid, gid_t gid)
{
	if (!path) {
		errno = EINVAL;
		return -1;
	}

	return chown_at(AT_FDCWD, path, uid, gid);
}

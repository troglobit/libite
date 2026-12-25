/* Recursively remove files and directories, like rm -rf
 *
 * Copyright (c) 2024-2026  Joachim Wiberg <troglobit@gmail.com>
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
 * @file rmrf.c
 * @author Joachim Wiberg
 * @date 2024-2026
 * @copyright ISC License
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int empty(int fd);

/* Remove name in dir, descending first if it is a directory */
static int rm(int dir, const char *name)
{
	struct stat st;
	int fd;

	if (fstatat(dir, name, &st, AT_SYMLINK_NOFOLLOW))
		return errno == ENOENT ? 0 : -1;

	if (!S_ISDIR(st.st_mode))
		return unlinkat(dir, name, 0);

	fd = openat(dir, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (fd == -1)
		return -1;

	if (empty(fd))
		return -1;

	return unlinkat(dir, name, AT_REMOVEDIR);
}

/*
 * Remove everything in the directory open on fd, which is closed.  An
 * entry that cannot be removed does not stop the others, the first
 * error is the one reported.
 */
static int empty(int fd)
{
	struct dirent *d;
	int saved = 0;
	DIR *dir;

	dir = fdopendir(fd);
	if (!dir) {
		saved = errno;
		close(fd);
		errno = saved;
		return -1;
	}

	while ((d = readdir(dir))) {
		if (!strcmp(d->d_name, ".") || !strcmp(d->d_name, ".."))
			continue;

		if (rm(dirfd(dir), d->d_name) && !saved)
			saved = errno;
	}
	closedir(dir);

	if (saved) {
		errno = saved;
		return -1;
	}

	return 0;
}

/**
 * Empty a directory, but keep the directory itself
 * @param path  Directory to empty
 *
 * Removes everything below @p path, recursively.  Symlinks are removed,
 * never followed.  If something cannot be removed, e.g., a mount point,
 * the function carries on with the rest and reports the first error.
 *
 * @returns POSIX OK(0), also when @p path does not exist, or -1 with
 * @a errno set on error.
 * @ingroup file
 */
int rmcontents(const char *path)
{
	int fd;

	if (!path) {
		errno = EINVAL;
		return -1;
	}

	fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (fd == -1)
		return errno == ENOENT ? 0 : -1;

	return empty(fd);
}

/**
 * Remove a file or directory, recursively, like rm -rf
 * @param path  File or directory to remove
 *
 * Symlinks are removed, never followed.  If something cannot be
 * removed, e.g., a mount point, the function carries on with the rest
 * and reports the first error.
 *
 * @returns POSIX OK(0), also when @p path does not exist, or -1 with
 * @a errno set on error.
 * @ingroup file
 */
int rmrf(const char *path)
{
	if (!path) {
		errno = EINVAL;
		return -1;
	}

	return rm(AT_FDCWD, path);
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

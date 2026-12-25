/* Fastinit (finit) copyfile() implementation.
 *
 * Copyright (c) 2008 Claudio Matsuoka <http://helllabs.org/finit/>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

/**
 * @file copyfile.c
 * @author Claudio Matsuoka
 * @date 2008
 * @copyright MIT License
 */

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include "lite.h"

/* Tests if dst is a directory, if so, reallocates dst and appends src filename returning 1 */
static int adjust_target(const char *src, char **dst)
{
	int isdir = 0;

	retry:
	if (fisdir(*dst)) {
		int slash = 0;
		const char *ptr = basenm(src);
		char *tmp;

		tmp = malloc(strlen(*dst) + strlen(ptr) + 2);
		if (!tmp) {
			errno = EISDIR;
			return 0;
		}

		isdir = 1;	/* Free dst before exit! */
		slash = fisslashdir(*dst);

		sprintf(tmp, "%s%s%s", *dst, slash ? "" : "/", ptr);
		*dst = tmp;
	} else {
		struct stat st;

		if (stat(*dst, &st) && fisslashdir(*dst)) {
			makedir(*dst, 0755);
			goto retry;
		}
	}

	return isdir;
}

/* Copy up to num bytes, stops at EOF.  Returns bytes copied, or -1 */
static ssize_t do_copy(int in, int out, size_t num, char *buffer, size_t len,
		       copyfile_cb_t cb, void *arg)
{
	size_t total = num;
	ssize_t size = 0;

	while (num > 0) {
		size_t count = num > len ? len : num;
		ssize_t ret, off = 0;

		ret = read(in, buffer, count);
		if (ret == -1) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (ret == 0)
			break;

		while (off < ret) {
			ssize_t n = write(out, buffer + off, ret - off);

			if (n == -1) {
				if (errno == EINTR)
					continue;
				return -1;
			}
			off += n;
		}

		size += ret;
		num  -= ret;

		if (cb && cb(size, total, arg)) {
			errno = ECANCELED;
			return -1;
		}
	}

	return size;
}

static void set_mtime(int in, int out)
{
	struct stat st;
	struct timespec tv[2];

	if (fstat(in, &st))
		return;

	tv[0] = st.st_atim;
	tv[1] = st.st_mtim;
	futimens(out, tv);
}

/**
 * Copy a file to another.
 * @param src Full path name to source file.
 * @param dst Full path name to target file.
 * @param len Number of bytes to copy, zero (0) for entire file.
 * @param opt An option mask of ::LITE_FOPT_COPYFILE_SYM, ::LITE_FOPT_KEEP_MTIME,
 *            ::LITE_FOPT_NOSUID, ::LITE_FOPT_NOFOLLOW
 *
 * This is a C implementation of the command line cp(1) utility.  It is one
 * of the classic missing links in the UNIX C library.  This version is from
 * the finit project, http://helllabs.org/finit/, which is a reimplementation
 * of fastinit for the Asus EeePC.
 *
 * The @a opt field replaces the @a sym argument in previous releases
 * and works as follows.  To maintain backwards compatibility with @a
 * sym the ::LITE_FOPT_COPYFILE_SYM has a value of @c 1.  Supported
 * option flags are:
 *
 * - ::LITE_FOPT_COPYFILE_SYM  Recreate symlink or follow to copy target
 * - ::LITE_FOPT_KEEP_MTIME    Preserve modification time
 * - ::LITE_FOPT_NOSUID        Clear set-user-ID and set-group-ID bits
 * - ::LITE_FOPT_NOFOLLOW      Fail if @a dst is a symlink
 *
 * A symlink at @a dst is followed, the copy ends up in the file it
 * points to, wherever that is.  With ::LITE_FOPT_NOFOLLOW the copy
 * fails instead, for when someone else may have put the symlink there.
 * That goes for @a dst as given, and for the file when @a dst is a
 * directory.  Symlinks further up in the path are followed, and so is
 * @a dst when it ends in a slash, that asks for the directory it leads
 * to.  The check of @a dst itself is made before the copy starts, it is
 * the open of the file that is safe from a symlink put there meanwhile.
 *
 * The copy gets the mode of @a src.  For most users the kernel clears
 * the set-user-ID and set-group-ID bits when the copy is written, but
 * not for root, and not for an empty file.  A set-user-ID program
 * copied by root is then set-user-ID root, which is rarely what is
 * wanted.  Use ::LITE_FOPT_NOSUID when copying files that are not known
 * beforehand.
 *
 * @returns The number of bytes copied, or zero, which may be an error
 * (check @a errno, see Exceptions below), but it may also indicate that
 * @a src was empty.  If reading or writing fails -1 is returned, with
 * @a errno set.  See exceptions, below.
 *
 * @exception EISDIR if @a src is a directory, since copyfile() is not recursive.
 * @exception EINVAL if @a src and @a dst are the same file.
 * @exception ELOOP if @a dst is a symlink and ::LITE_FOPT_NOFOLLOW is set.
 * @ingroup file
 */
ssize_t copyfile(const char *src, const char *dst, int len, int opt)
{
	return copyfilecb(src, dst, len, opt, NULL, NULL);
}

/**
 * Copy a file to another, with a callback to follow the progress.
 * @param src Full path name to source file.
 * @param dst Full path name to target file.
 * @param len Number of bytes to copy, zero (0) for entire file.
 * @param opt An option mask of ::LITE_FOPT_COPYFILE_SYM, ::LITE_FOPT_KEEP_MTIME,
 *            ::LITE_FOPT_NOSUID, ::LITE_FOPT_NOFOLLOW
 * @param cb  Callback, or @c NULL
 * @param arg Argument to @p cb
 *
 * Like copyfile(), but calls @p cb after every block written, with the
 * number of bytes copied so far, the number of bytes to copy, and
 * @p arg.  Use it to show progress, e.g., with progress().  The number
 * to copy is the size @p src had when the copy started, so for a file
 * that changes meanwhile the two may never meet.
 *
 * If @p cb returns non-zero the copy is cancelled.  What has been
 * written to @p dst is left there, for the caller to remove or keep.
 *
 * @returns Same as copyfile(), see it for details.
 *
 * @exception ECANCELED if @p cb cancelled the copy, the result is -1.
 * @ingroup file
 */
ssize_t copyfilecb(const char *src, const char *dst, int len, int opt, copyfile_cb_t cb, void *arg)
{
	char *buffer, *dest = (char *)dst;
	int sym = (opt & LITE_FOPT_COPYFILE_SYM) != 0;
	int keep_mtim = (opt & LITE_FOPT_KEEP_MTIME) != 0;
	mode_t mode;
	int in, out, isdir = 0, saved_errno = 0;
	size_t num;
	ssize_t size = 0;
	struct stat st, dt;

	errno = 0;

	buffer = malloc(BUFSIZ);
	if (!buffer)
		return 0;

	if (sym ? lstat(src, &st) : stat(src, &st)) {
		saved_errno = errno;
		size = -1;
		goto exit;
	}

	if (S_ISDIR(st.st_mode)) {
		saved_errno = EISDIR;	/* Error: source is a directory */
		goto exit;
	}

	/* Also a symlink to a directory, before it is taken for one below */
	if ((opt & LITE_FOPT_NOFOLLOW) && !lstat(dst, &dt) && S_ISLNK(dt.st_mode)) {
		saved_errno = ELOOP;
		goto exit;
	}

	/* Check if target is a directory, then append src filename. */
	isdir = adjust_target(src, &dest);

	/* Only try readlink() if symlink and @sym is set. */
	if (sym && (st.st_mode & S_IFMT) == S_IFLNK) {
		size = readlink(src, buffer, BUFSIZ);
		if (size > 0) {
			if (size >= (ssize_t)BUFSIZ) {
				saved_errno = ENOBUFS;
				size = -1;
			} else {
				buffer[size] = 0;
				size = !symlink(buffer, dest);
				if (!size)
					saved_errno = errno;
				else if (keep_mtim) {
					struct timespec tv[2] = { st.st_atim, st.st_mtim };

					utimensat(AT_FDCWD, dest, tv, AT_SYMLINK_NOFOLLOW);
				}
			}
		} else
			saved_errno = errno;

		/* Don't fall back to copy, that is a potentially
		 * dangerous race condition, see CWE-367. */
		goto exit;
	}

	/* 0: copy entire file */
	if (len == 0)
		num = st.st_size;
	else
		num = (size_t)len;

	in = open(src, O_RDONLY);
	if (in < 0) {
		saved_errno = errno;
		goto exit;
	}

	/* Opening the destination would empty the source */
	if (!stat(dest, &dt) && dt.st_dev == st.st_dev && dt.st_ino == st.st_ino) {
		close(in);
		saved_errno = EINVAL;
		goto exit;
	}

	mode = st.st_mode & 07777;
	if (opt & LITE_FOPT_NOSUID)
		mode &= ~(S_ISUID | S_ISGID);

	out = open(dest, O_WRONLY | O_CREAT | O_TRUNC | (opt & LITE_FOPT_NOFOLLOW ? O_NOFOLLOW : 0), mode);
	if (out < 0) {
		close(in);
		saved_errno = errno;
		goto exit;
	}

	/* open(2) applies umask, we want the source file mode */
	if (fchmod(out, mode)) {
		saved_errno = errno;
		size = -1;
		goto close_exit;
	}

	size = do_copy(in, out, num, buffer, BUFSIZ, cb, arg);
	if (size < 0)
		saved_errno = errno;
	else if (keep_mtim)
		set_mtime(in, out);

close_exit:
	if (close(out) && size >= 0) {
		saved_errno = errno;
		size = -1;
	}
	close(in);

exit:
	free(buffer);
	if (isdir)
		free(dest);
	errno = saved_errno;

	return size;
}

/**
 * Move a file to another location
 * @param src Source file.
 * @param dst Target file, or location.
 *
 * This is a C implementation of the command line mv(1) utility.
 * Usually the rename() API is sufficient, but not when moving across
 * file system boundaries.
 *
 * The @p src argument must include the full path to the source file,
 * whereas the @p dst argument may only be a directory, in which case
 * the same file name from @p src is used.
 *
 * @returns POSIX OK(0), or non-zero with @a errno set.
 * @ingroup file
 */
int movefile(const char *src, const char *dst)
{
	char *dest = (char *)dst;
	int isdir, result = 0;

	/* Check if target is a directory, then append the src base filename. */
	isdir = adjust_target(src, &dest);

	if (rename(src, dest)) {
		if (errno == EXDEV) {
			errno = 0;
			copyfile(src, dest, 0, 1);
			if (errno)
				result = 1;
			else
				result = remove(src);
		} else {
			result = 1;
		}
	}

	if (isdir)
		free(dest);

	return result;
}

/**
 * Copy between FILE *fp.
 * @param src Source FILE.
 * @param dst Destination FILE.
 *
 * @returns POSIX OK(0), or non-zero with @a errno set on error.
 * @ingroup file
 */
int fcopyfile(FILE *src, FILE *dst)
{
	char *buf;
	size_t len;
	int rc, saved_errno;

	if (!src || !dst) {
		errno = EINVAL;
		return -1;
	}

	buf = malloc(BUFSIZ);
	if (!buf)
		return -1;

	rc = 0;
	while ((len = fread(buf, 1, BUFSIZ, src)) > 0) {
		if (fwrite(buf, 1, len, dst) != len) {
			rc = -1;
			break;
		}
	}
	if (ferror(src))
		rc = -1;

	saved_errno = errno;
	free(buf);
	errno = saved_errno;

	return rc;
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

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
#include <time.h>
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

/*
 * Where a copy of @src goes.  When @dst is a directory it is opened,
 * and the result is the name of the file in it, for openat() and its
 * like.  Else the result is @dst, as it is.  The path is looked up
 * once, here.  Nobody can change what it leads to after that, the way
 * they can between a stat() and an open().
 *
 * With @nofollow a symlink to a directory is not taken for one.  It
 * comes back as the name of a file, and fails as one when opened.
 */
static const char *target(const char *src, const char *dst, int nofollow, int *dir)
{
	int flags = O_PATH | O_DIRECTORY | O_CLOEXEC | nofollow;

	*dir = open(dst, flags);
	if (*dir < 0 && errno == ENOENT && fisslashdir(dst)) {
		makedir(dst, 0755);
		*dir = open(dst, flags);
	}
	if (*dir >= 0)
		return basenm(src);

	*dir = AT_FDCWD;

	return dst;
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

/*
 * The copy itself.  With @owner the copy also gets the owner and group
 * of @src, and only if that works any set-user-ID and set-group-ID
 * bits, for movefile().  A symlink stays ours, its owner matters
 * little and there is no way to set it without looking the name up
 * again.
 *
 * With @owner @dst is also the name of the copy, and it must not exist.
 * A directory by that name is in the way, not a place to put the copy.
 */
static ssize_t copy(const char *src, const char *dst, int len, int opt, int owner,
		    copyfile_cb_t cb, void *arg)
{
	int nofollow = opt & LITE_FOPT_NOFOLLOW ? O_NOFOLLOW : 0;
	int sym = (opt & LITE_FOPT_COPYFILE_SYM) != 0;
	int keep_mtim = (opt & LITE_FOPT_KEEP_MTIME) != 0;
	int in, out, dir = AT_FDCWD, saved_errno = 0;
	struct stat st, dt;
	const char *name;
	ssize_t size = 0;
	char *buffer;
	mode_t mode;
	size_t num;

	errno = 0;

	buffer = malloc(BUFSIZ);
	if (!buffer)
		return 0;

	/* A symlink to recreate is the one thing we do not want opened */
	in = open(src, O_RDONLY | (sym ? O_NOFOLLOW : 0));
	if (in < 0) {
		saved_errno = errno;
		if (sym ? lstat(src, &st) : stat(src, &st)) {
			saved_errno = errno;
			size = -1;
			goto exit;
		}

		if (!sym || !S_ISLNK(st.st_mode))
			goto exit;

		saved_errno = 0;
		size = readlink(src, buffer, BUFSIZ);
		if (size > 0) {
			if (size >= (ssize_t)BUFSIZ) {
				saved_errno = ENOBUFS;
				size = -1;
			} else {
				buffer[size] = 0;
				name = owner ? dst : target(src, dst, nofollow, &dir);
				size = !symlinkat(buffer, dir, name);
				if (!size)
					saved_errno = errno;
				else if (keep_mtim) {
					struct timespec tv[2] = { st.st_atim, st.st_mtim };

					utimensat(dir, name, tv, AT_SYMLINK_NOFOLLOW);
				}
			}
		} else
			saved_errno = errno;

		/* Don't fall back to copy, that is a potentially
		 * dangerous race condition, see CWE-367. */
		goto exit;
	}

	if (fstat(in, &st)) {
		saved_errno = errno;
		size = -1;
		goto close_in;
	}

	if (S_ISDIR(st.st_mode)) {
		saved_errno = EISDIR;	/* Error: source is a directory */
		goto close_in;
	}

	/* 0: copy entire file */
	if (len == 0)
		num = st.st_size;
	else
		num = (size_t)len;

	name = owner ? dst : target(src, dst, nofollow, &dir);

	/* Opening the destination would empty the source */
	if (!fstatat(dir, name, &dt, 0) && dt.st_dev == st.st_dev && dt.st_ino == st.st_ino) {
		saved_errno = EINVAL;
		goto close_in;
	}

	mode = st.st_mode & 07777;
	if (opt & LITE_FOPT_NOSUID)
		mode &= ~(S_ISUID | S_ISGID);

	/*
	 * For a move the file must be new, we are about to give it away.
	 * Until then it is ours, so it is for us only.
	 */
	if (owner)
		out = openat(dir, name, O_WRONLY | O_CREAT | O_EXCL | nofollow, mode & 0700);
	else
		out = openat(dir, name, O_WRONLY | O_CREAT | O_TRUNC | nofollow, mode);
	if (out < 0) {
		saved_errno = errno;
		goto close_in;
	}

	/* open(2) applies umask, we want the source file mode */
	if (!owner && fchmod(out, mode)) {
		saved_errno = errno;
		size = -1;
		goto close_out;
	}

	size = do_copy(in, out, num, buffer, BUFSIZ, cb, arg);
	if (size < 0) {
		saved_errno = errno;
		goto close_out;
	}

	/* The mode last, a write and a change of owner both clear the bits */
	if (owner)
		fchmod(out, fchown(out, st.st_uid, st.st_gid) ? mode : st.st_mode & 07777);
	if (keep_mtim)
		set_mtime(in, out);

close_out:
	if (close(out) && size >= 0) {
		saved_errno = errno;
		size = -1;
	}
close_in:
	close(in);
exit:
	if (dir >= 0)
		close(dir);
	free(buffer);
	errno = saved_errno;

	return size;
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
 * to.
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
	return copy(src, dst, len, opt, 0, NULL, NULL);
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
	return copy(src, dst, len, opt, 0, cb, arg);
}

/* Something nobody can guess, or at least nobody outside this system */
static unsigned int entropy(void)
{
	unsigned int val = 0;
	struct timespec ts;
	int fd;

	fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
	if (fd >= 0) {
		if (read(fd, &val, sizeof(val)) != sizeof(val))
			val = 0;
		close(fd);
	}

	if (!val) {
		clock_gettime(CLOCK_MONOTONIC, &ts);
		val = ts.tv_nsec ^ ts.tv_sec ^ getpid();
	}

	return val;
}

/* Remove a failed copy, the reason it failed is what the caller wants */
static void undo(const char *path)
{
	int saved = errno;

	unlink(path);
	errno = saved;
}

/*
 * Move to another file system.  The copy is ours, and a set-user-ID
 * program of someone else must not become one of ours.  So the bits
 * are left out, and put back only if the owner could be as well.
 *
 * Like rename() this replaces what is at @dst, it does not write to it,
 * and only when all of the copy is in place.  Until then the copy has a
 * name of its own, and if anything fails @dst is as it was.
 */
static int move_copy(const char *src, const char *dst)
{
	int opt = LITE_FOPT_COPYFILE_SYM | LITE_FOPT_KEEP_MTIME | LITE_FOPT_NOSUID | LITE_FOPT_NOFOLLOW;
	int try = 0, result;
	struct stat st, dt;
	size_t len;
	char *tmp;

	if (lstat(src, &st))
		return 1;

	if (!lstat(dst, &dt)) {
		/* The same file by another way in, e.g., a bind mount */
		if (dt.st_dev == st.st_dev && dt.st_ino == st.st_ino) {
			errno = EINVAL;
			return 1;
		}
		if (S_ISDIR(dt.st_mode))
			st.st_mode = dt.st_mode;
	}

	if (S_ISDIR(st.st_mode)) {
		errno = EISDIR;
		return 1;
	}

	len = strlen(dst) + 16;
	tmp = malloc(len);
	if (!tmp)
		return 1;

	/*
	 * A name next to @dst that is not taken, the copy insists on that.
	 * Nobody should be able to guess it and get in the way.
	 */
	do {
		snprintf(tmp, len, "%s.%08x", dst, entropy());
		errno = 0;
		copy(src, tmp, 0, opt, 1, NULL, NULL);
	} while (errno == EEXIST && ++try < 10);

	if (errno) {
		if (errno != EEXIST)
			undo(tmp);
		result = 1;
	} else if (rename(tmp, dst)) {
		undo(tmp);
		result = 1;
	} else {
		result = remove(src);
	}
	free(tmp);

	return result;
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
 * To another file system the file is copied, and then @p src is
 * removed.  The copy gets the modification time of @p src, and its
 * owner and group when we are allowed to set them.  Only then does it
 * get any set-user-ID and set-group-ID bits, as with mv(1).  A symlink
 * is moved as a symlink, which becomes ours.
 *
 * What is at @p dst is replaced, like rename() does, also if it is a
 * symlink, and not until the copy is complete.  If the move fails both
 * @p src and @p dst are as they were.  A directory can only be renamed,
 * to another file system it fails with @c EISDIR.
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
		if (errno == EXDEV)
			result = move_copy(src, dest);
		else
			result = 1;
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

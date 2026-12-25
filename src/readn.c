/* Read and write exactly N bytes
 *
 * Copyright (c) 2026  Joachim Wiberg <troglobit@gmail.com>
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
 * @file readn.c
 * @author Joachim Wiberg
 * @date 2026
 * @copyright ISC License
 */

#include <errno.h>
#include <unistd.h>

/**
 * Read exactly N bytes, unless end of file comes first
 * @param fd   File descriptor to read from
 * @param buf  Buffer to read into
 * @param len  Number of bytes to read
 *
 * A read() on a pipe or socket may return less than asked for.  This
 * function keeps reading, also when interrupted by a signal, until it
 * has @p len bytes or reaches end of file.
 *
 * @returns Number of bytes read, less than @p len only at end of file,
 * or -1 with @a errno set on error.
 * @ingroup file
 */
ssize_t readn(int fd, void *buf, size_t len)
{
	size_t num = 0;
	char *ptr = buf;

	while (num < len) {
		ssize_t n = read(fd, &ptr[num], len - num);

		if (n == 0)
			break;
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		num += (size_t)n;
	}

	return (ssize_t)num;
}

/**
 * Write exactly N bytes
 * @param fd   File descriptor to write to
 * @param buf  Buffer to write
 * @param len  Number of bytes to write
 *
 * A write() to a pipe or socket may accept less than asked for.  This
 * function keeps writing, also when interrupted by a signal, until all
 * @p len bytes are written.
 *
 * @returns @p len, or -1 with @a errno set on error.  On error some of
 * the data may already have been written.
 * @ingroup file
 */
ssize_t writen(int fd, const void *buf, size_t len)
{
	const char *ptr = buf;
	size_t num = 0;

	while (num < len) {
		ssize_t n = write(fd, &ptr[num], len - num);

		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		num += (size_t)n;
	}

	return (ssize_t)num;
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

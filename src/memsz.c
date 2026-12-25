/* Format and parse sizes in bytes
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
 * @file memsz.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lite.h"

/**
 * Format a size in bytes for people to read
 * @param sz   Size in bytes
 * @param buf  Buffer for the result
 * @param len  Size of @p buf, 12 bytes is enough for any size
 *
 * The size is given with one decimal in the largest unit that fits, of
 * k, M, G, and T, each 1024 times the previous one.  The decimal is
 * rounded down.  E.g., 1536 is "1.5k" and 500 is "0.4k".
 *
 * @returns @p buf
 * @ingroup str
 */
char *memsz(uint64_t sz, char *buf, size_t len)
{
	const char unit[] = "kMGT";
	int i = 0;

	/* Stop at T, there is no larger unit */
	while (sz >= 1024 * 1024 && unit[i + 1]) {
		sz /= 1024;
		i++;
	}

	snprintf(buf, len, "%llu.%d%c", (unsigned long long)(sz / 1024), (int)(sz % 1024 * 10 / 1024), unit[i]);

	return buf;
}

/**
 * Parse a size in bytes, with optional unit
 * @param arg  Decimal number, optionally followed by a unit
 *
 * The unit is one of k, M, G, and T for multiples of 1000, or Ki, Mi,
 * Gi, and Ti for multiples of 1024.  E.g., "10M" is 10000000 and "1Ki"
 * is 1024.  The k may also be a capital K.  There can be nothing
 * between the number and the unit, or after the unit.
 *
 * @returns The size in bytes, or -1 with @a errno set to @c EINVAL if
 * @p arg is not a size, or @c ERANGE if it is too large.
 * @ingroup str
 */
long long strtobytes(const char *arg)
{
	const char *unit = "kMGT", *ptr;
	long long bytes, mul = 1000;
	int exp = 0, saved = errno;
	char *end;

	if (!arg || arg[0] < '0' || arg[0] > '9') {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	bytes = strtoll(arg, &end, 10);
	if (errno)
		return -1;

	if (*end) {
		ptr = strchr(unit, *end == 'K' ? 'k' : *end);
		if (!ptr)
			goto inval;
		exp = ptr - unit + 1;

		if (*++end == 'i') {
			mul = 1024;
			end++;
		}
		if (*end)
			goto inval;
	}

	while (exp--) {
		if (bytes > LLONG_MAX / mul) {
			errno = ERANGE;
			return -1;
		}
		bytes *= mul;
	}
	errno = saved;

	return bytes;
inval:
	errno = EINVAL;
	return -1;
}

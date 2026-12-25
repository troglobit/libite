/* Interpret a string as a boolean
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
 * @file istrue.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include "lite.h"

/**
 * Interpret a string as a boolean
 * @param arg     String to check, may be @c NULL
 * @param defval  Value to return when @p arg is neither true nor false
 *
 * The strings "true", "on", and "1" are true, and "false", "off", and
 * "0" are false.  The comparison is case sensitive.
 *
 * @returns @c TRUE(1) or @c FALSE(0), or @p defval when @p arg is
 * @c NULL or any other string.
 * @ingroup str
 */
int istrue(const char *arg, int defval)
{
	if (!arg)
		return defval;

	if (string_compare(arg, "true") || string_compare(arg, "on") || string_compare(arg, "1"))
		return 1;
	if (string_compare(arg, "false") || string_compare(arg, "off") || string_compare(arg, "0"))
		return 0;

	return defval;
}

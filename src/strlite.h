/* Collection of frog DNA
 *
 * Copyright (c) 2008-2021  Joachim Wiberg <troglobit@gmail.com>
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
 * @file strlite.h
 * @author Joachim Wiberg
 * @date 2008-2021
 * @copyright MIT License
 */

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef LIBITE_STRING_H_
#define LIBITE_STRING_H_

/**
 * @addtogroup str
 * @{
 */

#include <stdint.h>    /* uint8_t, uint16_t, uint32_t, INT32_MAX, etc. */
#include <stdlib.h>    /* strtonum(), when the C library has it */
#include <string.h>
#include <sys/param.h> /* MAX(), isset(), setbit(), TRUE, FALSE, et consortes. :-) */

#include "liteconf.h"
#include "strdupa.h"
#include "strndupa.h"
#include "strnlen.h"

#ifndef min
/** Geneirc min() macro, if a < b => a, else b */
#define min(a,b)				\
	({					\
		__typeof__ (a) _a = (a);	\
		__typeof__ (b) _b = (b);	\
		_a < _b ? _a : _b;		\
	})
#endif
#ifndef max
/** Geneirc max() macro, if a > b => a, else b */
#define max(a,b)				\
	({					\
		__typeof__ (a) _a = (a);	\
		__typeof__ (b) _b = (b);	\
		_a > _b ? _a : _b;		\
	})
#endif

int     strnmatch  (const char *str, const char **list, size_t num);
int     strmatch   (const char *str, const char **list);

/* In libite only when the C library lacks them, see liteconf.h */
#if LITE_PROVIDES_STRLCPY
size_t  strlcpy    (char *dst, const char *src, size_t siz);
#endif
#if LITE_PROVIDES_STRLCAT
size_t  strlcat    (char *dst, const char *src, size_t siz);
#endif
#if LITE_PROVIDES_STRTONUM
long long strtonum (const char *numstr, long long minval, long long maxval, const char **errstrp);
#endif

char   *strtrim    (char *str);
int     istrue     (const char *arg, int defval);
char   *memsz      (uint64_t sz, char *buf, size_t len);
long long strtobytes(const char *arg);

/**
 * Convert string to natural number (0-2147483647)
 * @param str string to convert to number.
 * @returns -1 on error.
 */
static inline int atonum(const char *str)
{
	int val = -1;
	const char *errstr;

	if (str) {
		val = strtonum(str, 0, INT32_MAX, &errstr);
		if (errstr)
			return -1;
	}

	return val;
}

/**
 * Validate string, non NULL and not zero length
 * @param str string to validate
 * @returns @c TRUE(1) or @c FALSE(0).
 */
static inline int string_valid(const char *str)
{
   return str && strlen(str);
}

/**
 * Relaxed comparison, e.g., sys_string_match("small", "smaller") => TRUE
 * @param a first string
 * @param b second string
 * @returns @c TRUE(1) or @c FALSE(0).
 */
static inline int string_match(const char *a, const char *b)
{
   size_t min = MIN(strlen(a), strlen(b));

   return !strncasecmp(a, b, min);
}

/**
 * Strict comparison, e.g., sys_string_match("small", "smaller") => FALSE
 * @param a first string
 * @param b second string
 * @returns @c TRUE(1) or @c FALSE(0).
 */
static inline int string_compare(const char *a, const char *b)
{
   return strlen(a) == strlen(b) && !strcmp(a, b);
}

/**
 * Strict comparison, like sys_string_compare(), but case insensitive,
 * e.g., sys_string_match("small", "SmAlL") => TRUE
 * @param a first string
 * @param b second string
 * @returns @c TRUE(1) or @c FALSE(0).
 */
static inline int string_case_compare(const char *a, const char *b)
{
   return strlen(a) == strlen(b) && !strcasecmp(a, b);
}

#endif /* LIBITE_STRING_H_ */

#ifdef __cplusplus
}
#endif

/** @} */

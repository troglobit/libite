/* Look up the value of a key in key=value style text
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
 * @file fgetkey.c
 * @author Joachim Wiberg
 * @date 2024-2026
 * @copyright ISC License
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lite.h"

/**
 * Strip matching quotes from a string
 * @param str  String to unquote, modified in place
 *
 * If @p str starts and ends with the same quote character, single or
 * double, both are removed.  Anything else is left alone, including a
 * string with only an opening quote.
 *
 * @returns Pointer to the unquoted string, inside @p str, or @c NULL
 * if @p str is @c NULL.
 * @ingroup str
 */
char *unquote(char *str)
{
	size_t len;
	char q;

	if (!str)
		return NULL;

	q = str[0];
	if (q != '"' && q != '\'')
		return str;

	len = strlen(str);
	if (len < 2 || str[len - 1] != q)
		return str;

	str[len - 1] = 0;

	return str + 1;
}

/**
 * Get the value if a line holds the given key
 * @param line  Line of text, e.g., "key = value", not modified
 * @param key   Key to match, must be the first thing on the line
 * @param sep   Characters that may separate key and value, e.g., "= \t"
 *
 * Any run of separator characters is skipped, so 'key=value' and
 * 'key = value' give the same result.  A quoted value is unquoted,
 * also when followed by trailing white space.
 *
 * @returns The value in a malloc()'ed string the caller must free(),
 * or @c NULL if @p key does not match or on error.
 * @ingroup file
 */
char *fgetval(const char *line, const char *key, const char *sep)
{
	char *val, *copy;
	size_t klen;

	if (!line || !key || !sep) {
		errno = EINVAL;
		return NULL;
	}

	klen = strlen(key);
	if (strncmp(line, key, klen) || !line[klen] || !strchr(sep, line[klen]))
		return NULL;

	line += klen;
	copy  = strdup(line + strspn(line, sep));
	if (!copy)
		return NULL;

	if (copy[0] == '"' || copy[0] == '\'')
		strtrim(copy);

	val = unquote(copy);
	memmove(copy, val, strlen(val) + 1);

	return copy;
}

/**
 * Find the value of a key in a file with key=value lines
 * @param file  File to search, e.g., /etc/os-release
 * @param key   Key to look for
 *
 * Reads @p file line by line, looking for a line starting with @p key
 * followed by '='.  The first match wins.  A quoted value is unquoted.
 *
 * The result lives in a buffer owned by the function, the next call
 * overwrites it.  Copy the value if it is needed for longer, and do
 * not call the function from several threads.
 *
 * @returns The value, or @c NULL if @p key is not found or @p file
 * cannot be read.
 * @ingroup file
 */
char *fgetkey(const char *file, const char *key)
{
	static char *line = NULL;
	static size_t size = 0;
	char *val = NULL;
	size_t klen;
	FILE *fp;

	if (!file || !key) {
		errno = EINVAL;
		return NULL;
	}

	fp = fopen(file, "r");
	if (!fp)
		return NULL;

	klen = strlen(key);
	while (getline(&line, &size, fp) != -1) {
		chomp(line);
		if (strncmp(line, key, klen) || line[klen] != '=')
			continue;

		val = unquote(&line[klen + 1]);
		break;
	}
	fclose(fp);

	return val;
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

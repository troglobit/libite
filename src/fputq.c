/* Write a quoted string to a file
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
 * @file fputq.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <stdio.h>
#include <string.h>

#include "lite.h"

/**
 * Write a string in double quotes
 * @param str  String to write
 * @param fp   Stream to write to
 *
 * Writes @p str in double quotes, with any double quote or backslash in
 * it escaped by a backslash.  For configuration files where the reader
 * unescapes quoted values.  Not for the shell, which also expands @c $
 * and backticks in double quotes, see fputsq() for that.
 *
 * @returns POSIX OK(0) on success, or @c EOF on error.
 * @ingroup str
 */
int fputq(const char *str, FILE *fp)
{
	if (fputc('"', fp) == EOF)
		return EOF;

	for (; *str; str++) {
		if ((*str == '"' || *str == '\\') && fputc('\\', fp) == EOF)
			return EOF;
		if (fputc(*str, fp) == EOF)
			return EOF;
	}

	return fputc('"', fp) == EOF ? EOF : 0;
}

/* Writes the first @len bytes of @str in single quotes */
static int fputsqn(const char *str, size_t len, FILE *fp)
{
	if (fputc('\'', fp) == EOF)
		return EOF;

	for (size_t i = 0; i < len; i++) {
		if (str[i] == '\'') {
			if (fputs("'\\''", fp) == EOF)
				return EOF;
		} else if (fputc(str[i], fp) == EOF) {
			return EOF;
		}
	}

	return fputc('\'', fp) == EOF ? EOF : 0;
}

/**
 * Write a string in single quotes, for the shell
 * @param str  String to write
 * @param fp   Stream to write to
 *
 * Writes @p str in single quotes, so that a POSIX shell reading the
 * output sees it as one word and expands nothing in it.  A single quote
 * in @p str is written as @c '\\''.
 *
 * @returns POSIX OK(0) on success, or @c EOF on error.
 * @ingroup str
 */
int fputsq(const char *str, FILE *fp)
{
	return fputsqn(str, strlen(str), fp);
}

/**
 * Write the words of a string, each in single quotes, for the shell
 * @param str  String of words, separated by spaces or tabs
 * @param fp   Stream to write to
 *
 * Like fputsq(), but for a list of arguments: every word in @p str is
 * written with a space before it and in single quotes of its own.  A
 * shell reading the output sees the same words, with nothing in them
 * expanded.  Nothing is written if @p str has no words.
 *
 * @returns POSIX OK(0) on success, or @c EOF on error.
 * @ingroup str
 */
int fputqw(const char *str, FILE *fp)
{
	size_t len;

	for (; *str; str += len) {
		str += strspn(str, " \t");
		if (!*str)
			break;

		len = strcspn(str, " \t");
		if (fputc(' ', fp) == EOF || fputsqn(str, len, fp) == EOF)
			return EOF;
	}

	return 0;
}

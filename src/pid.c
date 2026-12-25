/* Look up a process by its PID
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
 * @file pid.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <stdio.h>
#include <string.h>

#include "lite.h"

/**
 * Check if a process is running
 * @param pid  Process ID to check
 *
 * Checks if the process exists in @c /proc, which must be mounted.  A
 * zombie is also a process, so it counts as running.
 *
 * @returns @c TRUE(1) if @p pid is running, otherwise @c FALSE(0).
 * @ingroup proc
 */
int pid_alive(pid_t pid)
{
	return fexistf("/proc/%d/status", pid);
}

/**
 * Get the name of a process
 * @param pid   Process ID to look up
 * @param name  Buffer for the name, or @c NULL
 * @param len   Size of @p name in bytes
 *
 * Reads the name from @c /proc, which must be mounted.  It is the name
 * that ps(1) and top(1) show, at most 15 characters.
 *
 * If @p name is @c NULL the name is returned in a static buffer, which
 * is overwritten by the next call.
 *
 * @returns @p name, or the static buffer, on success.  @c NULL with
 * @a errno set if there is no process @p pid.
 * @ingroup proc
 */
char *pid_getnm(pid_t pid, char *name, size_t len)
{
	static char buf[32];

	if (!name) {
		name = buf;
		len  = sizeof(buf);
	}

	if (readsnf(name, len, "/proc/%d/comm", pid) == NULL)
		return NULL;

	return name;
}

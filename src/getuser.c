/* Look up the UID of a user, or the GID of a group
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
 * @file getuser.c
 * @author Joachim Wiberg
 * @date 2016-2026
 * @copyright ISC License
 */

#include <grp.h>
#include <pwd.h>

#include "lite.h"

/**
 * Look up the UID of a user
 * @param username  Name of user, @c NULL or "" for the superuser
 * @param home      If not @c NULL, set to the home directory of the user
 *
 * The @p home pointer is to static storage, which the next call to this
 * function, or any of the getpwnam(3) family, overwrites.
 *
 * @returns The UID, or -1 if there is no such user.
 * @ingroup proc
 */
int getuser(const char *username, char **home)
{
	const struct passwd *pw;

	if (!username || !username[0])
		pw = getpwuid(0);
	else
		pw = getpwnam(username);
	if (!pw)
		return -1;

	if (home)
		*home = pw->pw_dir;

	return pw->pw_uid;
}

/**
 * Look up the GID of a group
 * @param group  Name of group, @c NULL or "" for the group of the superuser
 *
 * @returns The GID, or -1 if there is no such group.
 * @ingroup proc
 */
int getgroup(const char *group)
{
	const struct group *gr;

	if (!group || !group[0])
		gr = getgrgid(0);
	else
		gr = getgrnam(group);
	if (!gr)
		return -1;

	return gr->gr_gid;
}

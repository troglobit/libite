#include <grp.h>
#include <pwd.h>
#include "check.h"

int main(void)
{
	char *name, *dir, *home = NULL;
	struct passwd *pw;
	struct group *gr;
	int result = 0;

	if (!getpwuid(0) || !getgrgid(0))
		return 77;	/* Skip, no user database */

	pw = getpwuid(getuid());
	gr = getgrgid(getgid());
	if (!pw || !gr)
		return 77;

	name = strdup(pw->pw_name);
	dir  = strdup(pw->pw_dir);

	result += test(getuser(name, &home) != (int)getuid(), "getuser() of ourselves, %s", name);
	result += test(!home || strcmp(home, dir), "getuser() gives our home, %s", dir);
	result += test(getuser(name, NULL) != (int)getuid(), "getuser() without home");
	result += test(getuser(NULL, NULL) != 0, "getuser(NULL) is the superuser");
	result += test(getuser("", NULL) != 0, "getuser(\"\") is the superuser");
	result += test(getuser("libite-no-such-user", NULL) != -1, "getuser() of unknown user is -1");

	name = strdup(gr->gr_name);
	result += test(getgroup(name) != (int)getgid(), "getgroup() of our group, %s", name);
	result += test(getgroup(NULL) != 0, "getgroup(NULL) is the group of the superuser");
	result += test(getgroup("") != 0, "getgroup(\"\") is the group of the superuser");
	result += test(getgroup("libite-no-such-group") != -1, "getgroup() of unknown group is -1");

	return result;
}

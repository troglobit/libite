#include "check.h"

#define BASE "/tmp/libite-chownr"

static int gid_of(const char *path)
{
	struct stat st;

	if (lstat(path, &st))
		return -1;

	return st.st_gid;
}

/* A group we are in that is not our current one, or -1 */
static int other_group(void)
{
	gid_t list[64];
	int num;

	num = getgroups(NELEMS(list), list);
	for (int i = 0; i < num; i++) {
		if (list[i] != getegid())
			return list[i];
	}

	return -1;
}

int main(void)
{
	int result = 0;
	int gid, rc;

	rmrf(BASE);
	if (makepath(BASE "/tree/a/b") || makepath(BASE "/outside") ||
	    touch(BASE "/tree/file") || touch(BASE "/tree/a/b/file") || touch(BASE "/outside/file") ||
	    symlink("../outside", BASE "/tree/link"))
		return test(1, "Creating test tree in %s", BASE);

	result += test(chownr(BASE "/tree", getuid(), getgid()), "chownr() to the owner it has");
	result += test(chownr(BASE "/tree", -1, -1), "chownr() with nothing to change");
	result += test(chownr(BASE "/tree/file", getuid(), -1), "chownr() of a file");

	rc = chownr(BASE "/enoent", -1, -1);
	result += test(rc != -1 || errno != ENOENT, "chownr() of a missing path fails with ENOENT");

	rc = chownr(NULL, -1, -1);
	result += test(rc != -1 || errno != EINVAL, "chownr(NULL) fails with EINVAL");

	gid = other_group();
	if (gid != -1) {
		result += test(chownr(BASE "/tree", -1, gid), "chownr() to group %d", gid);
		result += test(gid_of(BASE "/tree") != gid, "chownr() changes the directory");
		result += test(gid_of(BASE "/tree/file") != gid, "chownr() changes a file");
		result += test(gid_of(BASE "/tree/a/b/file") != gid, "chownr() changes a file two levels down");
		result += test(gid_of(BASE "/tree/link") != gid, "chownr() changes a symlink");
		result += test(gid_of(BASE "/outside") == gid, "chownr() does not follow the symlink");
		result += test(gid_of(BASE "/outside/file") == gid, "chownr() leaves what is behind it alone");

		result += test(chownr(BASE "/tree/link", -1, getgid()), "chownr() of a symlink");
		result += test(gid_of(BASE "/tree/link") != (int)getgid(), "chownr() changes the symlink itself");

		if (getuid()) {
			rc = chownr(BASE "/tree", 0, -1);
			result += test(rc != -1 || errno != EPERM, "chownr() to root fails with EPERM");
		}
	}

	rmrf(BASE);

	return result;
}

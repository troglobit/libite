#include "check.h"

#define BASE "/tmp/libite-rmrf"

/* A tree with files, a nested directory, and symlinks out of the tree */
static int setup(void)
{
	if (makepath(BASE "/tree/a/b/c") || makepath(BASE "/keep/dir"))
		return 1;

	return  touch(BASE "/keep/file")          ||
		touch(BASE "/tree/file")          ||
		touch(BASE "/tree/a/file")        ||
		touch(BASE "/tree/a/b/c/file")    ||
		symlink("../keep/file", BASE "/tree/link-file") ||
		symlink("../keep/dir",  BASE "/tree/link-dir")  ||
		symlink("/nonexistent", BASE "/tree/dangling");
}

int main(void)
{
	int result = 0;

	rmrf(BASE);
	if (test(setup(), "Creating test tree in %s", BASE))
		return 1;

	result += test(rmcontents(BASE "/tree"), "rmcontents() empties the tree");
	result += test(!fisdir(BASE "/tree"), "rmcontents() keeps the directory");
	result += test(fexist(BASE "/tree/file") || fisdir(BASE "/tree/a"), "rmcontents() removed the content");
	result += test(!fexist(BASE "/keep/file") || !fisdir(BASE "/keep/dir"), "rmcontents() does not follow symlinks");

	if (test(setup(), "Recreating test tree"))
		return 1;

	result += test(rmrf(BASE "/tree"), "rmrf() removes the tree");
	result += test(fexist(BASE "/tree"), "rmrf() removed the directory itself");
	result += test(!fexist(BASE "/keep/file") || !fisdir(BASE "/keep/dir"), "rmrf() does not follow symlinks");

	result += test(rmrf(BASE "/keep/file"), "rmrf() removes a plain file");
	result += test(fexist(BASE "/keep/file"), "rmrf() removed the file");

	result += test(rmrf(BASE "/nonexistent"), "rmrf() ignores a missing path");
	result += test(rmcontents(BASE "/nonexistent"), "rmcontents() ignores a missing path");

	touch(BASE "/plain");
	result += test(rmcontents(BASE "/plain") != -1 || errno != ENOTDIR, "rmcontents() fails on a non-directory");
	result += test(rmrf(NULL) != -1 || errno != EINVAL, "rmrf(NULL) fails with EINVAL");

	result += test(rmrf(BASE), "Cleaning up");
	result += test(fexist(BASE), "Nothing left behind");

	return result;
}

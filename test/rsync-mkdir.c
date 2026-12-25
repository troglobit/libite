/* A directory is copied to a directory, also one that is not there yet */
#include "check.h"

#define BASE "/tmp/libite-rsync-mkdir"

int main(void)
{
	int result = 0;

	rmrf(BASE);
	if (makepath(BASE "/src/sub") || writesf("a", "w", BASE "/src/a") ||
	    writesf("b", "w", BASE "/src/b") || writesf("c", "w", BASE "/src/sub/c") ||
	    writesf("f", "w", BASE "/file"))
		return test(1, "Creating test files in %s", BASE);

	result += test(rsync(BASE "/src/", BASE "/new", 0, NULL), "rsync() of what is in a directory, to a new one");
	result += test(!fisdir(BASE "/new"), "The destination is a directory");
	result += test(!fexist(BASE "/new/a") || !fexist(BASE "/new/b") || !fexist(BASE "/new/sub/c"), "With the files in it");

	result += test(rsync(BASE "/src", BASE "/other", 0, NULL), "rsync() of the directory itself");
	result += test(!fexist(BASE "/other/src/a") || !fexist(BASE "/other/src/sub/c"), "It is in the new directory");

	result += test(rsync(BASE "/src/", BASE "/slash/", 0, NULL), "rsync() with a slash, as before");
	result += test(!fexist(BASE "/slash/a") || !fexist(BASE "/slash/sub/c"), "With the files in it");

	result += test(!rsync(BASE "/src/", BASE "/file", 0, NULL) || errno != ENOTDIR, "rsync() to a file fails with ENOTDIR");
	result += test(!fexist(BASE "/file") || fisdir(BASE "/file"), "The file is still there");

	result += test(rsync(BASE "/src/a", BASE "/copy", 0, NULL), "rsync() of a file, to a new name");
	result += test(fisdir(BASE "/copy") || !fexist(BASE "/copy"), "It is a file");

	rmrf(BASE);

	return result;
}

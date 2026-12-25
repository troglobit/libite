/*
 * The set-user-ID and set-group-ID bits are kept, unless asked not to.
 * The kernel clears them when a file is written by anyone but root, so
 * the source is an empty file, for the test to say something also when
 * it is not run as root.
 */
#include <sys/stat.h>
#include "check.h"

#define BASE "/tmp/libite-copyfile-nosuid"

static int mode(const char *path)
{
	struct stat st;

	if (stat(path, &st))
		return -1;

	return st.st_mode & 07777;
}

int main(void)
{
	int result = 0;

	rmrf(BASE);
	if (makepath(BASE "/src") || makepath(BASE "/dst") ||
	    touch(BASE "/src/file") || chmod(BASE "/src/file", 06755))
		return test(1, "Creating test files in %s", BASE);

	copyfile(BASE "/src/file", BASE "/keep", 0, 0);
	result += test(mode(BASE "/keep") != 06755, "copyfile() keeps the bits by default, mode %04o", mode(BASE "/keep"));

	copyfile(BASE "/src/file", BASE "/drop", 0, LITE_FOPT_NOSUID);
	result += test(mode(BASE "/drop") != 0755, "copyfile() with LITE_FOPT_NOSUID clears them, mode %04o", mode(BASE "/drop"));

	chmod(BASE "/keep", 06755);
	copyfile(BASE "/src/file", BASE "/keep", 0, LITE_FOPT_NOSUID);
	result += test(mode(BASE "/keep") != 0755, "Also when the file was there with them set, mode %04o", mode(BASE "/keep"));

	result += test(rsync(BASE "/src/", BASE "/dst/", LITE_FOPT_NOSUID, NULL), "rsync() with LITE_FOPT_NOSUID");
	result += test(mode(BASE "/dst/file") != 0755, "The file in the copy has mode %04o", mode(BASE "/dst/file"));

	rmrf(BASE);

	return result;
}

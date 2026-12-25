/* Copying a file onto itself must not empty it */
#include "check.h"

#define BASE "/tmp/libite-copyfile-same"

int main(void)
{
	char buf[16] = "";
	int result = 0;
	ssize_t rc;

	rmrf(BASE);
	if (makepath(BASE "/dir") || writesf("hello", "w", BASE "/file") ||
	    link(BASE "/file", BASE "/hard") || symlink("file", BASE "/soft") ||
	    writesf("hello", "w", BASE "/dir/file"))
		return test(1, "Creating test files in %s", BASE);

	rc = copyfile(BASE "/file", BASE "/file", 0, 0);
	result += test(rc > 0 || errno != EINVAL, "copyfile() onto itself fails with EINVAL");

	rc = copyfile(BASE "/file", BASE "/hard", 0, 0);
	result += test(rc > 0 || errno != EINVAL, "copyfile() onto a hard link to itself");

	rc = copyfile(BASE "/file", BASE "/soft", 0, 0);
	result += test(rc > 0 || errno != EINVAL, "copyfile() onto a symlink to itself");

	rc = copyfile(BASE "/soft", BASE "/file", 0, 0);
	result += test(rc > 0 || errno != EINVAL, "copyfile() from a symlink to itself");

	rc = copyfile(BASE "/dir/file", BASE "/dir/", 0, 0);
	result += test(rc > 0 || errno != EINVAL, "copyfile() into the directory it is in");

	result += test(!readsnf(buf, sizeof(buf), BASE "/file") || strcmp(buf, "hello"), "The file is intact");
	result += test(!readsnf(buf, sizeof(buf), BASE "/dir/file") || strcmp(buf, "hello"), "And so is the other one");

	result += test(rsync(BASE "/dir", BASE "/", 0, NULL) == 0, "rsync() of a directory onto itself fails");
	result += test(!readsnf(buf, sizeof(buf), BASE "/dir/file") || strcmp(buf, "hello"), "The file in it is intact");

	rmrf(BASE);

	return result;
}

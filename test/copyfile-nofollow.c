/* A symlink at the destination is followed, unless asked not to */
#include "check.h"

#define BASE "/tmp/libite-copyfile-nofollow"

static int content(const char *path, const char *expected)
{
	char buf[16] = "";

	return !readsnf(buf, sizeof(buf), path) || strcmp(buf, expected);
}

int main(void)
{
	int result = 0;
	ssize_t rc;

	rmrf(BASE);
	if (makepath(BASE) || writesf("new", "w", BASE "/src") || writesf("old", "w", BASE "/target") ||
	    makepath(BASE "/dir") || symlink("dir", BASE "/dirlink") ||
	    symlink("target", BASE "/link") || symlink("nowhere", BASE "/dangling"))
		return test(1, "Creating test files in %s", BASE);

	rc = copyfile(BASE "/src", BASE "/link", 0, LITE_FOPT_NOFOLLOW);
	result += test(rc > 0 || errno != ELOOP, "copyfile() to a symlink fails with ELOOP");
	result += test(content(BASE "/target", "old"), "What it points to is intact");

	rc = copyfile(BASE "/src", BASE "/dangling", 0, LITE_FOPT_NOFOLLOW);
	result += test(rc > 0 || errno != ELOOP, "Also for a dangling symlink");
	result += test(fexist(BASE "/nowhere"), "What it points to is not created");

	rc = copyfile(BASE "/src", BASE "/dirlink", 0, LITE_FOPT_NOFOLLOW);
	result += test(rc > 0 || errno != ELOOP, "And for a symlink to a directory");
	result += test(fexist(BASE "/dir/src"), "Nothing is copied to the directory");

	rc = copyfile(BASE "/src", BASE "/dir/", 0, LITE_FOPT_NOFOLLOW);
	result += test(rc <= 0 || content(BASE "/dir/src", "new"), "A directory is fine");

	unlink(BASE "/dir/src");
	symlink("../target", BASE "/dir/src");
	rc = copyfile(BASE "/src", BASE "/dir", 0, LITE_FOPT_NOFOLLOW);
	result += test(rc > 0 || errno != ELOOP, "Unless the file in it is a symlink");
	result += test(content(BASE "/target", "old"), "What that points to is intact");

	rc = copyfile(BASE "/src", BASE "/plain", 0, LITE_FOPT_NOFOLLOW);
	result += test(rc <= 0 || content(BASE "/plain", "new"), "A new file is copied as usual");

	rc = copyfile(BASE "/src", BASE "/target", 0, LITE_FOPT_NOFOLLOW);
	result += test(rc <= 0 || content(BASE "/target", "new"), "And so is a file that is there");

	writesf("old", "w", BASE "/target");
	rc = copyfile(BASE "/src", BASE "/link", 0, 0);
	result += test(rc <= 0 || content(BASE "/target", "new"), "Without the option the symlink is followed");

	rmrf(BASE);

	return result;
}

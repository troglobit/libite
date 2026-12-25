#include "check.h"

#define BASE "/tmp/libite-mkparent"

int main(void)
{
	struct stat st;
	int result = 0;
	int rc;

	rmrf(BASE);
	umask(0077);

	rc = mkparent(BASE "/a/b/file", 0755);
	result += test(rc || !fisdir(BASE "/a/b"), "mkparent() creates the directories");
	result += test(fexist(BASE "/a/b/file"), "mkparent() does not create the file");
	result += test(stat(BASE "/a/b", &st) || (st.st_mode & 07777) != 0755, "mkparent() mode is not cut by the umask");

	rc = mkparent(BASE "/a/b/file", 0700);
	result += test(rc || stat(BASE "/a/b", &st) || (st.st_mode & 07777) != 0755, "mkparent() leaves an existing directory alone");

	rc = mkparent(BASE "/a/c/", 0755);
	result += test(rc || !fisdir(BASE "/a/c"), "mkparent() of a path ending with a slash");

	result += test(mkparent("file", 0755), "mkparent() of a file name is OK");
	result += test(mkparent("/file", 0755), "mkparent() of a file in the root is OK");

	if (touch(BASE "/a/plain"))
		return test(1, "Creating file in %s", BASE);
	rc = mkparent(BASE "/a/plain/file", 0755);
	result += test(rc != -1 || errno != ENOTDIR, "mkparent() below a file fails with ENOTDIR");

	rc = mkparent(NULL, 0755);
	result += test(rc != -1 || errno != EINVAL, "mkparent(NULL) fails with EINVAL");

	rmrf(BASE);

	return result;
}

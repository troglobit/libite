#include "check.h"

#define BASE "/tmp/libite-fdperm"

static mode_t mode(const char *path)
{
	struct stat st;

	if (lstat(path, &st))
		return -1;

	return st.st_mode & 07777;
}

int main(void)
{
	int result = 0;
	int fd, rc;

	rmrf(BASE);
	if (mkpath(BASE "/dir", 0755) || symlink("dir", BASE "/link"))
		return test(1, "Creating test tree in %s", BASE);

	fd = open(BASE "/file", O_WRONLY | O_CREAT, 0600);
	if (fd < 0)
		return test(1, "Creating test file in %s", BASE);

	rc = fdperm(fd, 0644, -1, -1);
	result += test(rc || mode(BASE "/file") != 0644, "fdperm() sets mode");

	rc = fdperm(fd, 0, getuid(), getgid());
	result += test(rc || mode(BASE "/file") != 0644, "fdperm() with mode 0 keeps mode");

	rc = fdperm(fd, 02755, -1, getgid());
	result += test(rc || mode(BASE "/file") != 02755, "fdperm() sets the set-group-ID bit");
	close(fd);

	rc = fdperm(-1, 0644, -1, -1);
	result += test(rc != -1 || errno != EBADF, "fdperm() on a bad descriptor fails with EBADF");

	rc = dirperm(BASE "/dir", 0750, -1, -1);
	result += test(rc || mode(BASE "/dir") != 0750, "dirperm() sets mode");

	rc = dirperm(BASE "/link", 0700, -1, -1);
	result += test(rc != -1 || (errno != ELOOP && errno != ENOTDIR), "dirperm() on a symlink fails");
	result += test(mode(BASE "/dir") != 0750, "dirperm() leaves the symlink target alone");

	rc = dirperm(BASE "/file", 0700, -1, -1);
	result += test(rc != -1 || errno != ENOTDIR, "dirperm() on a file fails with ENOTDIR");

	rc = dirperm(NULL, 0700, -1, -1);
	result += test(rc != -1 || errno != EINVAL, "dirperm(NULL) fails with EINVAL");

	rmrf(BASE);

	return result;
}

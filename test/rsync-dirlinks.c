/* Symlinks to directories are followed, unless asked to recreate them */
#include "check.h"

#define BASE "/tmp/libite-rsync-dirlinks"

static int islink(const char *path, const char *target)
{
	char buf[64];
	ssize_t len;

	len = readlink(path, buf, sizeof(buf) - 1);
	if (len < 0)
		return 0;
	buf[len] = 0;

	return !strcmp(buf, target);
}

int main(void)
{
	int links = LITE_FOPT_RSYNC_LINKS | LITE_FOPT_RSYNC_DIRLINKS;
	int result = 0;

	rmrf(BASE);
	if (makepath(BASE "/src/dir") || makepath(BASE "/outside") ||
	    writesf("f", "w", BASE "/src/dir/file") || writesf("o", "w", BASE "/outside/file") ||
	    symlink("dir", BASE "/src/link") || symlink("../outside", BASE "/src/out") ||
	    symlink(".", BASE "/src/dir/loop"))
		return test(1, "Creating test files in %s", BASE);

	result += test(rsync(BASE "/src/", BASE "/dst/", links, NULL), "rsync() with links to directories");
	result += test(!islink(BASE "/dst/link", "dir"), "A link to a directory is a link in the copy");
	result += test(!islink(BASE "/dst/out", "../outside"), "Also one that leaves the tree");
	result += test(!islink(BASE "/dst/dir/loop", "."), "And one that loops");
	result += test(!fexist(BASE "/dst/dir/file"), "Directories are copied as before");

	result += test(rsync(BASE "/src/out", BASE "/dst2/", links, NULL), "rsync() of a link to a directory");
	result += test(!fexist(BASE "/dst2/out/file") || islink(BASE "/dst2/out", "../outside"),
		       "The source itself is followed");

	unlink(BASE "/src/dir/loop");
	result += test(rsync(BASE "/src/", BASE "/dst3/", LITE_FOPT_RSYNC_LINKS, NULL), "rsync() without the option");
	result += test(!fexist(BASE "/dst3/link/file") || !fexist(BASE "/dst3/out/file"), "Links to directories are followed");

	result += test(rsync(BASE "/src/", BASE "/dst4/", LITE_FOPT_RSYNC_DIRLINKS, NULL), "rsync() with only the new option");
	result += test(!fexist(BASE "/dst4/link/file"), "It does nothing on its own");

	rmrf(BASE);

	return result;
}

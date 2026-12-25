/*
 * Move a file, in a file system and to another.  The latter needs a
 * second file system we can write to, /dev/shm is one on most systems.
 */
#include <sys/stat.h>
#include "check.h"

#define BASE  "/tmp/libite-movefile"
#define OTHER "/dev/shm/libite-movefile"

static int content(const char *path, const char *expected)
{
	char buf[16] = "";

	return !readsnf(buf, sizeof(buf), path) || strcmp(buf, expected);
}

int main(void)
{
	struct timespec times[2] = { { 1234567800, 0 }, { 1234567801, 0 } };
	struct stat st, base, other;
	int result = 0;

	rmrf(BASE);
	rmrf(OTHER);
	if (makepath(BASE "/dir") || writesf("one", "w", BASE "/one") || writesf("two", "w", BASE "/two"))
		return test(1, "Creating test files in %s", BASE);

	result += test(movefile(BASE "/one", BASE "/renamed"), "movefile() to a new name");
	result += test(fexist(BASE "/one") || content(BASE "/renamed", "one"), "The file has the new name");

	result += test(movefile(BASE "/two", BASE "/dir"), "movefile() to a directory");
	result += test(fexist(BASE "/two") || content(BASE "/dir/two", "two"), "The file is in the directory");

	if (makepath(OTHER) || stat(BASE, &base) || stat(OTHER, &other) || base.st_dev == other.st_dev) {
		printf("No other file system to move to, skipping the rest\n");
		goto done;
	}

	if (writesf("far", "w", BASE "/far") || chmod(BASE "/far", 06755) ||
	    utimensat(AT_FDCWD, BASE "/far", times, 0) || symlink("far", BASE "/link"))
		return test(1, "Creating more test files in %s", BASE);

	result += test(movefile(BASE "/link", OTHER), "movefile() of a symlink to another file system");
	result += test(lstat(OTHER "/link", &st) || !S_ISLNK(st.st_mode), "It is still a symlink");
	result += test(!lstat(BASE "/link", &st), "And the original is gone");

	result += test(movefile(BASE "/far", OTHER "/far"), "movefile() of a file to another file system");
	result += test(fexist(BASE "/far") || content(OTHER "/far", "far"), "The file is there, and only there");
	result += test(stat(OTHER "/far", &st) || st.st_mtim.tv_sec != times[1].tv_sec, "With its modification time");
	result += test((st.st_mode & 07777) != 06755, "And its mode, we own it as before, %04o", st.st_mode & 07777);

	if (writesf("old", "w", OTHER "/victim") || symlink("victim", OTHER "/trap") || writesf("new", "w", BASE "/new"))
		return test(1, "Creating even more test files");

	result += test(movefile(BASE "/new", OTHER "/trap"), "movefile() to where a symlink is");
	result += test(lstat(OTHER "/trap", &st) || !S_ISREG(st.st_mode) || content(OTHER "/trap", "new"), "The symlink is replaced");
	result += test(content(OTHER "/victim", "old"), "What it pointed to is intact");

	/* Root can read anything, so this only says something for the rest of us */
	if (geteuid() && !writesf("secret", "w", BASE "/secret") && !chmod(BASE "/secret", 0)) {
		result += test(!movefile(BASE "/secret", OTHER "/victim"), "movefile() that fails, of a file we cannot read");
		result += test(content(OTHER "/victim", "old"), "What was at the destination is intact");
		result += test(!fexist(BASE "/secret"), "And so is the source");
		result += test(systemf("ls -A %s | grep -q 'victim\\.'", OTHER) == 0, "Nothing is left behind");
	}

	result += test(!movefile(BASE "/dir", OTHER "/victim") || errno != EISDIR || content(OTHER "/victim", "old"),
		       "movefile() of a directory onto a file fails");
	result += test(!movefile(BASE "/dir", OTHER "/dir") || errno != EISDIR, "movefile() of a directory fails with EISDIR");
	result += test(!fexist(BASE "/dir/two"), "The directory is intact");

done:
	rmrf(BASE);
	rmrf(OTHER);

	return result;
}

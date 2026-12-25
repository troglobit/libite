#include "check.h"

#define BASE "/tmp/libite-dirempty"

int main(void)
{
	int result = 0;

	rmrf(BASE);
	if (makepath(BASE "/empty") || makepath(BASE "/full") || touch(BASE "/full/.hidden") ||
	    touch(BASE "/file") || symlink("empty", BASE "/link"))
		return test(1, "Creating test tree in %s", BASE);

	result += test(!is_dir_empty(BASE "/empty"), "is_dir_empty() of an empty directory");
	result += test(!is_dir_empty(BASE "/link"), "is_dir_empty() of a symlink to an empty directory");
	result += test(is_dir_empty(BASE "/full"), "is_dir_empty() of a directory with a hidden file");
	result += test(is_dir_empty(BASE), "is_dir_empty() of a directory with sub-directories");
	result += test(is_dir_empty(BASE "/file"), "is_dir_empty() of a file is 0");
	result += test(is_dir_empty(BASE "/enoent"), "is_dir_empty() of a missing directory is 0");
	result += test(is_dir_empty(NULL), "is_dir_empty(NULL) is 0");

	rmrf(BASE);

	return result;
}

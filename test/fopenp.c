#include <grp.h>
#include "check.h"

#define BASE "/tmp/libite-fopenp"

int main(void)
{
	struct group *gr = getgrgid(getgid());
	struct stat st;
	int result = 0;
	FILE *fp;

	rmrf(BASE);
	if (makepath(BASE))
		return test(1, "Creating %s", BASE);

	umask(0077);

	fp = fopenp(BASE "/file", 0644, NULL);
	result += test(!fp || fputs("hello\n", fp) == EOF, "fopenp() opens a file for writing");
	if (fp)
		fclose(fp);
	result += test(stat(BASE "/file", &st) || (st.st_mode & 07777) != 0644, "fopenp() mode is not cut by the umask");

	errno = 0;
	fp = fopenp(BASE "/nogroup", 0644, "libite-no-such-group");
	result += test(fp || errno != ENOENT, "fopenp() with unknown group fails with ENOENT");
	result += test(fexist(BASE "/nogroup"), "fopenp() with unknown group creates no file");

	fp = fopenp(NULL, 0644, NULL);
	result += test(fp || errno != EINVAL, "fopenp(NULL) fails with EINVAL");

	fp = fopenp(BASE "/enoent/file", 0644, NULL);
	result += test(fp || errno != ENOENT, "fopenp() in a missing directory fails with ENOENT");

	if (gr) {
		fp = fopenfp(0640, gr->gr_name, "%s/%s", BASE, "group");
		result += test(!fp, "fopenfp() with formatted path and group %s", gr->gr_name);
		if (fp)
			fclose(fp);
		result += test(stat(BASE "/group", &st) || st.st_gid != getgid() || (st.st_mode & 07777) != 0640,
			       "fopenfp() sets group and mode");
	}

	rmrf(BASE);

	return result;
}

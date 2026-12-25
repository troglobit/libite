#include "check.h"

#define MTAB "/tmp/libite-ismnt"

int main(void)
{
	struct { const char *dir, *opt; int exp; } tc[] = {
		{ "/",        NULL,       1 },
		{ "/",        "rw",       1 },
		{ "/",        "ro",       0 },
		{ "/",        "r",        0 },
		{ "/",        "errors",   1 },
		{ "/boot",    "ro",       1 },
		{ "/boot",    "rw",       0 },
		{ "/bo",      NULL,       0 },
		{ "/boot/",   NULL,       0 },
		{ "/var/lib", NULL,       0 },
		{ "/mnt/a b", NULL,       1 },
		{ "/mnt",     "ro",       1 },
		{ "/mnt",     "rw",       0 },
	};
	int result = 0;
	FILE *fp;

	fp = fopen(MTAB, "w");
	if (!fp)
		return test(1, "Creating %s", MTAB);
	fputs("/dev/sda2 / ext4 rw,relatime,errors=remount-ro 0 0\n"
	      "/dev/sda1 /boot vfat ro,noatime 0 0\n"
	      "tmpfs /mnt/a\\040b tmpfs rw 0 0\n"
	      "/dev/sdb1 /mnt ext4 rw 0 0\n"
	      "/dev/sdc1 /mnt ext4 ro 0 0\n", fp);
	fclose(fp);

	for (size_t i = 0; i < NELEMS(tc); i++)
		result += test(ismnt(MTAB, tc[i].dir, tc[i].opt) != tc[i].exp, "ismnt(%s, %s) is %d",
			       tc[i].dir, tc[i].opt ?: "NULL", tc[i].exp);

	result += test(ismnt("/tmp/libite-enoent", "/", NULL), "ismnt() of a missing file is 0");
	result += test(ismnt(MTAB, NULL, NULL), "ismnt() of a NULL dir is 0");
	remove(MTAB);

	if (fexist("/proc/mounts")) {
		result += test(!fismnt("/proc"), "fismnt(/proc) is 1");
		result += test(fismnt("/tmp/libite-enoent"), "fismnt() of a missing directory is 0");
	}

	return result;
}

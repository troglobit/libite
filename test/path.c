#include "check.h"

static int basenames(void)
{
	struct { const char *path, *exp; } tc[] = {
		{ "/usr/lib/libite.so", "libite.so" },
		{ "relative/file",      "file"      },
		{ "file",               "file"      },
		{ "/usr/lib/",          ""          },
		{ "/",                  ""          },
		{ "",                   ""          },
	};
	int result = 0;

	for (size_t i = 0; i < NELEMS(tc); i++) {
		const char *nm = basenm(tc[i].path);

		result += test(!nm || strcmp(nm, tc[i].exp), "basenm(\"%s\") is \"%s\"", tc[i].path, tc[i].exp);
	}
	result += test(basenm(NULL) != NULL, "basenm(NULL) is NULL");

	return result;
}

static int pasting(void)
{
	struct { const char *dir, *file, *exp; } tc[] = {
		{ "/etc",  "fstab",  "/etc/fstab" },
		{ "/etc/", "fstab",  "/etc/fstab" },
		{ "/etc",  "/fstab", "/etc/fstab" },
		{ "/etc/", "/fstab", "/etc/fstab" },
		{ "/",     "fstab",  "/fstab"     },
		{ "",      "fstab",  "/fstab"     },
		{ NULL,    "fstab",  "/fstab"     },
		{ "/etc",  NULL,     "/etc/"      },
		{ "/etc",  "",       "/etc/"      },
	};
	char buf[32];
	int result = 0;
	int len;

	for (size_t i = 0; i < NELEMS(tc); i++) {
		len = paste(buf, sizeof(buf), tc[i].dir, tc[i].file);
		result += test(len != (int)strlen(tc[i].exp) || strcmp(buf, tc[i].exp),
			       "paste(%s, %s) is %s", tc[i].dir ?: "NULL", tc[i].file ?: "NULL", tc[i].exp);
	}

	len = paste(buf, 8, "/etc", "fstab");
	result += test(len != 10 || strcmp(buf, "/etc/fs"), "paste() reports truncation");

	return result;
}

static int dirlens(void)
{
	struct { const char *path; int exp; } tc[] = {
		{ "/etc/fstab",    4 },
		{ "/etc/",         4 },
		{ "relative/file", 8 },
		{ "/fstab",        1 },
		{ "/",             0 },
		{ "fstab",         0 },
		{ "",              0 },
		{ NULL,            0 },
	};
	char path[] = "/usr/lib/libite.so";
	int result = 0;
	int len;

	for (size_t i = 0; i < NELEMS(tc); i++)
		result += test(dirlen(tc[i].path) != tc[i].exp, "dirlen(%s) is %d", tc[i].path ?: "NULL", tc[i].exp);

	/* Visits /usr/lib, /usr, and /.  The limit is for when it does not stop */
	for (int i = 0; i < 5 && (len = dirlen(path)); i++)
		path[len] = 0;
	result += test(len || strcmp(path, "/"), "dirlen() walks up to the root, and stops");

	return result;
}

static int belows(void)
{
	struct { const char *path, *dir; int exp; } tc[] = {
		{ "/dev/shm",    "/dev",   1 },
		{ "/dev/shm",    "/dev/",  1 },
		{ "/dev/shm",    "/dev//", 1 },
		{ "/dev",        "/dev",   1 },
		{ "/dev/",       "/dev",   1 },
		{ "/dev",        "/dev/",  1 },
		{ "/devices",    "/dev",   0 },
		{ "/de",         "/dev",   0 },
		{ "/",           "/dev",   0 },
		{ "/dev/shm",    "/",      1 },
		{ "/",           "/",      1 },
		{ "dev/shm",     "/",      0 },
		{ "run/lock",    "run",    1 },
		{ "runner",      "run",    0 },
		{ "a/b",         "a",      1 },
		{ "ab",          "a",      0 },
		{ "/dev",        "",       0 },
		{ NULL,          "/dev",   0 },
		{ "/dev",        NULL,     0 },
	};
	int result = 0;

	for (size_t i = 0; i < NELEMS(tc); i++)
		result += test(below(tc[i].path, tc[i].dir) != tc[i].exp, "below(%s, %s) is %d",
			       tc[i].path ?: "NULL", tc[i].dir ?: "NULL", tc[i].exp);

	return result;
}

int main(void)
{
	return basenames() + pasting() + dirlens() + belows();
}

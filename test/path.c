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

int main(void)
{
	return basenames() + pasting();
}

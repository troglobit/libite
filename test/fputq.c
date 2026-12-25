#include "check.h"

static int check(int (*fn)(const char *, FILE *), const char *name, const char *str, const char *exp)
{
	char *buf = NULL;
	size_t len = 0;
	FILE *fp;
	int rc;

	fp = open_memstream(&buf, &len);
	if (!fp)
		return test(1, "open_memstream()");

	rc = fn(str, fp);
	fclose(fp);

	rc = test(rc || strcmp(buf, exp), "%s(%s) is %s", name, str, exp);
	free(buf);

	return rc;
}

int main(void)
{
	struct { const char *str, *dq, *sq; } tc[] = {
		{ "",             "\"\"",                 "''"                 },
		{ "hello",        "\"hello\"",            "'hello'"            },
		{ "hello world",  "\"hello world\"",      "'hello world'"      },
		{ "say \"hi\"",   "\"say \\\"hi\\\"\"",   "'say \"hi\"'"       },
		{ "back\\slash",  "\"back\\\\slash\"",    "'back\\slash'"      },
		{ "it's",         "\"it's\"",             "'it'\\''s'"         },
		{ "$(reboot)",    "\"$(reboot)\"",        "'$(reboot)'"        },
	};
	int result = 0;
	FILE *fp;

	for (size_t i = 0; i < NELEMS(tc); i++) {
		result += check(fputq,  "fputq",  tc[i].str, tc[i].dq);
		result += check(fputsq, "fputsq", tc[i].str, tc[i].sq);
	}

	result += check(fputqw, "fputqw", "",              "");
	result += check(fputqw, "fputqw", " \t ",          "");
	result += check(fputqw, "fputqw", "-a",            " '-a'");
	result += check(fputqw, "fputqw", "  -a\t-b  c ",  " '-a' '-b' 'c'");
	result += check(fputqw, "fputqw", "-o it's;reboot", " '-o' 'it'\\''s;reboot'");

	/* The stream is unbuffered, so every write fails right away */
	fp = fopen("/dev/full", "w");
	if (fp) {
		setbuf(fp, NULL);
		result += test(fputq("hello", fp)  != EOF, "fputq() returns EOF on write error");
		result += test(fputsq("hello", fp) != EOF, "fputsq() returns EOF on write error");
		result += test(fputqw("hello", fp) != EOF, "fputqw() returns EOF on write error");
		fclose(fp);
	}

	return result;
}

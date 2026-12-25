#include <err.h>
#include "check.h"

#define FILE_NAME "/tmp/libite-systemv.txt"

int main(void)
{
	struct { char *args[4]; int rc; } list[] = {
		{ { "/app/enoent", NULL },             127 },
		{ { "false", NULL },                     1 },
		{ { "true", NULL },                      0 },
		{ { "sh", "-c", "exit 42", NULL },      42 },
		{ { "sh", "-c", "kill -9 $$", NULL },   -1 },
	};
	char *echo[] = { "echo", "hello;", "world", NULL };
	char *cat[]  = { "cat", NULL };
	char buf[32] = "";
	int result = 0;
	FILE *in, *out;
	int rc;

	for (size_t i = 0; i < NELEMS(list); i++) {
		rc = systemv_silent(list[i].args);
		result += test(rc != list[i].rc, "%s %s returns %d", list[i].args[0],
			       list[i].args[1] ? list[i].args[2] : "", list[i].rc);
	}

	rc = systemv(NULL);
	result += test(rc != -1 || errno != EINVAL, "systemv(NULL) fails with EINVAL");

	/* No shell, so the semicolon is just text */
	out = fopen(FILE_NAME, "w+");
	if (!out)
		err(1, "Failed creating %s", FILE_NAME);
	rc = fsystemv(echo, NULL, out, NULL);
	rewind(out);
	result += test(rc || !fgets(buf, sizeof(buf), out) || strcmp(buf, "hello; world\n"),
		       "fsystemv() redirects stdout");
	fclose(out);

	in  = fopen(FILE_NAME, "r");
	out = tempfile();
	if (!in || !out)
		err(1, "Failed opening files");
	buf[0] = 0;
	rc = fsystemv(cat, in, out, NULL);
	rewind(out);
	result += test(rc || !fgets(buf, sizeof(buf), out) || strcmp(buf, "hello; world\n"),
		       "fsystemv() redirects stdin");
	fclose(in);
	fclose(out);

	erase(FILE_NAME);

	return result;
}

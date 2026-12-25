#include "check.h"

#define BASE "/tmp/libite-copyfilecb"
#define SIZE (5 * BUFSIZ + 123)

struct state {
	size_t calls, done, total;
	size_t stop;		/* Cancel when this many bytes are done */
	int    backwards;
};

static int cb(size_t done, size_t total, void *arg)
{
	struct state *st = arg;

	if (done <= st->done)
		st->backwards = 1;

	st->calls++;
	st->done  = done;
	st->total = total;

	return st->stop && done >= st->stop;
}

int main(void)
{
	struct state st = { 0 };
	struct stat sb;
	int result = 0;
	ssize_t rc;
	char *buf;
	FILE *fp;

	rmrf(BASE);
	buf = calloc(1, SIZE);
	fp = makepath(BASE) || !buf ? NULL : fopen(BASE "/src", "w");
	if (!fp || fwrite(buf, SIZE, 1, fp) != 1 || fclose(fp))
		return test(1, "Creating test file in %s", BASE);

	rc = copyfilecb(BASE "/src", BASE "/dst", 0, 0, cb, &st);
	result += test(rc != SIZE, "copyfilecb() copies the file");
	result += test(st.calls < 2 || st.backwards, "copyfilecb() calls back with rising counts");
	result += test(st.done != SIZE || st.total != SIZE, "copyfilecb() ends with all bytes done");

	rc = copyfilecb(BASE "/src", BASE "/part", BUFSIZ + 1, 0, cb, &st);
	result += test(rc != BUFSIZ + 1 || st.total != BUFSIZ + 1, "copyfilecb() of part of a file");

	rc = copyfilecb(BASE "/src", BASE "/nocb", 0, 0, NULL, NULL);
	result += test(rc != SIZE, "copyfilecb() without a callback");

	st = (struct state){ .stop = 2 * BUFSIZ };
	rc = copyfilecb(BASE "/src", BASE "/cancel", 0, 0, cb, &st);
	result += test(rc != -1 || errno != ECANCELED, "copyfilecb() fails with ECANCELED when cancelled");
	result += test(st.calls != 2, "copyfilecb() stops calling back");
	result += test(stat(BASE "/cancel", &sb) || sb.st_size != 2 * BUFSIZ, "copyfilecb() leaves what it had copied");

	free(buf);
	rmrf(BASE);

	return result;
}

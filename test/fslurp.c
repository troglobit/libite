#include "check.h"

#define FILE_NAME "/tmp/libite-fslurp.txt"
#define SIZE      (3 * BUFSIZ + 17)	/* Forces the buffer to grow */

int main(void)
{
	int result = 0;
	char *buf, *ref;
	size_t len = 0;
	FILE *fp;

	ref = malloc(SIZE);
	if (!ref)
		return 1;
	for (size_t i = 0; i < SIZE; i++)
		ref[i] = (char)(i % 251);	/* Includes NUL bytes */

	fp = fopen(FILE_NAME, "w");
	if (!fp || fwrite(ref, 1, SIZE, fp) != SIZE || fclose(fp))
		return 1;

	buf = fslurp(&len, "/tmp/%s", "libite-fslurp.txt");
	result += test(!buf, "fslurp() reads the file");
	if (buf) {
		result += test(len != SIZE, "fslurp() returns the length, %d", SIZE);
		result += test(memcmp(buf, ref, SIZE), "fslurp() data matches, also past NUL bytes");
		result += test(buf[len] != 0, "fslurp() NUL terminates the buffer");
		free(buf);
	}

	/* Size is reported as zero in procfs */
	buf = fslurp(&len, "/proc/%s/cmdline", "self");
	result += test(!buf || len == 0, "fslurp() reads /proc/self/cmdline");
	free(buf);

	buf = fslurp(NULL, "%s", FILE_NAME);
	result += test(!buf, "fslurp() without a length pointer");
	free(buf);

	truncate(FILE_NAME, 0);
	buf = fslurp(&len, "%s", FILE_NAME);
	result += test(!buf || len != 0 || buf[0] != 0, "fslurp() of an empty file is an empty string");
	free(buf);

	buf = fslurp(&len, "/nonexistent/%d", 42);
	result += test(buf != NULL || errno != ENOENT, "fslurp() fails on a missing file");

	erase(FILE_NAME);
	free(ref);

	return result;
}

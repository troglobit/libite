/* rsync() must handle paths longer than the 256 bytes it once had room for */
#include "check.h"

#define BASE "/tmp/libite-rsync-long"

int main(void)
{
	char a[181], b[101];	/* BASE/src/a/b is well over 256 bytes */
	int result = 0;

	memset(a, 'a', sizeof(a) - 1);
	memset(b, 'b', sizeof(b) - 1);
	a[sizeof(a) - 1] = b[sizeof(b) - 1] = 0;

	rmrf(BASE);
	if (fmkpath(0755, BASE "/src/%s/%s", a, b)       ||
	    touchf(BASE "/src/%s/%s/marker", a, b)       ||
	    touchf(BASE "/src/%s/marker", a)             ||
	    makepath(BASE "/dst"))
		return test(1, "Creating test tree in %s", BASE);

	result += test(rsync(BASE "/src/", BASE "/dst/", 0, NULL), "rsync() of a tree with long paths");
	result += test(!fexistf(BASE "/dst/%s/marker", a), "rsync() copies the file with a short path");
	result += test(!fexistf(BASE "/dst/%s/%s/marker", a, b), "rsync() copies the file with a long path");

	/* Remove the long one from the source and sync again */
	if (fremove(BASE "/src/%s/%s/marker", a, b))
		return test(1, "Removing long path from %s", BASE);

	result += test(rsync(BASE "/src/", BASE "/dst/", LITE_FOPT_RSYNC_DELETE, NULL), "rsync() with delete");
	result += test(fexistf(BASE "/dst/%s/%s/marker", a, b), "rsync() prunes the file with a long path");
	result += test(!fexistf(BASE "/dst/%s/marker", a), "rsync() keeps the file with a short path");

	rmrf(BASE);

	return result;
}

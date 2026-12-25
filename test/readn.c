#include <signal.h>
#include "check.h"

#define SIZE (256 * 1024)	/* Larger than a pipe buffer */

int main(void)
{
	char *src, *dst, small[8];
	int result = 0;
	int fd[2];
	pid_t pid;
	ssize_t n;

	src = malloc(SIZE);
	dst = calloc(1, SIZE);
	if (!src || !dst || pipe(fd))
		return 1;

	for (size_t i = 0; i < SIZE; i++)
		src[i] = (char)(i * 31);

	/* Writer hands over the data in pieces, to force short reads */
	pid = fork();
	if (pid == -1)
		return 1;
	if (pid == 0) {
		close(fd[0]);
		if (writen(fd[1], src, 10) != 10)
			_exit(1);
		usleep(50000);
		if (writen(fd[1], &src[10], SIZE - 10) != SIZE - 10)
			_exit(1);
		if (writen(fd[1], "end", 3) != 3)
			_exit(1);
		_exit(0);
	}
	close(fd[1]);

	n = readn(fd[0], dst, SIZE);
	result += test(n != SIZE, "readn() returns all %d bytes", SIZE);
	result += test(memcmp(src, dst, SIZE), "readn() data matches what writen() sent");

	n = readn(fd[0], small, sizeof(small));
	result += test(n != 3 || memcmp(small, "end", 3), "readn() is short at end of file");

	n = readn(fd[0], small, sizeof(small));
	result += test(n != 0, "readn() returns 0 at end of file");
	close(fd[0]);

	n = readn(-1, small, sizeof(small));
	result += test(n != -1 || errno != EBADF, "readn() fails on a bad descriptor");

	signal(SIGPIPE, SIG_IGN);
	if (pipe(fd))
		return 1;
	close(fd[0]);
	n = writen(fd[1], "x", 1);
	result += test(n != -1 || errno != EPIPE, "writen() fails on a closed pipe");
	close(fd[1]);

	free(src);
	free(dst);

	return result;
}

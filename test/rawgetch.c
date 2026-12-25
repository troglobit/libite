/* Only the fallback can be tested, there is no terminal in make check */
#include "check.h"

int main(void)
{
	int result = 0;
	int fd[2];

	if (pipe(fd) || write(fd[1], "y\xff", 2) != 2)
		return test(1, "Creating pipe");
	close(fd[1]);
	dup2(fd[0], STDIN_FILENO);

	result += test(rawgetch() != 'y', "rawgetch() reads a key from a pipe");
	result += test(rawgetch() != 0xff, "rawgetch() tells byte 0xff from EOF");
	result += test(rawgetch() != EOF, "rawgetch() returns EOF at end of file");

	return result;
}

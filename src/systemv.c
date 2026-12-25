/* Run a command without a shell, like system() with an argument vector
 *
 * Copyright (c) 2023-2026  Joachim Wiberg <troglobit@gmail.com>
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

/**
 * @file systemv.c
 * @author Joachim Wiberg
 * @date 2023-2026
 * @copyright ISC License
 */

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/**
 * Run a command without a shell, with optional redirection
 * @param args  NULL terminated list of command and arguments
 * @param in    Stream to use as stdin for the command, or @c NULL
 * @param out   Stream to use as stdout for the command, or @c NULL
 * @param err   Stream to use as stderr for the command, or @c NULL
 *
 * Like system(), but the command is handed to execvp() as is.  There
 * is no shell involved, so arguments need no quoting and cannot be
 * used for shell injection.  A stream that is @c NULL is inherited
 * from the caller.
 *
 * @returns If the command exits normally, its exit code, 127 if it
 * could not be run.  If the command is signalled the return value is
 * -1 and @a errno is set to @c EINTR.  On other errors -1 is returned
 * with @a errno set by fork() or waitpid().
 * @ingroup proc
 */
int fsystemv(char **args, FILE *in, FILE *out, FILE *err)
{
	sigset_t mask, oldmask;
	int saved, rc = -1;
	pid_t pid;

	if (!args || !args[0]) {
		errno = EINVAL;
		return -1;
	}

	/* Keep a SIGCHLD handler in the caller from reaping our child */
	sigemptyset(&mask);
	sigaddset(&mask, SIGCHLD);
	sigprocmask(SIG_BLOCK, &mask, &oldmask);

	pid = fork();
	if (pid == 0) {
		sigprocmask(SIG_SETMASK, &oldmask, NULL);

		if (in)
			dup2(fileno(in), STDIN_FILENO);
		if (out)
			dup2(fileno(out), STDOUT_FILENO);
		if (err)
			dup2(fileno(err), STDERR_FILENO);

		execvp(args[0], args);
		_exit(127);
	}

	if (pid > 0) {
		int status;
		pid_t ret;

		do {
			ret = waitpid(pid, &status, 0);
		} while (ret == -1 && errno == EINTR);

		if (ret != -1 && WIFEXITED(status)) {
			errno = 0;
			rc = WEXITSTATUS(status);
		} else if (ret != -1 && WIFSIGNALED(status)) {
			errno = EINTR;
		}
	}

	saved = errno;
	sigprocmask(SIG_SETMASK, &oldmask, NULL);
	errno = saved;

	return rc;
}

/**
 * Run a command without a shell
 * @param args  NULL terminated list of command and arguments
 *
 * @returns See fsystemv().
 * @ingroup proc
 */
int systemv(char **args)
{
	return fsystemv(args, NULL, NULL, NULL);
}

/**
 * Run a command without a shell, discarding its output
 * @param args  NULL terminated list of command and arguments
 *
 * Like systemv(), with stdout and stderr sent to /dev/null.
 *
 * @returns See fsystemv().
 * @ingroup proc
 */
int systemv_silent(char **args)
{
	FILE *fp = fopen("/dev/null", "w");
	int saved, rc;

	rc = fsystemv(args, NULL, fp, fp);
	saved = errno;
	if (fp)
		fclose(fp);
	errno = saved;

	return rc;
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

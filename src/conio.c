/* A conio.h like implementation for VTANSI displays.
 *
 * Copyright (c) 2009-2021  Joachim Wiberg <troglobit@gmail.com>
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
 * @file conio.c
 * @author Joachim Wiberg
 * @date 2009-2021
 * @copyright ISC License
 */

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "conio.h"

static struct termios cooked;
static int            israw;

/**
 * Probe terminal size
 * @param row pointer to integer to store number of rows
 * @param col pointer to integer to store number of columns
 *
 * Most terminals know their size, and then it is returned right away.
 * That makes the function cheap enough to call again when the terminal
 * is resized, on @c SIGWINCH.
 *
 * If the size is not known, e.g., on a serial console, and stdin and
 * stdout are a TTY, it is set in raw mode to silently ask the size using
 * ANSI escape sequences.  This is achieved by trying to go to corner
 * 999,999 followed by querying the cursor position.  Afterwards the TTY
 * is returned to the state it was before, e.g. cooked.
 *
 * If stdio is @a not a TTY, then a default 24x80 is returned.
 * @ingroup term
 */
void initscr(int *row, int *col)
{
	if (!row || !col)
		return;

#ifdef TIOCGWINSZ
	struct winsize ws;

	if (!ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) && ws.ws_row > 0 && ws.ws_col > 0) {
		*row = ws.ws_row;
		*col = ws.ws_col;
		return;
	}
#endif

#if defined(TCSANOW) && defined(POLLIN)
	struct termios tc, saved;
	struct pollfd fd = { STDIN_FILENO, POLLIN, 0 };

	if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
		*row = 24;
		*col = 80;
		return;
	}

	/* Disable echo to terminal while probing */
	tcgetattr(STDOUT_FILENO, &tc);
	saved = tc;
	tc.c_cflag |= (CLOCAL | CREAD);
	tc.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
	tcsetattr(STDOUT_FILENO, TCSANOW, &tc);

	/*
	 * Save cursor pos+attr
	 * Diable top+bottom margins
	 * Set cursor at the far bottom,right pos
	 * Query term for resulting pos
	 */
	fprintf(stdout, "\e7" "\e[r" "\e[999;999H" "\e[6n");
	fflush(stdout);

	/*
	 * Wait here for terminal to echo back \e[row,lineR ...
	 */
	if (poll(&fd, 1, 300) <= 0 || scanf("\e[%d;%dR", row, col) != 2) {
		*row = 24;
		*col = 80;
	}

	/*
	 * Restore above saved cursor pos+attr
	 */
	fprintf(stdout, "\e8");
	fflush(stdout);

	/* Restore terminal */
	tcsetattr(STDOUT_FILENO, TCSANOW, &saved);

	return;
#else
	*row = 24;
	*col = 80;
#endif
}

/**
 * Set the terminal in raw mode
 *
 * In raw mode every key is available to the program as it is pressed,
 * without echo, and without the terminal acting on any of them, e.g.,
 * Ctrl-C is a key like any other.  Output is not processed either, so
 * a newline only moves down, use "\r\n" to start a new line.
 *
 * Use with getkey() for a full screen program.  The mode the terminal
 * was in is saved, call ttcooked() to restore it before the program
 * exits, or runs another program.
 *
 * @returns POSIX OK(0) on success, or non-zero with @a errno set, e.g.,
 * @c ENOTTY if stdin is not a terminal.
 * @ingroup term
 */
int ttraw(void)
{
	struct termios raw;

	if (israw)
		return 0;

	if (tcgetattr(STDIN_FILENO, &cooked))
		return 1;

	raw = cooked;
	raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
	raw.c_oflag &= ~OPOST;
	raw.c_cflag |= CS8;
	raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
	raw.c_cc[VMIN]  = 1;
	raw.c_cc[VTIME] = 0;

	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw))
		return 1;
	israw = 1;

	return 0;
}

/**
 * Restore the terminal to the mode it had before ttraw()
 *
 * @returns POSIX OK(0) on success, also when the terminal is not in
 * raw mode, or non-zero with @a errno set.
 * @ingroup term
 */
int ttcooked(void)
{
	if (!israw)
		return 0;

	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &cooked))
		return 1;
	israw = 0;

	return 0;
}

/* Next byte from stdin, waiting at most msec for it, -1 is forever */
static int getbyte(int msec)
{
	struct pollfd pfd = { STDIN_FILENO, POLLIN, 0 };
	unsigned char c;
	ssize_t n;

	while (1) {
		n = poll(&pfd, 1, msec);
		if (n > 0)
			n = read(STDIN_FILENO, &c, 1);
		if (n == -1 && errno == EINTR && msec < 0)
			return K_INTR;
		if (n == -1 && errno == EINTR)
			continue;
		if (n <= 0)
			return EOF;

		return c;
	}
}

/* The rest of an escape sequence should follow within this time */
#define ESC_TIMEOUT 50

/* Keys that end with a tilde: ESC [ num ~ */
static int tilde(int num)
{
	switch (num) {
	case 1: case 7:	return K_HOME;
	case 2:		return K_INS;
	case 3:		return K_DEL;
	case 4: case 8:	return K_END;
	case 5:		return K_PGUP;
	case 6:		return K_PGDN;
	case 11 ... 15:	return K_F1 + num - 11;
	case 17 ... 21:	return K_F6 + num - 17;
	case 23: case 24: return K_F11 + num - 23;
	}

	return K_UNKNOWN;
}

/* Keys that end with a letter: ESC [ letter, or ESC O letter */
static int letter(int c)
{
	switch (c) {
	case 'A':	return K_UP;
	case 'B':	return K_DOWN;
	case 'C':	return K_RIGHT;
	case 'D':	return K_LEFT;
	case 'H':	return K_HOME;
	case 'F':	return K_END;
	case 'P' ... 'S': return K_F1 + c - 'P';
	}

	return K_UNKNOWN;
}

/**
 * Read a key from the terminal
 *
 * Reads one key from stdin.  The escape sequences that VT100 style
 * terminals send for the arrow keys, function keys, and so on, are
 * returned as one key, @c K_UP, @c K_F1, etc.  A modifier held with
 * such a key, e.g., Ctrl with an arrow key, is ignored.
 *
 * Other keys are returned as the byte they send, which for a control
 * key is its ASCII code, e.g., @c K_ESC, or 1 for Ctrl-A.  A character
 * outside ASCII is returned as the bytes of its UTF-8 encoding, one for
 * each call.
 *
 * The terminal should be in raw mode, see ttraw(), or a key is not seen
 * until the user presses enter.  Reading is done with read(2), so do
 * not mix with getchar() and other buffered input from stdin.
 *
 * @returns The key, @c K_UNKNOWN for a sequence that is not recognized,
 * @c K_INTR if a signal arrived while waiting for a key, e.g.,
 * @c SIGWINCH, or @c EOF on end of file or error.  A signal that
 * arrives in the middle of an escape sequence is not reported.
 * @ingroup term
 */
int getkey(void)
{
	static int pending = EOF;
	int c, num = 0;

	if (pending != EOF) {
		c = pending;
		pending = EOF;
		return c;
	}

	c = getbyte(-1);
	if (c != K_ESC)
		return c;

	c = getbyte(ESC_TIMEOUT);
	if (c == EOF)
		return K_ESC;	/* The escape key itself */

	if (c == 'O')
		return letter(getbyte(ESC_TIMEOUT));

	if (c != '[') {
		pending = c;	/* Alt-key, or escape and then a key */
		return K_ESC;
	}

	c = getbyte(ESC_TIMEOUT);
	if (c == '[') {
		/* Linux console: ESC [ [ A for F1, to E for F5 */
		c = getbyte(ESC_TIMEOUT);
		return c >= 'A' && c <= 'E' ? K_F1 + c - 'A' : K_UNKNOWN;
	}

	/*
	 * Parameters, of which only the first is the key: ESC [ 1 ; 5 A
	 * Anything up to the final byte is read, so that what is left of
	 * an unknown sequence does not come back as keys.
	 */
	for (int first = 1; c >= ' ' && c <= '?'; c = getbyte(ESC_TIMEOUT)) {
		if (c < '0' || c > '9')
			first = 0;
		else if (first && num < 100)
			num = num * 10 + c - '0';
	}

	if (c == '~')
		return tilde(num);

	return letter(c);
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 * End:
 */

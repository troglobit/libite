/* lc - a small two-pane file manager, an example of what is in libite
 *
 * Copyright (c) 2026  Joachim Wiberg <troglobit@gmail.com>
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

/*
 * Two directories side by side.  Files are copied and moved from the
 * active pane to the other one.  See the bottom line for the keys, and
 * F1 for help.  What is typed goes to a command line, and is run in the
 * directory of the active pane.
 */

#include <fnmatch.h>
#include <langinfo.h>
#include <limits.h>
#include <locale.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>

#include "lite.h"
#include "conio.h"

struct entry {
	char        *name;
	struct stat  st;
};

struct pane {
	char          cwd[PATH_MAX];
	struct entry *ent;
	int           num;	/* Number of entries */
	int           cur;	/* Entry the cursor is on */
	int           top;	/* First entry shown */
};

static struct pane panes[2];
static int         active;		/* Pane with the cursor */
static int         rows, cols;		/* Size of the screen */
static char        message[256];	/* Shown once, on the status line */
static char        command[256];	/* The command line */
static size_t      cursor;		/* Where in it the cursor is */
static char       *history[32];		/* Commands run, the latest last */
static int         recalled;		/* The one shown, or the number of them */
static volatile sig_atomic_t resized;	/* Set by SIGWINCH */
static int         hidden = 1;		/* Show files starting with a dot */
static int         order;		/* What to sort the files by */

static const char *orders[] = { "name", "size", "time" };

/* Line drawing characters, plain ones for a terminal without UTF-8 */
enum { HL, VL, TL, TR, BL, BR };
static const char *ascii[] = { "-", "|", "+", "+", "+", "+" };
static const char *utf8[]  = { "─", "│", "┌", "┐", "└", "┘" };
static const char **box    = ascii;

#define TOP      2			/* The menu bar is above the panes */
#define HEIGHT   (rows - 6)		/* Entries that fit in a pane */
#define STATUS   (rows - 2)		/* Line for messages and questions */

/* What the pull-down menu can ask for, besides the function keys */
enum { CMD_HIDDEN = 0x1000, CMD_SORT };
#define ENTER    '\r'
#define CTRL(c)  ((c) & 0x1f)

/* Message for the status line, shown until the next key */
static void say(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(message, sizeof(message), fmt, ap);
	va_end(ap);
}

/* Directories first, then by what the user chose, largest and latest first */
static int compare(const void *a, const void *b)
{
	const struct entry *ea = a, *eb = b;
	int da = S_ISDIR(ea->st.st_mode), db = S_ISDIR(eb->st.st_mode);

	if (da != db)
		return db - da;

	if (order == 1 && ea->st.st_size != eb->st.st_size)
		return ea->st.st_size < eb->st.st_size ? 1 : -1;
	if (order == 2 && ea->st.st_mtime != eb->st.st_mtime)
		return ea->st.st_mtime < eb->st.st_mtime ? 1 : -1;

	return strcmp(ea->name, eb->name);
}

/* Filter for dir(), non-zero for the files to list */
static int visible(const char *file)
{
	return hidden || file[0] != '.';
}

/* Read the directory of a pane, the cursor stays on @keep if it is there */
static void load(struct pane *p, const char *keep)
{
	char path[PATH_MAX];
	char **list = NULL;
	int num, up;

	for (int i = 0; i < p->num; i++)
		free(p->ent[i].name);
	free(p->ent);

	num = dir(p->cwd, "", visible, &list, 0);
	if (num < 0) {
		say("Cannot read %s: %s", p->cwd, strerror(errno));
		num = 0;
	}

	/* The way up is always first, except in the root */
	up = strcmp(p->cwd, "/") != 0;

	p->num = 0;
	p->ent = calloc(num + up, sizeof(*p->ent));
	if (!p->ent) {
		while (num > 0)
			free(list[--num]);
		up = 0;
	}
	if (up)
		p->ent[p->num++].name = strdup("..");

	for (int i = 0; i < num; i++) {
		struct entry *e = &p->ent[p->num++];

		e->name = list[i];
		paste(path, sizeof(path), p->cwd, e->name);
		lstat(path, &e->st);
	}
	free(list);

	if (p->num - up > 1)
		qsort(&p->ent[up], p->num - up, sizeof(*p->ent), compare);

	for (int i = 0; keep && i < p->num; i++) {
		if (!strcmp(p->ent[i].name, keep))
			p->cur = i;
	}
	p->cur = max(0, min(p->cur, p->num - 1));
}

/* Path of the entry under the cursor, NULL if it is the way up */
static char *selected(struct pane *p, char *path, size_t len)
{
	if (!p->num || !strcmp(p->ent[p->cur].name, ".."))
		return NULL;

	/* Better no path than one cut short, it may be another file */
	if (paste(path, len, p->cwd, p->ent[p->cur].name) >= (int)len)
		return NULL;

	return path;
}

/*
 * Print at most @width bytes of a string, padded to @width.  A file
 * can be named anything, also escape sequences that would have the
 * terminal do things, so control characters are shown as question
 * marks.  Use for everything that has a file name in it.
 */
static void put(const char *str, int width)
{
	int i;

	for (i = 0; str[i] && i < width; i++) {
		unsigned char c = str[i], next = str[i + 1];

		if (c == 0xc2 && next >= 0x80 && next <= 0x9f) {
			putchar('?');	/* C1 control character, in UTF-8 */
			str++;
		} else {
			/* Without UTF-8 the C1 control characters are one byte */
			putchar(c < ' ' || c == 127 || (box == ascii && c >= 0x80 && c <= 0x9f) ? '?' : c);
		}
	}

	printf("%*s", max(0, width - i), "");
}

static void color(int text, int background)
{
	textcolor(text);
	textbackground(background);
}

static void line(int len)
{
	while (len-- > 0)
		fputs(box[HL], stdout);
}

/* Top of a frame, with the end of the title in it if it is too long */
static void top(const char *title, int width, int text, int background, int focus)
{
	int len = max(0, min((int)strlen(title), width - 6));

	color(text, background);
	printf("%s%s ", box[TL], box[HL]);
	if (focus)
		color(BLACK, LIGHTGREY);
	put(&title[strlen(title) - len], len);
	color(text, background);
	putchar(' ');
	line(width - 6 - len);
	fputs(box[TR], stdout);
}

static void bottom(int width)
{
	fputs(box[BL], stdout);
	line(width - 2);
	fputs(box[BR], stdout);
}

/* A pane is a frame, with the directory in its top line */
static void draw_pane(struct pane *p, int x, int width, int focus)
{
	int name = width - 11;		/* Frame, name, line, and size */
	char size[16];

	/* Keep the cursor on an entry, and inside what is shown */
	p->cur = max(0, min(p->cur, p->num - 1));
	if (p->cur < p->top)
		p->top = p->cur;
	if (p->cur >= p->top + HEIGHT)
		p->top = p->cur - HEIGHT + 1;

	/* The end of a long path says more than its start */
	gotoxy(x, TOP);
	top(p->cwd, width, LIGHTGREY, BLUE, focus);

	for (int i = 0; i < HEIGHT; i++) {
		struct entry *e = &p->ent[p->top + i];

		gotoxy(x, TOP + 1 + i);
		color(LIGHTGREY, BLUE);
		fputs(box[VL], stdout);
		if (p->top + i >= p->num) {
			printf("%*s%s%8s%s", max(0, name), "", box[VL], "", box[VL]);
			continue;
		}

		if (S_ISDIR(e->st.st_mode))
			strlcpy(size, "<DIR>", sizeof(size));
		else if (S_ISLNK(e->st.st_mode))
			strlcpy(size, "<LINK>", sizeof(size));
		else if (!strcmp(e->name, ".."))
			strlcpy(size, "<UP>", sizeof(size));
		else
			memsz(e->st.st_size, size, sizeof(size));

		if (focus && p->top + i == p->cur)
			color(BLACK, CYAN);
		else if (S_ISDIR(e->st.st_mode))
			color(WHITE, BLUE);

		put(e->name, name);
		printf("%s%8.8s", box[VL], size);
		color(LIGHTGREY, BLUE);
		fputs(box[VL], stdout);
	}

	gotoxy(x, TOP + 1 + HEIGHT);
	bottom(width);
	textattr(RESETATTR);
}

static const char *menus[] = { "File", "Options" };

/* The menu bar, with the name of the open menu, if any, lit up */
static void draw_bar(int open)
{
	gotoxy(1, 1);
	for (int i = 0; i < (int)NELEMS(menus); i++) {
		color(BLACK, CYAN);
		putchar(' ');
		if (i == open)
			color(WHITE, BLACK);
		printf(" %s ", menus[i]);
	}
	color(BLACK, CYAN);
	clreol();
	textattr(RESETATTR);
}

/* Show a line of text from column @x to the end of the line, cursor in sight */
static void field(const char *buf, size_t pos, int x, int y)
{
	int width = max(1, cols - x);
	int skip = max(0, (int)pos - width + 1);

	gotoxy(x, y);
	printf("%.*s", width, &buf[skip]);
	clreol();
	gotoxy(x + (int)pos - skip, y);
}

static void draw(void)
{
	const char *keys[] = { "Help", "Menu", "View", "Edit", "Copy", "Move", "Mkdir", "Delete", "PullDn", "Quit" };
	struct pane *p = &panes[active];
	int width = cols / 2;
	char path[PATH_MAX];
	const char *dir;

	if (resized) {
		resized = 0;
		initscr(&rows, &cols);
		clrscr();
	}

	draw_bar(-1);
	draw_pane(&panes[0], 1, width, active == 0);
	draw_pane(&panes[1], width + 1, cols - width, active == 1);

	/* A message is shown until the next key, then it is the file again */
	gotoxy(1, STATUS);
	if (message[0]) {
		put(message, cols);
	} else if (selected(p, path, sizeof(path))) {
		struct stat *st = &p->ent[p->cur].st;
		char when[32];

		strftime(when, sizeof(when), "%F %R", localtime(&st->st_mtime));
		printf("%04o  %lld bytes  %s%s", st->st_mode & 07777, (long long)st->st_size, when,
		       S_ISDIR(st->st_mode) && fismnt(path) ? "  mount point" : "");
	}
	clreol();
	message[0] = 0;

	/* The function keys, each with its number in front */
	gotoxy(1, rows);
	width = cols / NELEMS(keys);
	for (size_t i = 0; i < NELEMS(keys); i++) {
		color(WHITE, BLACK);
		printf("%2zu", i + 1);
		color(BLACK, CYAN);
		printf("%-*.*s", width - 2, width - 2, keys[i]);
	}
	clreol();
	textattr(RESETATTR);

	/* The command line, where the cursor is, with the end of a long one */
	gotoxy(1, rows - 1);
	dir = basenm(p->cwd);
	width = min((int)strlen(dir), cols / 3);
	put(dir, width);
	fputs("> ", stdout);
	field(command, cursor, width + 3, rows - 1);
	showcursor();

	fflush(stdout);
}

static void help(void)
{
	const char *text[] = {
		"lc, a small file manager built on libite",
		"",
		"  Tab            Go to the other pane",
		"  Enter          Go into a directory, or view a file",
		"  F1   Help      This text",
		"  F2   Menu      What can be done with this kind of file",
		"  F3   View      Show the file with $PAGER, or less",
		"  F4   Edit      Edit the file with $EDITOR, or vi",
		"  F5   Copy      Copy the file or directory to the other pane",
		"  F6   Move      Move it to the other pane",
		"  F7   Mkdir     Create a directory",
		"  F8   Delete    Delete the file or directory, and all in it",
		"  F9   PullDn    The menus at the top, e.g., to show hidden files",
		"  F10  Quit",
		"  Ctrl-R         Read the directories again",
		"",
		"Type a command and press Enter to run it in the directory of the",
		"active pane, cd changes the directory.  Left, right, and the usual",
		"Ctrl-A, E, K, U edit it.  Ctrl-P and Ctrl-N go through the history.",
		"",
		"Escape and then a digit is the same as a function key, 0 for F10.",
		"Escape also cancels a copy, a menu, and a question.",
		"",
		"Press any key to go back",
	};

	hidecursor();
	color(LIGHTGREY, BLUE);
	clrscr();
	for (int i = 0; i < (int)NELEMS(text) && i < rows; i++) {
		gotoxy(3, 1 + i);
		printf("%.*s", max(0, cols - 3), text[i]);
	}
	textattr(RESETATTR);
	fflush(stdout);

	while (getkey() == K_INTR)
		;
	clrscr();
}

/*
 * A menu in a frame.  Returns the item chosen, -1 if the user gave up,
 * and -2 and -3 for left and right, to go to the menu next to this one.
 */
static int popup(int x, int y, const char *title, const char *item[], int num)
{
	int width = strlen(title) + 6;
	int cur = 0;

	for (int i = 0; i < num; i++)
		width = max(width, (int)strlen(item[i]) + 4);
	if (x < 1)
		x = (cols - width) / 2;		/* In the middle */
	x = max(1, min(x, cols - width + 1));

	hidecursor();
	while (1) {
		gotoxy(x, y);
		top(title, width, BLACK, CYAN, 0);
		for (int i = 0; i < num; i++) {
			gotoxy(x, y + 1 + i);
			fputs(box[VL], stdout);
			if (i == cur)
				color(WHITE, BLACK);
			printf(" %-*s ", width - 4, item[i]);
			color(BLACK, CYAN);
			fputs(box[VL], stdout);
		}
		gotoxy(x, y + 1 + num);
		bottom(width);
		textattr(RESETATTR);
		fflush(stdout);

		switch (getkey()) {
		case K_UP:
			cur = (cur + num - 1) % num;
			break;
		case K_DOWN:
			cur = (cur + 1) % num;
			break;
		case ENTER:
			return cur;
		case K_LEFT:
			return -2;
		case K_RIGHT:
			return -3;
		case K_ESC: case K_F9: case K_F10: case K_INTR: case EOF:
			return -1;
		}
	}
}

/* The menus at the top.  Returns the key that does what was chosen */
static int pulldown(void)
{
	const char *file[] = {
		"View       F3", "Edit       F4", "Copy       F5", "Move       F6",
		"Mkdir      F7", "Delete     F8", "Quit      F10",
	};
	int keys[] = { K_F3, K_F4, K_F5, K_F6, K_F7, K_F8, K_F10 };
	char show[32], sort[32];
	const char *options[] = { show, sort };
	int cur = 0, rc;

	snprintf(show, sizeof(show), "Hidden files: %s", hidden ? "shown" : "not shown");
	snprintf(sort, sizeof(sort), "Sort by: %s", orders[order]);

	while (1) {
		draw();
		draw_bar(cur);
		if (cur == 0)
			rc = popup(1, 2, menus[0], file, NELEMS(file));
		else
			rc = popup(strlen(menus[0]) + 4, 2, menus[1], options, NELEMS(options));

		if (rc == -1)
			return 0;
		if (rc < 0)
			cur = !cur;
		else if (cur == 0)
			return keys[rc];
		else
			return CMD_HIDDEN + rc;
	}
}

/* Full screen mode, and back to what the terminal was */
static void enter(void)
{
	ttraw();
	initscr(&rows, &cols);
	hidecursor();
	clrscr();
}

static void leave(void)
{
	clrscr();
	showcursor();
	fflush(stdout);
	ttcooked();
}

/* Ask a yes or no question on the status line */
static int confirm(const char *fmt, ...)
{
	char question[256];
	va_list ap;
	int key;

	va_start(ap, fmt);
	vsnprintf(question, sizeof(question), fmt, ap);
	va_end(ap);

	gotoxy(1, STATUS);
	put(question, min((int)strlen(question), cols - 8));
	printf(" (y/N)? ");
	clreol();
	fflush(stdout);

	do {
		key = getkey();
	} while (key == K_INTR);

	return key == 'y' || key == 'Y';
}

/*
 * A key for a line of text, with the cursor at @pos.  Returns non-zero
 * if the key was for the line.
 */
static int edit(char *buf, size_t len, size_t *pos, int key)
{
	size_t end = strlen(buf);

	switch (key) {
	case K_LEFT: case CTRL('b'):
		if (*pos > 0)
			(*pos)--;
		break;
	case K_RIGHT: case CTRL('f'):
		if (*pos < end)
			(*pos)++;
		break;
	case CTRL('a'):
		*pos = 0;
		break;
	case CTRL('e'):
		*pos = end;
		break;
	case 127: case '\b':
		if (*pos == 0)
			break;
		(*pos)--;
		/* fallthrough */
	case K_DEL: case CTRL('d'):
		if (*pos < end)
			memmove(&buf[*pos], &buf[*pos + 1], end - *pos);
		break;
	case CTRL('k'):
		buf[*pos] = 0;
		break;
	case CTRL('u'):
		buf[0] = 0;
		*pos   = 0;
		break;
	default:
		if (key < ' ' || key > 126)
			return 0;

		if (end + 1 < len) {
			memmove(&buf[*pos + 1], &buf[*pos], end - *pos + 1);
			buf[(*pos)++] = key;
		}
		break;
	}

	return 1;
}

/* Read a line on the status line, non-zero if the user gave up */
static int prompt(const char *question, char *buf, size_t len)
{
	size_t pos = 0;
	int key;

	buf[0] = 0;
	do {
		gotoxy(1, STATUS);
		printf("%s: ", question);
		field(buf, pos, strlen(question) + 3, STATUS);
		fflush(stdout);

		key = getkey();
	} while (key == K_INTR || edit(buf, len, &pos, key));

	return key != ENTER || !buf[0];
}

/* Remember a command, unless it is the one before it again */
static void remember(const char *cmd)
{
	int num = 0;

	while (num < (int)NELEMS(history) && history[num])
		num++;

	if (!num || strcmp(history[num - 1], cmd)) {
		if (num == NELEMS(history)) {
			free(history[0]);
			memmove(&history[0], &history[1], --num * sizeof(history[0]));
		}
		history[num++] = strdup(cmd);
		if (num < (int)NELEMS(history))
			history[num] = NULL;
	}
	recalled = num;
}

/* An older command on the command line, or a newer.  After the last, none */
static void recall(int step)
{
	int num = 0;

	while (num < (int)NELEMS(history) && history[num])
		num++;

	recalled = max(0, min(recalled + step, num));
	strlcpy(command, recalled < num ? history[recalled] : "", sizeof(command));
	cursor = strlen(command);
}

/* Run a program on a file, on a terminal in its normal mode */
static void run(const char *env, const char *fallback, char *path)
{
	char *cmd = getenv(env) ?: (char *)fallback;
	char *args[] = { cmd, path, NULL };

	if (!whichp(cmd)) {
		say("Cannot find %s, set $%s to a program", cmd, env);
		return;
	}

	leave();
	if (systemv(args))
		say("%s failed", cmd);
	enter();
}

/* Run a shell command in the directory of a pane, and let its output be read */
static void shell(struct pane *p, const char *cmd)
{
	int rc;

	leave();
	printf("$ %s\n", cmd);
	fflush(stdout);
	if (chdir(p->cwd))
		rc = -1;
	else
		rc = systemf("%s", cmd);

	ttraw();
	if (rc)
		printf("\r\nFailed, %s", rc > 0 ? "see above" : strerror(errno));
	printf("\r\nPress any key to continue");
	fflush(stdout);
	while (getkey() == K_INTR)
		;
	enter();
}

/* Enter on the command line */
static void execute(struct pane *p)
{
	char *cmd = strtrim(command);
	char path[PATH_MAX];

	if (cmd[0])
		remember(cmd);

	if (!strncmp(cmd, "cd", 2) && (!cmd[2] || cmd[2] == ' ')) {
		char *dir = strtrim(&cmd[2]);

		if (!dir[0])
			dir = getenv("HOME") ?: "/";

		if (chdir(p->cwd) || !realpath(dir, path) || !fisdir(path)) {
			say("Cannot go to %s", dir);
		} else {
			strlcpy(p->cwd, path, sizeof(p->cwd));
			p->cur = 0;
		}
	} else if (cmd[0]) {
		shell(p, cmd);
	}

	command[0] = 0;
	cursor = 0;
}

/*
 * What F2 offers.  The first field is a pattern for the file name, or a
 * slash for a directory.  The file is $f to the shell that runs the
 * command, which saves us from quoting its name.  With set -C the shell
 * refuses to write to a file that is already there.
 */
static const struct {
	const char *match, *label, *cmd;
} actions[] = {
	{ "*.tar*", "List the archive",     "tar tf \"$f\" | ${PAGER:-less}"   },
	{ "*.tar*", "Unpack it here",       "tar xf \"$f\""                    },
	{ "*.tgz",  "List the archive",     "tar tf \"$f\" | ${PAGER:-less}"   },
	{ "*.tgz",  "Unpack it here",       "tar xf \"$f\""                    },
	{ "*.zip",  "List the archive",     "unzip -l \"$f\" | ${PAGER:-less}" },
	{ "*.zip",  "Unpack it here",       "unzip \"$f\""                     },
	{ "*.gz",   "Uncompress",           "gunzip \"$f\""                    },
	{ "*.c",    "Compile",              "cc -W -Wall -o \"${f%.c}\" \"$f\"" },
	{ "*",      "Compress with gzip",   "gzip \"$f\""                      },
	{ "*",      "What kind of file",    "file \"$f\""                      },
	{ "*",      "Checksum",             "sha256sum \"$f\""                 },
	{ "/",      "Disk usage",           "du -sh \"$f\""                    },
	{ "/",      "Pack as tar.gz",       "set -C; tar cz \"$f\" >\"$f.tar.gz\"" },
};

/* Menu with what can be done to the file under the cursor */
static void usermenu(struct pane *p)
{
	const char *label[NELEMS(actions)], *cmd[NELEMS(actions)];
	char path[PATH_MAX];
	int isdir, num = 0, rc;

	if (!selected(p, path, sizeof(path)))
		return;

	isdir = S_ISDIR(p->ent[p->cur].st.st_mode);
	for (size_t i = 0; i < NELEMS(actions); i++) {
		const char *match = actions[i].match;

		if (isdir ? match[0] != '/' : match[0] == '/' || fnmatch(match, basenm(path), 0))
			continue;

		label[num] = actions[i].label;
		cmd[num++] = actions[i].cmd;
	}

	if (!num)
		return;

	rc = popup(0, TOP + 2, "User menu", label, num);
	if (rc < 0)
		return;

	/* With ./ in front no program takes the name for an option */
	paste(path, sizeof(path), ".", p->ent[p->cur].name);
	setenv("f", path, 1);
	shell(p, cmd[rc]);
}

/* Copy and move go to the other pane, which must be somewhere else */
static int same(struct pane *from, struct pane *to)
{
	if (strcmp(from->cwd, to->cwd))
		return 0;

	say("Both panes show the same directory, change one of them first");

	return 1;
}

/* Ask before replacing a file.  A symlink is removed, links are copied as links */
static int replace(const char *dst)
{
	struct stat st;

	if (lstat(dst, &st))
		return 1;
	if (S_ISDIR(st.st_mode)) {
		say("%s is a directory, and in the way", dst);
		return 0;
	}
	if (!confirm("Overwrite %s", dst))
		return 0;
	if (S_ISLNK(st.st_mode))
		unlink(dst);

	return 1;
}

/* Called by copyfilecb() for every block, escape cancels the copy */
static int copying(size_t done, size_t total, void *arg)
{
	struct pollfd pfd = { STDIN_FILENO, POLLIN, 0 };
	int percent = done * 99 / total;	/* At 100 progress() ends with a newline */
	int *last = arg;

	if (percent != *last) {
		*last = percent;
		gotoxy(1, STATUS);
		fflush(stdout);
		progress(percent, cols);
	}

	return poll(&pfd, 1, 0) > 0 && getkey() == K_ESC;
}

/* Copy a file, or a directory and all in it, to @dir.  Non-zero on error */
static int transfer(char *src, const char *dir, int isdir)
{
	char dst[PATH_MAX];
	int last = -1, opt;

	if (isdir) {
		/* The slash tells rsync() the destination is a directory */
		paste(dst, sizeof(dst), dir, "");
		opt = LITE_FOPT_KEEP_MTIME | LITE_FOPT_NOSUID | LITE_FOPT_RSYNC_LINKS | LITE_FOPT_RSYNC_DIRLINKS;

		return rsync(src, dst, opt, NULL);
	}
	paste(dst, sizeof(dst), dir, basenm(src));

	/*
	 * Not the set-user-ID bit, a copy made by root would be a gift.
	 * Not through a symlink either, should one show up after we asked.
	 */
	opt = LITE_FOPT_COPYFILE_SYM | LITE_FOPT_KEEP_MTIME | LITE_FOPT_NOSUID | LITE_FOPT_NOFOLLOW;
	if (copyfilecb(src, dst, 0, opt, copying, &last) < 0 || errno) {
		if (errno == ECANCELED) {
			(void)remove(dst);	/* Best effort, it is what is left of it */
			errno = ECANCELED;
		}
		return 1;
	}

	return 0;
}

static void copy(struct pane *from, struct pane *to)
{
	int isdir = from->num && S_ISDIR(from->ent[from->cur].st.st_mode);
	char src[PATH_MAX], dst[PATH_MAX];

	if (!selected(from, src, sizeof(src)) || same(from, to))
		return;
	paste(dst, sizeof(dst), to->cwd, basenm(src));

	if (isdir && below(to->cwd, src))
		say("Cannot copy a directory into itself");
	else if (!isdir && !replace(dst))
		return;
	else if (transfer(src, to->cwd, isdir))
		say("Failed copying %s: %s", basenm(src), strerror(errno));
}

/*
 * A rename when it can be, else a copy and then the original is deleted.
 * movefile() does that for a file.  This one shows the progress, and
 * takes a directory too.
 */
static void move(struct pane *from, struct pane *to)
{
	int isdir = from->num && S_ISDIR(from->ent[from->cur].st.st_mode);
	char src[PATH_MAX], dst[PATH_MAX];

	if (!selected(from, src, sizeof(src)) || same(from, to))
		return;
	paste(dst, sizeof(dst), to->cwd, basenm(src));

	if (below(to->cwd, src))
		say("Cannot move a directory into itself");
	else if (!replace(dst))
		return;
	else if (rename(src, dst) && (errno != EXDEV || transfer(src, to->cwd, isdir) || rmrf(src)))
		say("Failed moving %s: %s", basenm(src), strerror(errno));
}

static void newdir(struct pane *p)
{
	char name[NAME_MAX], path[PATH_MAX];

	if (prompt("New directory", name, sizeof(name)))
		return;

	paste(path, sizeof(path), p->cwd, name);
	if (mkpath(path, 0755))
		say("Failed creating %s: %s", name, strerror(errno));
	else
		load(p, basenm(path));
}

static void delete(struct pane *p)
{
	char path[PATH_MAX];
	int full;

	if (!selected(p, path, sizeof(path)))
		return;

	full = S_ISDIR(p->ent[p->cur].st.st_mode) && !is_dir_empty(path);
	if (!confirm("Delete %s%s", basenm(path), full ? " and everything in it" : ""))
		return;

	if (rmrf(path))
		say("Failed deleting %s: %s", basenm(path), strerror(errno));
}

/* Go into the directory under the cursor, or view the file */
static void open_entry(struct pane *p)
{
	char path[PATH_MAX], from[NAME_MAX + 1] = "";

	if (!p->num)
		return;

	if (!selected(p, path, sizeof(path))) {
		/* Up, with the cursor on where we came from */
		strlcpy(from, basenm(p->cwd), sizeof(from));
		p->cwd[max(1, dirlen(p->cwd))] = 0;
	} else if (fisdir(path)) {
		strlcpy(p->cwd, path, sizeof(p->cwd));
		p->cur = 0;
	} else {
		run("PAGER", "less", path);
		return;
	}

	load(p, from);
}

static void resize(int signo)
{
	(void)signo;
	resized = 1;	/* Also interrupts getkey(), so it is seen right away */
}

/* Escape and a digit is a function key, for terminals that keep those */
static int escape(void)
{
	int key;

	do {
		key = getkey();
	} while (key == K_INTR);

	if (key >= '1' && key <= '9')
		return K_F1 + key - '1';
	if (key == '0')
		return K_F10;
	if (key == 'p' || key == 'n')
		return CTRL(key);	/* Alt-P and Alt-N, as in mc */

	return 0;
}

int main(int argc, char *argv[])
{
	struct sigaction sa = { .sa_handler = resize };
	char path[PATH_MAX];

	for (int i = 0; i < 2; i++) {
		if (!realpath(i + 1 < argc ? argv[i + 1] : ".", panes[i].cwd) || !fisdir(panes[i].cwd)) {
			fprintf(stderr, "Usage: %s [DIR [DIR]]\n", basenm(argv[0]));
			return 1;
		}
		load(&panes[i], NULL);
	}

	if (ttraw()) {
		fprintf(stderr, "%s: needs a terminal\n", basenm(argv[0]));
		return 1;
	}
	setlocale(LC_CTYPE, "");
	if (!strcmp(nl_langinfo(CODESET), "UTF-8"))
		box = utf8;
	sigaction(SIGWINCH, &sa, NULL);
	atexit(leave);
	enter();

	while (1) {
		struct pane *p = &panes[active], *other = &panes[!active];
		int key;

		draw();
		key = getkey();
		if (key == K_ESC)
			key = escape();
		if (key == K_F9)
			key = pulldown();

		switch (key) {
		case K_UP:
			p->cur = max(p->cur - 1, 0);
			continue;
		case K_DOWN:
			p->cur = min(p->cur + 1, p->num - 1);
			continue;
		case K_PGUP:
			p->cur = max(p->cur - HEIGHT, 0);
			continue;
		case K_PGDN:
			p->cur = min(p->cur + HEIGHT, p->num - 1);
			continue;
		case K_HOME:
			p->cur = 0;
			continue;
		case K_END:
			p->cur = p->num - 1;
			continue;
		case '\t':
			active = !active;
			continue;
		case ENTER:
			if (!command[0]) {
				open_entry(p);
				continue;
			}
			execute(p);
			break;
		case K_F1:
			help();
			continue;
		case K_F2:
			usermenu(p);
			break;
		case K_F3:
			if (selected(p, path, sizeof(path)))
				run("PAGER", "less", path);
			continue;
		case K_F4:
			if (selected(p, path, sizeof(path)))
				run("EDITOR", "vi", path);
			break;
		case K_F5:
			copy(p, other);
			break;
		case K_F6:
			move(p, other);
			break;
		case K_F7:
			newdir(p);
			break;
		case K_F8:
			delete(p);
			break;
		case CMD_HIDDEN:
			hidden = !hidden;
			break;
		case CMD_SORT:
			order = (order + 1) % NELEMS(orders);
			break;
		case CTRL('p'):
			recall(-1);
			continue;
		case CTRL('n'):
			recall(1);
			continue;
		case CTRL('r'):
			break;
		case K_F10: case EOF:
			return 0;
		default:
			edit(command, sizeof(command), &cursor, key);
			continue;
		}

		/* Something may have changed on disk, in either directory */
		load(&panes[0], NULL);
		load(&panes[1], NULL);
	}
}

/**
 * Local Variables:
 *  indent-tabs-mode: t
 *  c-file-style: "linux"
 *  compile-command: "make lc && ./lc"
 * End:
 */

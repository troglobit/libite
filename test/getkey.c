/* Feed getkey() what terminals send, through a pipe */
#include <signal.h>
#include "check.h"

static void handler(int signo)
{
	(void)signo;
}

int main(void)
{
	struct { const char *seq; int key; const char *name; } tc[] = {
		{ "a",          'a',       "a plain key"                },
		{ "\001",       1,         "Ctrl-A"                     },
		{ "\033[A",     K_UP,      "arrow up"                   },
		{ "\033[B",     K_DOWN,    "arrow down"                 },
		{ "\033[C",     K_RIGHT,   "arrow right"                },
		{ "\033[D",     K_LEFT,    "arrow left"                 },
		{ "\033OA",     K_UP,      "arrow up, application mode" },
		{ "\033[1;5A",  K_UP,      "Ctrl with arrow up"         },
		{ "\033[H",     K_HOME,    "home"                       },
		{ "\033[1~",    K_HOME,    "home, VT220"                },
		{ "\033[7~",    K_HOME,    "home, rxvt"                 },
		{ "\033OF",     K_END,     "end, application mode"      },
		{ "\033[4~",    K_END,     "end, VT220"                 },
		{ "\033[2~",    K_INS,     "insert"                     },
		{ "\033[3~",    K_DEL,     "delete"                     },
		{ "\033[5~",    K_PGUP,    "page up"                    },
		{ "\033[6;2~",  K_PGDN,    "Shift with page down"       },
		{ "\033OP",     K_F1,      "F1"                         },
		{ "\033OS",     K_F4,      "F4"                         },
		{ "\033[11~",   K_F1,      "F1, rxvt"                   },
		{ "\033[[A",    K_F1,      "F1, Linux console"          },
		{ "\033[[E",    K_F5,      "F5, Linux console"          },
		{ "\033[15~",   K_F5,      "F5"                         },
		{ "\033[17~",   K_F6,      "F6"                         },
		{ "\033[21~",   K_F10,     "F10"                        },
		{ "\033[23~",   K_F11,     "F11"                        },
		{ "\033[24~",   K_F12,     "F12"                        },
		{ "\033[99~",   K_UNKNOWN, "an unknown sequence"        },
		{ "\033[Z",     K_UNKNOWN, "another unknown sequence"   },
		{ "\033[?25h",  K_UNKNOWN, "a private sequence"         },
		{ "\033[99999999999999999999~", K_UNKNOWN, "a very long number" },
		{ "\033",       K_ESC,     "the escape key"             },
	};
	struct sigaction sa = { .sa_handler = handler };
	int result = 0;
	int fd[2];

	if (pipe(fd))
		return test(1, "Creating pipe");
	dup2(fd[0], STDIN_FILENO);

	for (size_t i = 0; i < NELEMS(tc); i++) {
		if (write(fd[1], tc[i].seq, strlen(tc[i].seq)) < 0)
			return test(1, "Writing to pipe");
		result += test(getkey() != tc[i].key, "getkey() of %s", tc[i].name);
	}

	if (write(fd[1], "\033x", 2) < 0)
		return test(1, "Writing to pipe");
	result += test(getkey() != K_ESC || getkey() != 'x', "getkey() of Alt-x is escape, then x");

	if (write(fd[1], "\033[A\033[Bq", 7) < 0)
		return test(1, "Writing to pipe");
	result += test(getkey() != K_UP || getkey() != K_DOWN || getkey() != 'q', "getkey() of keys typed ahead");

	if (write(fd[1], "\303\245", 2) < 0)
		return test(1, "Writing to pipe");
	result += test(getkey() != 0303 || getkey() != 0245, "getkey() of UTF-8 is one byte a call");

	sigaction(SIGALRM, &sa, NULL);
	ualarm(100000, 0);
	result += test(getkey() != K_INTR, "getkey() returns K_INTR on a signal");

	close(fd[1]);
	result += test(getkey() != EOF, "getkey() returns EOF at end of file");

	errno = 0;
	result += test(!ttraw() || errno != ENOTTY, "ttraw() on a pipe fails with ENOTTY");
	result += test(ttcooked(), "ttcooked() when not raw is OK");

	return result;
}

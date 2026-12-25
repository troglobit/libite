#include "check.h"

#define FILE_NAME "data/fgetkey/os-release"

static int check(const char *what, const char *got, const char *exp)
{
	if (!exp)
		return test(got != NULL, "%s is not found", what);

	return test(!got || strcmp(got, exp), "%s is '%s'", what, exp);
}

static int unquoting(void)
{
	struct { const char *in, *exp; } tc[] = {
		{ "\"double\"",  "double"    },
		{ "'single'",    "single"    },
		{ "plain",       "plain"     },
		{ "\"mixed'",    "\"mixed'"  },
		{ "\"open",      "\"open"    },
		{ "\"",          "\""        },
		{ "\"\"",        ""          },
		{ "",            ""          },
	};
	int result = 0;

	for (size_t i = 0; i < NELEMS(tc); i++) {
		char buf[32];

		strlcpy(buf, tc[i].in, sizeof(buf));
		result += check(tc[i].in, unquote(buf), tc[i].exp);
	}
	result += test(unquote(NULL) != NULL, "unquote(NULL) is NULL");

	return result;
}

static int values(void)
{
	struct { const char *line, *key, *sep, *exp; } tc[] = {
		{ "key=value",        "key", "=",    "value"  },
		{ "key = value",      "key", "= \t", "value"  },
		{ "key=\"a b\"  ",    "key", "=",    "a b"    },
		{ "key='a b'",        "key", "=",    "a b"    },
		{ "key=",             "key", "=",    ""       },
		{ "keys=value",       "key", "=",    NULL     },
		{ "other=value",      "key", "=",    NULL     },
		{ "key",              "key", "=",    NULL     },
	};
	int result = 0;

	for (size_t i = 0; i < NELEMS(tc); i++) {
		char *val = fgetval(tc[i].line, tc[i].key, tc[i].sep);

		result += check(tc[i].line, val, tc[i].exp);
		free(val);
	}

	return result;
}

static int keys(void)
{
	struct { const char *key, *exp; } tc[] = {
		{ "NAME",        "Frog Linux"                },
		{ "VERSION_ID",  "26.12"                     },
		{ "ID",          "frog"                      },
		{ "ID_LIKE",     "debian ubuntu"             },
		{ "PRETTY_NAME", "Frog Linux 26.12 (Ribbit)" },
		{ "HOME_URL",    "https://example.com/?a=b"  },
		{ "EMPTY",       ""                          },
		{ "LONE",        "\"unterminated"            },
		{ "MISSING",     NULL                        },
	};
	int result = 0;

	for (size_t i = 0; i < NELEMS(tc); i++)
		result += check(tc[i].key, fgetkey(FILE_NAME, tc[i].key), tc[i].exp);

	result += check("no such file", fgetkey("/nonexistent", "ID"), NULL);

	return result;
}

int main(void)
{
	return unquoting() + values() + keys();
}

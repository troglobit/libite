#include "check.h"

int main(void)
{
	struct { const char *arg; int def, exp; } tc[] = {
		{ "true",  0, 1 }, { "on",   0, 1 }, { "1",  0, 1 },
		{ "false", 1, 0 }, { "off",  1, 0 }, { "0",  1, 0 },
		{ "yes",   0, 0 }, { "yes",  1, 1 }, { "",   1, 1 },
		{ "True",  0, 0 }, { "truer", 0, 0 }, { "tru", 1, 1 },
		{ NULL,    0, 0 }, { NULL,   1, 1 }, { "2", -1, -1 },
	};
	int result = 0;

	for (size_t i = 0; i < NELEMS(tc); i++)
		result += test(istrue(tc[i].arg, tc[i].def) != tc[i].exp, "istrue(%s, %d) is %d",
			       tc[i].arg ?: "NULL", tc[i].def, tc[i].exp);

	return result;
}

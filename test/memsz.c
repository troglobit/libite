#include "check.h"

int main(void)
{
	struct { uint64_t sz; const char *exp; } fmt[] = {
		{ 0,                      "0.0k"       },
		{ 500,                    "0.4k"       },
		{ 1024,                   "1.0k"       },
		{ 1536,                   "1.5k"       },
		{ 1024 * 1024 - 1,        "1023.9k"    },
		{ 1024 * 1024,            "1.0M"       },
		{ 2047ULL << 20,          "1.9G"       },
		{ 5ULL << 30,             "5.0G"       },
		{ 3ULL << 40,             "3.0T"       },
		{ UINT64_MAX,             "16777215.9T" },
	};
	struct { const char *arg; long long exp; int err; } parse[] = {
		{ "0",        0,                   0      },
		{ "4096",     4096,                0      },
		{ "5k",       5000,                0      },
		{ "10M",      10000000,            0      },
		{ "1G",       1000000000,          0      },
		{ "3G",       3000000000LL,        0      },
		{ "2T",       2000000000000LL,     0      },
		{ "1Ki",      1024,                0      },
		{ "10Mi",     10485760,            0      },
		{ "1Gi",      1073741824,          0      },
		{ "1Ti",      1099511627776LL,     0      },
		{ "",         -1,                  EINVAL },
		{ "M",        -1,                  EINVAL },
		{ "-1",       -1,                  EINVAL },
		{ " 1",       -1,                  EINVAL },
		{ "1K",       1000,                0      },
		{ "1ki",      1024,                0      },
		{ "1m",       -1,                  EINVAL },
		{ "1 M",      -1,                  EINVAL },
		{ "1MB",      -1,                  EINVAL },
		{ "1Mib",     -1,                  EINVAL },
		{ "1.5G",     -1,                  EINVAL },
		{ "99999999999999999999", -1,      ERANGE },
		{ "9223372036854775807k", -1,      ERANGE },
		{ "9999999Ti", -1,                 ERANGE },
		{ NULL,       -1,                  EINVAL },
	};
	const char arg[] = "10M";
	char buf[16], tiny[4];
	int result = 0;

	for (size_t i = 0; i < NELEMS(fmt); i++) {
		char *str = memsz(fmt[i].sz, buf, sizeof(buf));

		result += test(str != buf || strcmp(buf, fmt[i].exp), "memsz(%llu) is %s",
			       (unsigned long long)fmt[i].sz, fmt[i].exp);
	}
	memsz(1536, tiny, sizeof(tiny));
	result += test(strcmp(tiny, "1.5"), "memsz() to a small buffer is cut off");

	for (size_t i = 0; i < NELEMS(parse); i++) {
		long long val;

		errno = 0;
		val = strtobytes(parse[i].arg);
		result += test(val != parse[i].exp || errno != parse[i].err, "strtobytes(%s) is %lld",
			       parse[i].arg ?: "NULL", parse[i].exp);
	}
	errno = ENOENT;
	result += test(strtobytes(arg) != 10000000 || strcmp(arg, "10M"), "strtobytes() leaves its argument alone");
	result += test(errno != ENOENT, "strtobytes() leaves errno alone on success");

	return result;
}

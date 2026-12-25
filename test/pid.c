#include <sys/prctl.h>
#include "check.h"

#define NOPID 0x7ffffffe	/* Above any pid_max the kernel allows */

int main(void)
{
	char self[16] = "", name[16], tiny[4];
	int result = 0;
	char *nm;

	if (!fexist("/proc/self/comm"))
		return 77;	/* Skip, no /proc */

	prctl(PR_GET_NAME, self);

	result += test(!pid_alive(getpid()), "pid_alive() of ourselves");
	result += test(pid_alive(NOPID), "pid_alive() of a PID that cannot exist");

	nm = pid_getnm(getpid(), name, sizeof(name));
	result += test(nm != name || strcmp(name, self), "pid_getnm() of ourselves is %s", self);

	nm = pid_getnm(getpid(), NULL, 0);
	result += test(!nm || strcmp(nm, self), "pid_getnm() to the static buffer");

	nm = pid_getnm(getpid(), tiny, sizeof(tiny));
	result += test(nm != tiny || strlen(tiny) != 3 || strncmp(tiny, self, 3), "pid_getnm() to a small buffer");

	nm = pid_getnm(NOPID, name, sizeof(name));
	result += test(nm != NULL, "pid_getnm() of a PID that cannot exist is NULL");

	return result;
}

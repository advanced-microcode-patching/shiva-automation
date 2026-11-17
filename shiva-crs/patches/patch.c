#include <stdio.h>

int foo(char *str)
{
	char buf[32];

	strncpy(buf, str, sizeof(buf));
	buf[sizeof(buf) - 1] = '\0';
}


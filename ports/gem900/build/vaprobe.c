/*
 * vaprobe.c - checks the K&R variable-argument walk the C900 Desktop
 * uses (desktop/d9desk.h): the address of the last named argument, then
 * an int as 2 bytes, a long and a pointer as 4. Prints VAPROBE PASS or
 * VAPROBE FAIL with what it read. Part of the GEM port to the C900.
 */
#include <stdio.h>

typedef char *va_list;
#define va_start(ap, last)	((ap) = (char *)&(last) + sizeof(last))
#define va_arg(ap, t)		(*(t *)(((ap) += sizeof(t)) - sizeof(t)))

int walk(fmt)
char *fmt;
{
	va_list ap;
	int a, c;
	long b;
	char *s;

	va_start(ap, fmt);
	a = va_arg(ap, int);
	b = va_arg(ap, long);
	s = va_arg(ap, char *);
	c = va_arg(ap, int);
	printf("vaprobe %s: %d %ld %s %d\n", fmt, a, b, s, c);
	return a == 1234 && b == 567890L && s[0] == 'o' && s[1] == 'k' && c == -5;
}

main()
{
	setbuf(stdout, (char *)0);
	if (walk("walk", 1234, 567890L, "ok", -5))
		printf("VAPROBE PASS\n");
	else
		printf("VAPROBE FAIL\n");
	return 0;
}

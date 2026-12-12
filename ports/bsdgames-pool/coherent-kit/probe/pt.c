/* K&R argument pass-through (how printw/err forward to sprintf) */
#include <stdio.h>
pass(fmt, a, b, c, d, e, f, g, h)
	char *fmt;
	int a, b, c, d, e, f, g, h;
{
	char buf[200];

	sprintf(buf, fmt, a, b, c, d, e, f, g, h);
	printf("pass: %s\n", buf);
}
main()
{
	pass("i=%d l=%ld s=%s c=%c i2=%d", 7, 123456L, "str", 'z', -5);
	pass("l=%ld i=%d l=%ld", 70000L, 3, 80000L);
	pass("s=%s s=%s i=%d", "one", "two", 42);
	return 0;
}

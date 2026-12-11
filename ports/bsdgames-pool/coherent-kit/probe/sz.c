/* is sizeof an int or a long when passed to a K&R function? */
#include <stdio.h>
sz(a, b)
	int a, b;
{
	printf("sz: a=%d b=%d (want a=4 b=99 if sizeof is int)\n", a, b);
}
main()
{
	long l;
	sz(sizeof(l), 99);
	sz(sizeof l, 99);
	return 0;
}

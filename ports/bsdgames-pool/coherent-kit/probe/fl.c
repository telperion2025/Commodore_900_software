/* floating point: arithmetic alone, then printf */
#include <stdio.h>
main(argc, argv)
	int argc;
	char **argv;
{
	double d;
	int i;

	d = 3.25;
	d = d * 2.0 + 1.0;
	i = d;
	printf("fl: int of 3.25*2+1 = %d\n", i);
	fflush(stdout);
	if (argc > 1)
		printf("fl: %%f = %f\n", d);
	return 0;
}

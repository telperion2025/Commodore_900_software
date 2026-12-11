/* floating point printf */
#include <stdio.h>
main()
{
	double d;

	d = 3.25;
	printf("float: %f\n", d);
	printf("float e: %e g: %g\n", 1234.5, 0.001);
	return 0;
}

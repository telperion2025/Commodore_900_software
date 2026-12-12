/* round 6: how much static data a program may have */
#include <stdio.h>
char big1[30000];
char big2[30000];
#ifdef HUGE
char big3[30000];
#endif
main()
{
	big1[29999] = 1;
	big2[29999] = 2;
#ifdef HUGE
	big3[29999] = 3;
	printf("big: 90000 bytes ok %d\n", big1[29999] + big2[29999] + big3[29999]);
#else
	printf("big: 60000 bytes ok %d\n", big1[29999] + big2[29999]);
#endif
	exit(0);
}

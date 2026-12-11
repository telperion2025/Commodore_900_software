/* screen-level escapes: ANSI clear, VT52 clear, insert/delete line */
#include <stdio.h>
main()
{
	int i;

	printf("\033[H\033[2J");
	for (i = 1; i < 20; i++)
		printf("\033[%d;0Hfill-row-%d-abcdefghij", i, i);
	printf("\033[5;5H\033[J");		/* ANSI erase to end of screen */
	printf("\033[3;0H\033[M");		/* delete line */
	printf("\033[2;0H\033[L");		/* insert line */
	printf("\033[22;0HVT2DONE");
	fflush(stdout);
	sleep(2);
	return 0;
}

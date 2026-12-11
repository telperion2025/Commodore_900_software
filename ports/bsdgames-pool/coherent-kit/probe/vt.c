/* VT100 escape probe: draw on the console; the factory dumps the screen */
#include <stdio.h>
main()
{
	printf("\033[H\033[2J");
	printf("\033[3;10HCUP-3-10");
	printf("\033[5;1Hline5-keep-this-part-XXXXXXXX\033[5;20H\033[K");
	printf("\033[7;5H\033[7mREVERSE\033[0m normal");
	printf("\033[9;1HABCDEFGH\033[9;3H\033[1P");
	printf("\033[11;1Hcursor-up-test\033[A\033[AUP2");
	printf("\033[13;1Hclear-below\033[J");
	printf("\033[20;1HVTDONE\n");
	fflush(stdout);
	sleep(1);
	return 0;
}

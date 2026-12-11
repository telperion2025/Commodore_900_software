/*
 * Console escape matrix. Row 0 is left alone. Each test row r gets the
 * label "tNN" at column 0 and "ABCDEFGH" at column 10 (cursor addressing
 * ESC [ r ; c H, which round 2 showed works), then the cursor goes to
 * column 12 and the sequence under test is sent, then "*".
 * Coordinates are printed both ways to pin 0- versus 1-based.
 */
#include <stdio.h>

char *seqs[] = {
	"",		/* t01 baseline */
	"\033[K",	/* t02 ANSI erase to end of line */
	"\033[0K",	/* t03 */
	"\033[P",	/* t04 delete char */
	"\033[@",	/* t05 insert char */
	"\033[C",	/* t06 cursor right */
	"\033[D",	/* t07 cursor left */
	"\033[7m",	/* t08 reverse on (then * then off) */
	"\033[1m",	/* t09 bold */
	"\033[4m",	/* t10 underline */
	"\033K",	/* t11 VT52 erase to end of line */
	"\033D",	/* t12 VT52 cursor left */
	"\033C",	/* t13 VT52 cursor right */
	"\b",		/* t14 backspace */
	"\033p",	/* t15 VT52 reverse */
	"\033[2C",	/* t16 cursor right 2 */
	"\033[m",	/* t17 attributes off */
	"\033[10m",	/* t18 */
	"\033[11m",	/* t19 */
	(char *)0
};

pos(r, c)
	int r, c;
{
	printf("\033[%d;%dH", r, c);
}

main()
{
	int i;

	printf("\014");			/* form feed: does it clear? */
	printf("\033[H");		/* home */
	printf("HOME");
	for (i = 0; seqs[i] != (char *)0; i++) {
		pos(i + 2, 0);
		printf("t%02d", i + 1);
		pos(i + 2, 10);
		printf("ABCDEFGH");
		pos(i + 2, 12);
		printf("%s*", seqs[i]);
		printf("\033[0m\033q");
	}
	pos(22, 0);
	printf("1;1:");
	pos(1, 1);
	printf("Q");
	pos(22, 10);
	printf("\033[A\033[AUP2");
	pos(23, 0);
	printf("VTDONE");
	fflush(stdout);
	sleep(2);
	return 0;
}

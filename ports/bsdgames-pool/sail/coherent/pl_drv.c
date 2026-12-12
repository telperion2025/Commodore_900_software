/*
 * Coherent port: sail and its driver were one program, 71K of text, and
 * Coherent runs no program over 64K. The driver is now saildriver (the
 * dr_*.c files); the player's forked child runs it in place of calling
 * dr_main(). main() in saildriver takes the game number as its argument,
 * as the BSD driver did when it was a program of its own.
 */
#include "externs.h"
#include "pathnames.h"

int
dr_main()
{
	char gamebuf[8];

	sprintf(gamebuf, "%d", game);
	execl(_PATH_DRIVER, "saildriver", gamebuf, (char *)0);
	perror(_PATH_DRIVER);
	exit(1);
	return (1);
}

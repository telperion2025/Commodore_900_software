/*
 * Coherent port: saildriver holds only the driver (see pl_drv.c). The
 * player and the log lister are in sail.
 */
#include "externs.h"

int
pl_main()
{
	fprintf(stderr, "saildriver: run sail to play\n");
	exit(1);
	return (1);
}

int
lo_main()
{
	fprintf(stderr, "saildriver: run sail -s for the log\n");
	exit(1);
	return (1);
}

/*
 * sync.c shows the player the signals other ships make; the driver has
 * no screen (done_curses is never set in it, and pl_7.c's Signal()
 * returned at once there).
 */
void
Signal(fmt, ship, va1, va2, va3, va4, va5, va6, va7, va8)
	const char *fmt;
	struct ship *ship;
	int va1, va2, va3, va4, va5, va6, va7, va8;
{
}

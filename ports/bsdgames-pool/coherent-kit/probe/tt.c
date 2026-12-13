/* tty ioctl on stdin */
#include <stdio.h>
#include <sgtty.h>
main()
{
	struct sgttyb t;
	int r;

	r = ioctl(0, TIOCGETP, (char *)&t);
	printf("tt: TIOCGETP=%d flags=%o erase=%o kill=%o\n", r, t.sg_flags,
	    t.sg_erase & 0377, t.sg_kill & 0377);
	return 0;
}

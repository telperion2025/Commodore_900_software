/*
 * plat.c - C900 platform layer.
 *
 * The machine build writes the hi-res bitmap directly: Coherent maps
 * it into every process as segments 0x3A (rows 0-511) and 0x3B (rows
 * 512-799), 128 bytes a row (see BMS in /usr/include/machine.h).
 * blit.s copies the view's rows out of fb.  The host build (-DNOASM)
 * keeps the old /dev/mem path, pointed at a plain file.
 */
#include "ray.h"

#ifdef NOASM
#define FB_BASE 0x3E0000L

int open();
int write();
long lseek();

int memfd = -1;

int plopen()
{
	memfd = open(MEMDEV, 2);
	return memfd;
}

/* clear the whole screen to black, 1 KB at a time */
plclear()
{
	static char z[1024];
	int i;

	lseek(memfd, FB_BASE, 0);
	for (i = 0; i < 100; i++)
		write(memfd, z, 1024);
}

/* copy fb to the screen */
plblit()
{
	lseek(memfd, FB_BASE + (long)SCR_Y * FBP, 0);
	write(memfd, fb, VH * FBP);
}

plblitw()
{
	plblit();
}

/* n bytes to screen row y from byte column x */
plrow(y, x, s, n)
int y, x, n;
char *s;
{
	lseek(memfd, FB_BASE + (long)y * FBP + x, 0);
	write(memfd, s, n);
}

#else

unsigned char *scrp;	/* the view's first byte on screen (blit.s) */

int plopen()
{
	scrp = (unsigned char *)0x3A000000L + SCR_Y * FBP + SCR_X;
	return 0;
}

/* screen row y (below 512), byte x */
static unsigned char *scr(y, x)
int y, x;
{
	return (unsigned char *)0x3A000000L + y * FBP + x;
}

/* clear the whole screen to black */
plclear()
{
	register int *p;
	register int n;

	p = (int *)0x3A000000L;
	for (n = 16384; n > 0; n--)	/* rows 0-255: 32768 words won't fit an int */
		*p++ = 0;
	for (n = 16384; n > 0; n--)	/* rows 256-511 */
		*p++ = 0;
	p = (int *)0x3B000000L;
	for (n = 18432; n > 0; n--)	/* rows 512-799 */
		*p++ = 0;
}

/* copy the view to the screen */
plblit()
{
	blitview();		/* blit.s */
}

/* copy whole rows (text cards) */
plblitw()
{
	blitfull();
}

/* n bytes to screen row y from byte column x */
plrow(y, x, s, n)
int y, x, n;
register char *s;
{
	register unsigned char *d;

	d = scr(y, x);
	while (n-- > 0)
		*d++ = *s++;
}
#endif

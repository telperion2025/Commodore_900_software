/*
 * plat.c - C900 platform layer: the view goes to the hi-res bitmap
 * through /dev/mem (physical 0x3E0000, 1024x800, 128 bytes a row).
 * fb holds whole screen rows, so a frame is one seek and one write:
 * the kernel copy is cheap, the per-call overhead is not.
 */
#include "ray.h"

#define FB_BASE 0x3E0000L

int open();
int write();
long lseek();

int memfd = -1;

int plopen()
{
	memfd = open("/dev/mem", 2);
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

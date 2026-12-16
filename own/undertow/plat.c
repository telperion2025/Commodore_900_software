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
	int y;

	if (FBP == SCRP) {
		lseek(memfd, FB_BASE + (long)SCR_Y * SCRP, 0);
		write(memfd, fb, VH * FBP);
	} else
		for (y = 0; y < VH; y++)
			plrow(SCR_Y + y, SCR_X, &fb[y][FBX], VWB);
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
	lseek(memfd, FB_BASE + (long)y * SCRP + x, 0);
	write(memfd, s, n);
}

#else

unsigned char *scrp;	/* the view's first byte on screen (blit.s) */

#ifdef BOOT
/*
 * The boot-disk build has no kernel: boot.s maps the bitmap at segment
 * 0x3A as Coherent does, and the keyboard and the clock come straight
 * from CIO1 (Z8036; register r is at port 2r+1, C900P.Cio).  Counter 3
 * runs continuously; nobody takes its interrupt, so pltick() polls its
 * IP bit, often enough (between the frame's stages) not to miss one.
 * Time constant 64000: twice Coherent's 100 Hz setting as the emulator
 * models it (period Tc/2 steps at 1.6M steps a second), so about 20 ms
 * [TBD: the counter's input clock on real hardware].
 */
#define MCCR	0x03		/* master configuration */
#define CSC3	0x19		/* counter 3 command/status */
#define TC3H	0x35		/* counter 3 time constant */
#define TC3L	0x37
#define MODE3	0x3D		/* counter 3 mode */
#define KCS	0x11		/* port A (keyboard) command/status */
#define KDATA	0x1B		/* port A data: the scan code */
#define KAUX	0x1F		/* port C: bit 2 set for a key release */
#define MSTICK	20

static long ticks;

/* scan codes (IBM set 1, as the C900 keyboard sends) to the game's keys */
static char keymap[128] = {
	-1, -1, '1', '2', -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	'q', 'w', 'e', -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 'a', 's',
	'd', -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 'z', -1, -1, -1,
	-1, -1, -1, ',', '.', -1, -1, -1, -1, ' ', -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, 'w', -1, -1, 'a', -1, 'd', -1, -1,
	's', -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};

int plopen()
{
	scrp = (unsigned char *)0x3A000000L + SCR_Y * SCRP + SCR_X;
	outb(MCCR, inb(MCCR) | 0x10);	/* enable counter 3 */
	outb(MODE3, 0x80);		/* continuous */
	outb(TC3H, 0xFA);		/* 64000 */
	outb(TC3L, 0x00);
	outb(CSC3, 0x06);		/* gate and trigger: go */
	return 0;
}

pltick()
{
	if (inb(CSC3) & 0x20) {
		outb(CSC3, 0xA4);	/* clear IP, keep the gate */
		ticks++;
	}
}

long plms()
{
	pltick();
	return ticks * MSTICK;
}

/* the next key pressed, or -1 */
int plkey()
{
	register int c, rel;

	pltick();
	if (!(inb(KCS) & 0x20))
		return -1;
	rel = inb(KAUX) & 0x04;
	c = inb(KDATA);
	if (rel || (c & 0x80))
		return -1;
	return keymap[c & 0x7F];
}
#else
int plopen()
{
	scrp = (unsigned char *)0x3A000000L + SCR_Y * SCRP + SCR_X;
	return 0;
}
#endif

/* screen row y (below 512), byte x */
static unsigned char *scr(y, x)
int y, x;
{
	return (unsigned char *)0x3A000000L + y * SCRP + x;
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

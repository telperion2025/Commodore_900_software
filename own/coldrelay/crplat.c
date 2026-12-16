/*
 * crplat.c - Cold Relay platform layer for Coherent 0.7.3 on the C900.
 *
 * Screen: the hi-res bitmap is 1024x800, 1 bit per pixel, 128 bytes
 * per scanline, MSB leftmost, 1 = lit, at physical 0x3E0000. Coherent
 * maps it into every process as segments 0x3A (rows 0-511) and 0x3B
 * (rows 512-799), so the dither writes straight into it (plmode bit
 * 2, the default; found by the Farhaul port). The older path, a band
 * buffer written through /dev/mem (lseek + write), stays for the
 * benchmarks and for plput.
 *
 * plput(buf, y, n) is the shared entry for any game that renders
 * packed 1-bit rows itself: n full-width rows starting at scanline y.
 *
 * Keyboard: the console in RAW mode without echo; one byte per read.
 */

#include "cr.h"

#ifdef HOST
/* host preview build: the "frame buffer" is a plain file, fb.bin */
#define FB_BASE 0L
#define MEMDEV  "fb.bin"
#include <sys/ioctl.h>
#else
#include <sgtty.h>
#define FB_BASE 0x3E0000L
#define MEMDEV  "/dev/mem"
#endif
#define BAND    16              /* output rows per write (and the status strip's buffer) */

int open();
int read();
int write();
int close();
long lseek();
#ifndef HOST
int ioctl();
#endif
void dline();
void dframe();
void dframh();
int dhend;                      /* dframh_'s row end (crblit.s) */
void exit();

static int memfd = -1;
/* bit 0: dither, bit 1: band write through /dev/mem, bit 2: dither
   straight into the mapped bitmap (the game's mode) */
int plmode = 5;
#ifdef HOST
static int hostfb[800 * FB_PITCH / 2];  /* the bitmap, flushed to fb.bin */
static char *fbp = (char *)hostfb;
static void
hflush(y0, n)
int y0, n;
{
	lseek(memfd, (long)y0 * FB_PITCH, 0);
	write(memfd, fbp + y0 * FB_PITCH, n * FB_PITCH);
}
#else
static char *fbp = (char *)0x3A000000L;  /* rows 0-511 (the view's) */
#endif
static int rawon;
#ifndef HOST
static struct sgttyb sgsave;
#endif

/* 4x4 ordered dither: comb[r][k] is output byte row r of the logical
   pixel pair (a, b), a in the high nibble, where k is the pair read
   as one 16-bit word straight out of the shade buffer (a * 256 + b on
   the big-endian Z8000; the table is built through the same read, so
   the host preview gets its own byte order right) */
#define NCOMB   (16 * 256 + 17)
/* the four row tables share one array: a pair's low byte is 0..16, so
   table r at offset 17 * r fills bytes 17r..17r+16 of every 256 and
   none overlaps (crblit.s indexes comb_ + 17 * r) */
#ifdef CRHD
/* HD: comb_ + 17 * r for r 0-3 is the high nibble of output row r
   for a pair of the narrow (2-pixel) cells, r 4-7 the low nibble:
   an output byte is four columns, two table reads ORed (dframh_) */
char comb[NCOMB + 7 * 17];
#else
char comb[NCOMB + 3 * 17];
#endif
#define COMB(r) (comb + 17 * (r))
static int bandw[BAND * FB_PITCH / 2];   /* word aligned for dline */
#define BANDP(y) ((char *)bandw + (y) * FB_PITCH)

static int bayer[4][4] = {
	{ 0,  8,  2, 10},
	{12,  4, 14,  6},
	{ 3, 11,  1,  9},
	{15,  7, 13,  5}
};

static int
nib(s, r)
int s, r;
{
	int c, v;

	v = 0;
	for (c = 0; c < 4; c++) {
		v <<= 1;
		if (bayer[r][c] < s)
			v |= 1;
	}
	return v;
}

void
plinit(raw)
int raw;
{
	int r, a, b;
#ifdef CRHD
	int k;
#endif
	short pair;
#ifndef HOST
	struct sgttyb sg;
#endif

	for (r = 0; r < 4; r++)
		for (a = 0; a < NSHADE; a++)
			for (b = 0; b < NSHADE; b++) {
				((char *)&pair)[0] = a;
				((char *)&pair)[1] = b;
#ifdef CRHD
				k = (nib(a, r) & 0xC) | (nib(b, r) & 3);
				COMB(r)[pair] = k << 4;
				COMB(r + 4)[pair] = k;
#else
				COMB(r)[pair] = (nib(a, r) << 4) | nib(b, r);
#endif
			}
	memfd = open(MEMDEV, 2);
	if (memfd < 0) {
		write(1, "coldrelay: cannot open /dev/mem\n", 32);
		exit(1);
	}
#ifndef HOST
	if (raw) {
		gtty(0, &sgsave);
		gtty(0, &sg);
		sg.sg_flags |= RAW;
		sg.sg_flags &= ~ECHO;
		stty(0, &sg);
		rawon = 1;
	}
#endif
}

void
pldone()
{
#ifndef HOST
	if (rawon)
		stty(0, &sgsave);
#endif
	rawon = 0;
}

void
plput(buf, y, n)
char *buf;
int y, n;
{
	lseek(memfd, FB_BASE + (long)y * FB_PITCH, 0);
	write(memfd, buf, n * FB_PITCH);
#ifdef HOST
	{       /* keep the host's mapped-bitmap stand-in in step */
		int i;

		for (i = 0; i < n * FB_PITCH; i++)
			fbp[y * FB_PITCH + i] = buf[i];
	}
#endif
}

/* shade buffer -> dither -> screen, BAND output rows per write */
void
plblit()
{
	register char *s;
	register char *o;
	register int i, k;
	char *c0, *c1, *c2, *c3;
	int ly, oy, ox, top;
	short pair;

	ox = (1024 - vw * CELLW) / 16;          /* view's left byte */
	top = OUT_CY - vh * CELL / 2;           /* view's top row */
#ifdef CRHD
	/* four narrow columns to an output byte; the benchmarks' band
	   write (plmode bit 1) stays a write of the same size */
	if (plmode & 1) {
#ifdef HOST
		for (ly = 0; ly < vh; ly++) {
			o = fbp + (unsigned)(top + ly * 4) * FB_PITCH + ox;
			for (i = 0; i < vw / 4; i++) {
				s = scr + COL(i * 4) + ly;
				((char *)&pair)[0] = s[0];
				((char *)&pair)[1] = s[VH];
				k = pair;
				((char *)&pair)[0] = s[2 * VH];
				((char *)&pair)[1] = s[3 * VH];
				for (oy = 0; oy < 4; oy++)
					o[oy * FB_PITCH] = COMB(oy)[k] |
					    COMB(oy + 4)[pair];
				o++;
			}
		}
#else
		dframh(scr, fbp + (unsigned)top * FB_PITCH + ox, vw / 8, vh);
#endif
	}
	if (plmode & 2)
		for (oy = 0; oy < vh * 4; oy += BAND)
			plput(BANDP(0), top + oy, BAND);
#ifdef HOST
	if (plmode & 4)
		hflush(top, vh * 4);
#endif
	return;
#endif
	c0 = COMB(0);
	c1 = COMB(1);
	c2 = COMB(2);
	c3 = COMB(3);
#ifndef HOST
	if (plmode == 5) {              /* the game's mode: one call */
		dframe(scr, fbp + (unsigned)top * FB_PITCH + ox, vw / 4, vh);
		return;
	}
#endif
	oy = 0;
	for (ly = 0; ly < vh; ly++) {
		s = scr + ly;
		if (plmode & 4)
			o = fbp + (unsigned)(top + ly * 4) * FB_PITCH + ox;
		else
			o = BANDP(oy) + ox;
		if (plmode & 1) {
#ifdef HOST
			for (i = 0; i < vw / 2; i++) {
				((char *)&pair)[0] = s[0];
				((char *)&pair)[1] = s[VH];
				k = pair;
				s += 2 * VH;
				o[0] = c0[k];
				o[FB_PITCH] = c1[k];
				o[2 * FB_PITCH] = c2[k];
				o[3 * FB_PITCH] = c3[k];
				o++;
			}
#else
			dline(s, o, vw / 4);
#endif
		}
		if (plmode & 4)
			continue;
		oy += 4;
		if (oy == BAND) {
			if (plmode & 2)
				plput(BANDP(0), top + ly * 4 + 4 - BAND, BAND);
			oy = 0;
		}
	}
	if (oy > 0 && (plmode & 2))
		plput(BANDP(0), top + vh * 4 - oy, oy);
#ifdef HOST
	if (plmode & 4)
		hflush(top, vh * 4);
#endif
}

/* clear the whole screen (at start and when the view size changes),
   and set the band's side margins for the size in use */
void
plclr()
{
	int y, a, b;

	for (y = 0; y < BAND; y++)
		for (a = 0; a < FB_PITCH; a++)
			BANDP(y)[a] = 0;
	for (y = 0; y < 800; y += BAND)
		plput(BANDP(0), y, BAND);
	a = (1024 - vw * CELLW) / 16;
	for (y = 0; y < BAND; y++) {
		BANDP(y)[a - 2] = 0x01;
		BANDP(y)[a + vw * CELLW / 8 + 1] = 0x80;
	}
	/* the mapped bitmap gets its side lines once; the view between
	   them is redrawn every frame */
	b = OUT_CY - vh * CELL / 2;
	for (y = b; y < b + vh * CELL; y++) {
		fbp[(unsigned)y * FB_PITCH + a - 2] = 0x01;
		fbp[(unsigned)y * FB_PITCH + a + vw * CELLW / 8 + 1] = 0x80;
	}
#ifdef HOST
	hflush(b, vh * CELL);
#endif
}

/*
 * The status strip below the view: one line of text in the 5x7 font
 * (crspr.c) at twice size, rows HUDY..HUDY+13, from the left margin.
 * Drawn only when it changes.
 */
#define HUDY    496
#define HUDX    8                       /* first byte */
extern char fontch[], fontgl[];

void
plhud(t)
char *t;
{
	char *b, *g, *q;
	int i, r, c, bit, x, px;

	b = BANDP(0);
	for (i = 0; i < 14 * FB_PITCH; i++)
		b[i] = 0;
	x = HUDX * 8;
	for (; *t && x + 12 <= 1024 - 64; t++, x += 12) {
		for (q = fontch; *q && *q != *t; q++)
			;
		if (!*q)
			continue;
		g = fontgl + (q - fontch) * 7;
		for (r = 0; r < 7; r++)
			for (c = 0; c < 5; c++) {
				if (!((g[r] >> (7 - c)) & 1))
					continue;
				for (bit = 0; bit < 2; bit++) {
					px = x + c * 2 + bit;
					b[(r * 2) * FB_PITCH + (px >> 3)] |= 0x80 >> (px & 7);
					b[(r * 2 + 1) * FB_PITCH + (px >> 3)] |= 0x80 >> (px & 7);
				}
			}
	}
	plput(b, HUDY, 14);
}

/* keys already typed and waiting (TIOCQUERY), so the play loop can
   take every key that arrived during a frame before drawing the next */
int
plpend()
{
	int n;

	n = 0;
#ifdef HOST
	ioctl(0, FIONREAD, &n);
#else
	ioctl(0, TIOCQUERY, &n);
#endif
	return n;
}

int
plkey()
{
	char c;

	if (read(0, &c, 1) != 1)
		return -1;
	return c & 0x7F;
}

/*
 * Timing marks for the CI harness: close() on a descriptor that is
 * never open is a cheap system call nothing else in the benchmark
 * makes, so the harness timestamps every close trap. k = 0 start,
 * 1 end of a frame, 2 end of the run.
 */
void
plsync(k)
int k;
{
	close(90 + k);
}

/* text one byte per write, so the harness's console tap sees it */
void
plmark(t)
char *t;
{
	while (*t) {
		write(1, t, 1);
		t++;
	}
}

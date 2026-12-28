/*
 * zmem.c - story memory for zm900: the resident part of the story is
 * held in RAM (all of dynamic memory and as much more as fits), the
 * rest is paged in from the story file on demand through a small LRU
 * cache of 512-byte pages.
 *
 * Copyright (c) 2026 Andrew Christison.  MIT licence (see ../LICENSE).
 */
#include "zm.h"

char	*malloc();
long	lseek();

/* The machine's state; zm.h says what each one is. */
int	zver;
zaddr	zpc;
zaddr	zflen;
unsigned zdyn;
unsigned char *zmem;
zaddr	zres;
zword	zstk[STKSIZE];
int	zsp;
struct	frame zfr[MAXFRAME];
int	zfp;
zaddr	zabbr, zobjt, zglob, zdict, zalpha;
long	zroff, zsoff;
char	*zstory;

static	int	zfd = -1;		/* the story file, open for paging */
static	unsigned char *pgdat;		/* NPAGE * PGSIZE bytes */
static	long	pgtag[NPAGE];		/* page number held, -1 if none */
static	long	pguse[NPAGE];		/* last use, for LRU */
static	long	pgclock;  /* counts page accesses */
static	int	pglast;			/* most recently used slot */
static	int	npage;			/* slots actually allocated */

/* Stop with a message. ioend() comes first, so that the terminal is usable
 * again and the message is not lost.
 */
void
zfatal(s)
	char *s;
{
	ioend();
	fprintf(stderr, "zm: %s\n", s);
	exit(1);
}

/*
 * sign-extend a 16-bit value.  (long)(short)x is not trusted: Coherent
 * cc zero-extends (short) of an unsigned short.
 */
long
zsx(v)
	long v;
{
	v &= 0xFFFFL;
	if (v & 0x8000L)
		return (v - 65536L);
	return (v);
}

/* A story that writes outside dynamic memory is broken, or this program is.
 * Say where it happened.
 */
static void
zbadw(a)
	zaddr a;
{
	char m[80];

	sprintf(m, "write outside dynamic memory: address %ld, pc %ld", a, zpc);
	zfatal(m);
}

/* read LEN bytes at file offset OFF into BUF; 0 on success */
static int
zfread(off, buf, len)
	long off;
	char *buf;
	unsigned len;
{
	unsigned got, chunk;
	int n;

	if (lseek(zfd, off, 0) < 0L)
		return (-1);
	got = 0;
	while (got < len) {
		/* At most 8 KB in one read: the count is a 16-bit int, so a large one
		 * would turn negative.
		 */
		chunk = len - got;
		if (chunk > 8192)
			chunk = 8192;
		n = read(zfd, buf + got, (int)chunk);
		if (n <= 0)
			break;
		got += n;
	}
	while (got < len)		/* past the end of a short file */
		buf[got++] = 0;
	return (0);
}

/* the slot holding page P, reading it in if need be */
static unsigned char *
zpage(p)
	long p;
{
	register int i;
	int victim;
	long oldest;

	/* Most reads follow the one before in the same page. */
	if (pgtag[pglast] == p) {
		pguse[pglast] = ++pgclock;
		return (pgdat + pglast * PGSIZE);
	}
	victim = 0;
	oldest = pguse[0];
	/* Look for the page, and on the way for the slot used longest ago. A slot
	 * never used has time 0 and is taken first.
	 */
	for (i = 0; i < npage; i++) {
		if (pgtag[i] == p) {
			pglast = i;
			pguse[i] = ++pgclock;
			return (pgdat + i * PGSIZE);
		}
		if (pguse[i] < oldest) {
			oldest = pguse[i];
			victim = i;
		}
	}
	if (zfread(p << PGSHIFT, (char *)(pgdat + victim * PGSIZE), PGSIZE) < 0)
		zfatal("story file read error");
	pgtag[victim] = p;
	pguse[victim] = ++pgclock;
	pglast = victim;
	return (pgdat + victim * PGSIZE);
}

/* The byte at address a. The answer comes from memory, from the page cache,
 * or is 0 outside the story.
 */
int
zgetb(a)
	register zaddr a;
{
	if (a < zres && a >= 0L)
		return (zmem[(unsigned)a]);
	if (a >= zflen || a < 0L)
		return (0);
	return (zpage(a >> PGSHIFT)[(int)(a & (PGSIZE - 1))]);
}

/* The word at a, high byte first. The short way needs both bytes in memory;
 * a word across the border goes byte by byte.
 */
zword
zgetw(a)
	register zaddr a;
{
	register unsigned char *p;

	if (a < zres - 1 && a >= 0L) {
		p = zmem + (unsigned)a;
		return ((zword)((p[0] << 8) | p[1]));
	}
	return ((zword)((zgetb(a) << 8) | zgetb(a + 1)));
}

/* Store a byte. Only dynamic memory can be written, and that is always in
 * memory, so pages never have to go back to disk.
 */
void
zsetb(a, v)
	zaddr a;
	int v;
{
	if (a < 0L || a >= (zaddr)zdyn)
		zbadw(a);
	zmem[(unsigned)a] = v;
}

/* Store a word, high byte first. */
void
zsetw(a, v)
	zaddr a;
	unsigned v;
{
	if (a < 0L || a + 1 >= (zaddr)zdyn)
		zbadw(a);
	zmem[(unsigned)a] = (v >> 8) & 0xFF;
	zmem[(unsigned)a + 1] = v & 0xFF;
}

/* instruction stream */
/* The next byte of the instruction stream. The pc moves on. */
int
znextb()
{
	register zaddr a;

	a = zpc++;
	if (a < zres)
		return (zmem[(unsigned)a]);
	return (zgetb(a));
}

/* The next word. */
zword
znextw()
{
	register int hi;

	hi = znextb();
	return ((zword)((hi << 8) | znextb()));
}

/* unpack a packed address; S is 1 for strings, 0 for routines */
/* Packed addresses let 16 bits reach the whole file: the real address is
 * the number times 2, 4 or 8, depending on the version. Version 7 also adds
 * an offset, which differs for routines and strings.
 */
zaddr
zunpk(p, s)
	unsigned p;
	int s;
{
	zaddr a;

	a = (zaddr)(p & WMASK);
	if (zver <= 3)
		return (a << 1);
	if (zver <= 5)
		return (a << 2);
	if (zver == 8)
		return (a << 3);
	return ((a << 2) + ((s ? zsoff : zroff) << 3));
}

/* fill in the interpreter's part of the header */
void
zhdrset()
{
	int f;

	f = zmem[H_FLAGS1];
	if (zver <= 3) {
		/* The bits differ between versions. Up to 3, bit 4 set would mean that
		 * there is no status line.
		 */
		f &= ~0x70;		/* status line available, no split */
		f |= 0x20;		/* screen splitting available */
	} else {
		f = 0x10;		/* fixed-space only: no colours,
					   pictures, styles or timed input */
	}
	zmem[H_FLAGS1] = f;
	/* flags 2: no pictures, undo, mouse, colours, sound, menus */
	/* Clearing a bit here tells the story that a feature it asked for is not
	 * available.
	 */
	zmem[H_FLAGS2 + 1] &= ~(0x08 | 0x10 | 0x20 | 0x40 | 0x80);
	zmem[H_INTERP] = 6;		/* "IBM PC": a plain text console */
	zmem[H_INTERP + 1] = 'C';
	zmem[H_SCRROWS] = scrrows;
	zmem[H_SCRCOLS] = scrcols;
	/* Screen units are characters, so a character is 1 by 1. */
	if (zver >= 5) {
		zmem[H_SCRW] = 0;
		zmem[H_SCRW + 1] = scrcols;
		zmem[H_SCRH] = 0;
		zmem[H_SCRH + 1] = scrrows;
		zmem[H_FONTW] = 1;
		zmem[H_FONTH] = 1;
	}
	zmem[H_STDREV] = 1;		/* standard 1.1 */
	zmem[H_STDREV + 1] = 1;
}

/*
 * (Re)load dynamic memory from the story file: used at start and by
 * restart.  The transcript and fixed-pitch bits of flags 2 survive.
 */
void
zreset()
{
	int keep;

	keep = (zmem[H_FLAGS2 + 1] & 0x03);
	if (zfread(0L, (char *)zmem, zdyn) < 0)
		zfatal("story file read error");
	zmem[H_FLAGS2 + 1] = (zmem[H_FLAGS2 + 1] & ~0x03) | keep;
	zhdrset();
	zsp = 0;
	zfp = 0;
	zpc = (zaddr)zgetw((zaddr)H_INITPC);
}

/* Open the story, read its header and load as much as possible. */
void
zload(name)
	char *name;
{
	unsigned char hdr[64];
	long want;
	int i;

	zstory = name;
	zfd = open(name, 0);
	if (zfd < 0)
		zfatal("cannot open the story file");
	if (zfread(0L, (char *)hdr, 64) < 0)
		zfatal("cannot read the story header");
	zver = hdr[H_VERSION];
	if (zver < 1 || zver > 8 || zver == 6)
		zfatal("unsupported story version (zm plays 1-5, 7 and 8)");
	/* Dynamic memory, the part the story may change, ends where static memory
	 * starts. The length field counts in units that grow with the version.
	 */
	zdyn = (hdr[H_STATIC] << 8) | hdr[H_STATIC + 1];
	zflen = (long)((hdr[H_FLEN] << 8) | hdr[H_FLEN + 1]);
	if (zver <= 3)
		zflen <<= 1;
	else if (zver <= 5)
		zflen <<= 2;
	else
		zflen <<= 3;
	if (zflen == 0L) {		/* very old story: no length field */
		zflen = lseek(zfd, 0L, 2);
	}
	if ((long)zdyn < 64L)
		zfatal("bad story header");

	/* resident: dynamic memory at least, the whole file if it fits */
	want = zflen;
	if (want > RESMAX)
		want = RESMAX;
	if (want < (long)zdyn + 2)
		want = (long)zdyn + 2;
	zmem = (unsigned char *)0;
	/* Take what malloc will give, 2 KB less at each try, but never less than
	 * dynamic memory.
	 */
	while (want >= (long)zdyn + 2) {
		zmem = (unsigned char *)malloc((unsigned)want);
		if (zmem != (unsigned char *)0)
			break;
		want -= 2048;
	}
	if (zmem == (unsigned char *)0)
		zfatal("not enough memory for the story's dynamic memory");
	zres = want;
	if (zres > zflen)
		zres = zflen;
	if (zfread(0L, (char *)zmem, (unsigned)want) < 0)
		zfatal("story file read error");

	npage = 0;
	/* Something is left on disk: set up the page cache, with fewer slots if
	 * memory is short.
	 */
	if (zres < zflen) {
		for (i = NPAGE; i >= 4; i -= 4) {
			pgdat = (unsigned char *)malloc((unsigned)(i * PGSIZE));
			if (pgdat != (unsigned char *)0)
				break;
		}
		if (pgdat == (unsigned char *)0)
			zfatal("not enough memory for the page cache");
		npage = i;
		for (i = 0; i < NPAGE; i++) {
			pgtag[i] = -1L;
			pguse[i] = 0L;
		}
	}

	/* Read the addresses of the tables once. They do not change. */
	zabbr = (zaddr)zgetw((zaddr)H_ABBREVS);
	zobjt = (zaddr)zgetw((zaddr)H_OBJECTS);
	zglob = (zaddr)zgetw((zaddr)H_GLOBALS);
	zdict = (zaddr)zgetw((zaddr)H_DICT);
	zalpha = (zver >= 5) ? (zaddr)zgetw((zaddr)H_ALPHA) : 0L;
	zroff = (long)zgetw((zaddr)H_ROUTOFF);
	zsoff = (long)zgetw((zaddr)H_STROFF);
	zreset();
}

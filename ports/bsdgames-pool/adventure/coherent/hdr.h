/*-
 * Copyright (c) 1991, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * The game adventure was originally written in Fortran by Will Crowther
 * and Don Woods.  It was later translated to C and enhanced by Jim
 * Gillogly.  This code is derived from software contributed to Berkeley
 * by Jim Gillogly at The Rand Corporation.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *	@(#)hdr.h	8.1 (Berkeley) 5/31/93
 */

/*   ADVENTURE -- Jim Gillogly, Jul 1977
 * This program is a re-write of ADVENT, written in FORTRAN mostly by
 * Don Woods of SAIL.  In most places it is as nearly identical to the
 * original as possible given the language and word-size differences.
 * A few places, such as the message arrays and travel arrays were changed
 * to reflect the smaller core size and word size.  The labels of the
 * original are reflected in this version, so that the comments of the
 * fortran are still applicable here.
 *
 * The data file distributed with the fortran source is assumed to be called
 * "glorkz" in the directory where the program is first run.
 *
 * The original FORTRAN version can be found at
 * <URL:ftp://ftp.gmd.de/if-archive/games/source/advent-original.tar.gz>.
 *
 * $FreeBSD: src/games/adventure/hdr.h,v 1.5.2.1 2001/03/05 11:43:11 kris Exp $
 * $DragonFly: src/games/adventure/hdr.h,v 1.3 2004/09/12 17:19:58 dillon Exp $
 */

/* hdr.h: included by c advent files */
#include <c900.h>
#include <sys/types.h>
#include <signal.h>

int datfd;			/* message file descriptor */
volatile sig_atomic_t delhit;
int yea;
extern char *data_file;	/* Virtual data file (Coherent: read from _PATH_DATA) */
#define	_PATH_DATA	"/usr/games/lib/advent.dat"

#define TAB     011
#define LF      012
#define FLUSHLINE do { int flushline_ch; while ((flushline_ch = getchar()) != EOF && flushline_ch != '\n'); } while (0)
#define FLUSHLF   while (next()!=LF)

int loc, newloc, oldloc, oldlc2, wzdark, gaveup, kq, k, k2;
char *wd1, *wd2;		/* the complete words */
int verb, obj, spk;
extern int blklin;
int saved, savet, mxscor, latncy;

#define SHORT 50		/* How short is a demo game? */

#define MAXSTR  20		/* max length of user's words */

#define HTSIZE  512		/* max number of vocab words */
struct hashtab {		/* hash table for vocabulary */
	int val;		/* word type &index (ktab) */
	char *atab;		/* pointer to actual string */
} voc[HTSIZE];

#define SEED 1815622		/* "Encryption" seed */

struct text {
	char *seekadr;		/* Msg start in virtual disk */
	int txtlen;		/* length of msg starting here */
};

#define RTXSIZ 205
struct text rtext[RTXSIZ];	/* random text messages */

#define MAGSIZ 35
struct text mtext[MAGSIZ];	/* magic messages */

int clsses;
#define CLSMAX  12
struct text ctext[CLSMAX];	/* classes of adventurer */
int cval[CLSMAX];

struct text ptext[101];		/* object descriptions */

#define LOCSIZ 141		/* number of locations */
struct text ltext[LOCSIZ];	/* long loc description */
struct text stext[LOCSIZ];	/* short loc descriptions */

struct travlist {		/* direcs & conditions of travel */
	struct travlist *next;	/* ptr to next list ent */
	int conditions;		/* m in writeup (newloc / 1000) */
	int tloc;		/* n in writeup (newloc % 1000) */
	int tverb;		/* the verb that takes you there */
} *travel[LOCSIZ], *tkk;	/* travel is closer to keys(...) */

int atloc[LOCSIZ];

int plac[101];			/* initial object placement */
int fixd[101], fixed[101];	/* location fixed? */

int actspk[35];			/* rtext msg for verb <n> */

int cond[LOCSIZ];		/* various condition bits */

extern int setbit[16];		/* bit defn masks 1,2,4,... */

int hntmax;
int hints[20][5];		/* info on hints */
int hinted[20], hintlc[20];

int place[101], prop[101], linkx[201];
int abb[LOCSIZ];

int maxtrs, tally, tally2;	/* treasure values */

#define FALSE   0
#define TRUE    1

int axe, back, batter, bear, bird, bottle,	/* mnemonics */
    cage, cave, chain, chasm, chest, clam, coins, door, dprssn, dragon,
    dwarf, eggs, emrald, enter, entrnc, find, fissur, food, grate, invent,
    keys, knife, lamp, lock, look, magzin, messag, mirror, nugget, null,
    oil, oyster, pearl, pillow, plant, plant2, pour, pyram, rod, rod2,
    rug, say, snake, spices, steps, stream, tablet, throw, tridnt, troll,
    troll2, vase, vend, water;

int chloc, chloc2, daltlc, dflag, dloc[7],	/* dwarf stuff */
    dseen[7], odloc[7];

int attack, dtotal, stick, tk[21];

int abbnum, bonus, clock1, clock2, closed,	/* various flags and counters */
    closng, detail, dkill, foobar, holdng, iwest, knfloc,
    lmwarn, maxdie, numdie, panic, scorng, turns;

int demo, limit;

int at __P((int objj));
int bug __P((int n));
void carry __P((int, int));
void caveclose __P((void));
void checkhints __P((void));
void ciao __P((void));
void closing __P((void));
unsigned long crc __P((const char *ptr, int nr));
void crc_start __P((void));
int dark __P((void));
void datime __P((int *d, int *t));
char *decr __P((const char *, const char *, const char *, const char *, const char *));
void die __P((int ent));
void done __P((int ent));
void drop __P((int object, int where));
void dstroy __P((int));
int fdwarf __P((void));
int forced __P((int locc));
void getin __P((char **wrd1, char **wrd2));
int here __P((int objj));
void init __P((void));
void juggle __P((int));
int liq __P((void));
int liqloc __P((int locc));
int march __P((void));
void move __P((int, int));
void mspeak __P((int));
int pct __P((int n));
void poof __P((void));
void pspeak __P((int m, int skip));
int put __P((int, int, int));
int ran __P((int range));
void rdata __P((void));
int restore __P((const char *infile));
void rspeak __P((int));
int save __P((const char *));
int score __P((void));
void speak __P((const struct text *));
int Start __P((void));
void startup __P((void));
int toting __P((int objj));
void trapdel __P((int sig));
int trdrop __P((void));
int trfeed __P((void));
int trfill __P((void));
int trkill __P((void));
int tropen __P((void));
int trsay __P((void));
int trtake __P((void));
int trtoss __P((void));
int vocab __P((const char *, int, int));
int yes __P((int x, int y, int z));
int yesm __P((int x, int y, int z));

/* We need to get a little tricky to avoid strings */
/* DECR(a,b,c,d,e) was decr(#a,...): Coherent cpp has no #, the calls are spelled out */

gid_t	egid;

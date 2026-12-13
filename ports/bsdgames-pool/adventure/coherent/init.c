/*-
 * Copyright (c) 1993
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
 * @(#)init.c	8.1 (Berkeley) 6/2/93
 * $FreeBSD: src/games/adventure/init.c,v 1.9.2.1 2001/03/05 11:43:11 kris Exp $
 * $DragonFly: src/games/adventure/init.c,v 1.4 2007/04/18 18:32:12 swildner Exp $
 */

/* Re-coding of advent in C: data initialization */

#include <sys/types.h>
#include <signal.h>
#include <stdio.h>
#include <c900.h>	/* was <stdlib.h> */
#include "hdr.h"

int blklin = TRUE;

int setbit[16] = { 1, 2, 4, 010, 020, 040, 0100, 0200, 0400, 01000, 02000,
	04000, 010000, 020000, 040000, 0100000 };

static void linkdata  __P((void));

/* everything for 1st time run */
void
init()
{
	rdata();		/* read data from orig. file */
	linkdata();
	poof();
}

char *
decr(a, b, c, d, e)
	const char *a;
	const char *b;
	const char *c;
	const char *d;
	const char *e;
{
	static char buf[6];

	buf[0] = a[0];
	buf[1] = b[0];
	buf[2] = c[0];
	buf[3] = d[0];
	buf[4] = e[0];
	buf[5] = 0;
	return buf;
}

/* secondary data manipulation */
static void
linkdata()
{
	int i, j;

	/* array linkages */
	for (i = 1; i <= LOCSIZ; i++)
		if (ltext[i].seekadr != 0 && travel[i] != 0)
			if ((travel[i]->tverb) == 1)
				cond[i] = 2;
	for (j = 100; j > 0; j--)
		if (fixd[j] > 0) {
			drop(j + 100, fixd[j]);
			drop(j, plac[j]);
		}
	for (j = 100; j > 0; j--) {
		fixed[j] = fixd[j];
		if (plac[j] != 0 && fixd[j] <= 0)
			drop(j, plac[j]);
	}

	maxtrs = 79;
	tally = 0;
	tally2 = 0;

	for (i = 50; i <= maxtrs; i++) {
		if (ptext[i].seekadr != 0)
			prop[i] = -1;
		tally -= prop[i];
	}

	/* define mnemonics */
	keys  = vocab(decr("k", "e", "y", "s", "\0"), 1, 0);
	lamp  = vocab(decr("l", "a", "m", "p", "\0"), 1, 0);
	grate = vocab(decr("g", "r", "a", "t", "e"), 1, 0);
	cage  = vocab(decr("c", "a", "g", "e", "\0"),1, 0);
	rod   = vocab(decr("r", "o", "d", "\0", "\0"),1, 0);
	rod2 = rod + 1;
	steps = vocab(decr("s", "t", "e", "p", "s"),1, 0);
	bird  = vocab(decr("b", "i", "r", "d", "\0"),1, 0);
	door  = vocab(decr("d", "o", "o", "r", "\0"),1, 0);
	pillow= vocab(decr("p", "i", "l", "l", "o"), 1, 0);
	snake = vocab(decr("s", "n", "a", "k", "e"), 1, 0);
	fissur= vocab(decr("f", "i", "s", "s", "u"), 1, 0);
	tablet= vocab(decr("t", "a", "b", "l", "e"), 1, 0);
	clam  = vocab(decr("c", "l", "a", "m", "\0"),1, 0);
	oyster= vocab(decr("o", "y", "s", "t", "e"), 1, 0);
	magzin= vocab(decr("m", "a", "g", "a", "z"), 1, 0);
	dwarf = vocab(decr("d", "w", "a", "r", "f"), 1, 0);
	knife = vocab(decr("k", "n", "i", "f", "e"), 1, 0);
	food  = vocab(decr("f", "o", "o", "d", "\0"),1, 0);
	bottle= vocab(decr("b", "o", "t", "t", "l"), 1, 0);
	water = vocab(decr("w", "a", "t", "e", "r"), 1, 0);
	oil   = vocab(decr("o", "i", "l", "\0", "\0"),1, 0);
	plant = vocab(decr("p", "l", "a", "n", "t"), 1, 0);
	plant2 = plant + 1;
	axe   = vocab(decr("a", "x", "e", "\0", "\0"), 1, 0);
	mirror= vocab(decr("m", "i", "r", "r", "o"), 1, 0);
	dragon= vocab(decr("d", "r", "a", "g", "o"), 1, 0);
	chasm = vocab(decr("c", "h", "a", "s", "m"), 1, 0);
	troll = vocab(decr("t", "r", "o", "l", "l"), 1, 0);
	troll2 = troll + 1;
	bear  = vocab(decr("b", "e", "a", "r", "\0"),1, 0);
	messag= vocab(decr("m", "e", "s", "s", "a"), 1, 0);
	vend  = vocab(decr("v", "e", "n", "d", "i"), 1, 0);
	batter= vocab(decr("b", "a", "t", "t", "e"), 1, 0);

	nugget= vocab(decr("g", "o", "l", "d", "\0"),1, 0);
	coins = vocab(decr("c", "o", "i", "n", "s"), 1, 0);
	chest = vocab(decr("c", "h", "e", "s", "t"), 1, 0);
	eggs  = vocab(decr("e", "g", "g", "s", "\0"),1, 0);
	tridnt= vocab(decr("t", "r", "i", "d", "e"), 1, 0);
	vase  = vocab(decr("v", "a", "s", "e", "\0"),1, 0);
	emrald= vocab(decr("e", "m", "e", "r", "a"), 1, 0);
	pyram = vocab(decr("p", "y", "r", "a", "m"), 1, 0);
	pearl = vocab(decr("p", "e", "a", "r", "l"), 1, 0);
	rug   = vocab(decr("r", "u", "g", "\0", "\0"),1, 0);
	chain = vocab(decr("c", "h", "a", "i", "n"), 1, 0);

	back  = vocab(decr("b", "a", "c", "k", "\0"),0, 0);
	look  = vocab(decr("l", "o", "o", "k", "\0"),0, 0);
	cave  = vocab(decr("c", "a", "v", "e", "\0"),0, 0);
	null  = vocab(decr("n", "u", "l", "l", "\0"),0, 0);
	entrnc= vocab(decr("e", "n", "t", "r", "a"), 0, 0);
	dprssn= vocab(decr("d", "e", "p", "r", "e"), 0, 0);
	enter = vocab(decr("e", "n", "t", "e", "r"), 0, 0);

	pour  = vocab(decr("p", "o", "u", "r", "\0"), 2, 0);
	say   = vocab(decr("s", "a", "y", "\0", "\0"),2, 0);
	lock  = vocab(decr("l", "o", "c", "k", "\0"),2, 0);
	throw = vocab(decr("t", "h", "r", "o", "w"), 2, 0);
	find  = vocab(decr("f", "i", "n", "d", "\0"),2, 0);
	invent= vocab(decr("i", "n", "v", "e", "n"), 2, 0);

	/* initialize dwarves */
	chloc = 114;
	chloc2 = 140;
	for (i = 1; i <= 6; i++)
		dseen[i] = FALSE;
	dflag = 0;
	dloc[1] = 19;
	dloc[2] = 27;
	dloc[3] = 33;
	dloc[4] = 44;
	dloc[5] = 64;
	dloc[6] = chloc;
	daltlc = 18;

	/* random flags & ctrs */
	turns = 0;
	lmwarn = FALSE;
	iwest = 0;
	knfloc = 0;
	detail = 0;
	abbnum = 5;
	for (i = 0; i <= 4; i++)
		if (rtext[2 * i + 81].seekadr != 0)
			maxdie = i + 1;
	numdie = holdng = dkill = foobar = bonus = 0;
	clock1 = 30;
	clock2 = 50;
	saved = 0;
	closng = panic = closed = scorng = FALSE;
}

/* come here if he hits a del */
void
trapdel(sig)
	int sig;
{
	delhit = 1;			/* main checks, treats as QUIT */
	signal(SIGINT, trapdel);	/* catch subsequent DELs */
}

void
startup()
{
	demo = Start();
	srandomdev();
	hinted[3] = yes(65, 1, 0);
	newloc = 1;
	delhit = 0;
	limit = 330;
	if (hinted[3])
		limit = 1000;	/* better batteries if instrucs */
}

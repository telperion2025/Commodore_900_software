/*	$NetBSD: bdinit.c,v 1.5 2003/08/07 09:37:15 agc Exp $	*/

/*
 * Copyright (c) 1994
 *	The Regents of the University of California.  All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Ralph Campbell.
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
 */

#include <c900.h>	/* was <sys/cdefs.h> */
#ifndef lint
#if 0
static char sccsid[] = "from: @(#)bdinit.c	8.2 (Berkeley) 5/3/95";
#else
;
#endif
#endif /* not lint */

#include "gomoku.h"

void
bdinit(bp)
	struct spotstr *bp;
{
	int i, j, r;
	struct spotstr *sp;
	struct combostr *cbp;

	movenum = 1;

	/* mark the borders as such */
	sp = bp;
	for (i = BSZ2; --i >= 0; sp++) {
		sp->s_occ = BORDER;		/* top border */
		sp->s_flg = 0;
		sp->s_bflg = BFLAGALL;
	}

	/* fill entire board with EMPTY spots */
	/* frames comes from calloc: no sizeof (Coherent port) */
	for (cbp = frames, i = FAREA; --i >= 0; cbp++)
		memset((char *)cbp, 0, sizeof(struct combostr));
	cbp = frames;
	for (j = 0; ++j < BSZ1; sp++) {			/* for each row */
		for (i = 0; ++i < BSZ1; sp++) {		/* for each column */
			sp->s_occ = EMPTY;
			sp->s_flg = 0;
			sp->s_bflg = 0;
			sp->s_wval = 0;
			if (j < 5) {
				/* directions 1, 2, 3 are blocked */
				sp->s_bflg |= (BFLAG << 1) | (BFLAG << 2) |
					(BFLAG << 3);
				sp->s_fval[BLACK][1].s = MAXCOMBO;
				sp->s_fval[BLACK][2].s = MAXCOMBO;
				sp->s_fval[BLACK][3].s = MAXCOMBO;
				sp->s_fval[WHITE][1].s = MAXCOMBO;
				sp->s_fval[WHITE][2].s = MAXCOMBO;
				sp->s_fval[WHITE][3].s = MAXCOMBO;
			} else if (j == 5) {
				/* five spaces, blocked on one side */
				sp->s_fval[BLACK][1].s = 0x500;
				sp->s_fval[BLACK][2].s = 0x500;
				sp->s_fval[BLACK][3].s = 0x500;
				sp->s_fval[WHITE][1].s = 0x500;
				sp->s_fval[WHITE][2].s = 0x500;
				sp->s_fval[WHITE][3].s = 0x500;
			} else {
				/* six spaces, not blocked */
				sp->s_fval[BLACK][1].s = 0x401;
				sp->s_fval[BLACK][2].s = 0x401;
				sp->s_fval[BLACK][3].s = 0x401;
				sp->s_fval[WHITE][1].s = 0x401;
				sp->s_fval[WHITE][2].s = 0x401;
				sp->s_fval[WHITE][3].s = 0x401;
			}
			if (i > (BSZ - 4)) {
				/* directions 0, 1 are blocked */
				sp->s_bflg |= BFLAG | (BFLAG << 1);
				sp->s_fval[BLACK][0].s = MAXCOMBO;
				sp->s_fval[BLACK][1].s = MAXCOMBO;
				sp->s_fval[WHITE][0].s = MAXCOMBO;
				sp->s_fval[WHITE][1].s = MAXCOMBO;
			} else if (i == (BSZ - 4)) {
				sp->s_fval[BLACK][0].s = 0x500;
				sp->s_fval[WHITE][0].s = 0x500;
				/* if direction 1 is not blocked */
				if (!(sp->s_bflg & (BFLAG << 1))) {
					sp->s_fval[BLACK][1].s = 0x500;
					sp->s_fval[WHITE][1].s = 0x500;
				}
			} else {
				sp->s_fval[BLACK][0].s = 0x401;
				sp->s_fval[WHITE][0].s = 0x401;
				if (i < 5) {
					/* direction 3 is blocked */
					sp->s_bflg |= (BFLAG << 3);
					sp->s_fval[BLACK][3].s = MAXCOMBO;
					sp->s_fval[WHITE][3].s = MAXCOMBO;
				} else if (i == 5 &&
				    !(sp->s_bflg & (BFLAG << 3))) {
					sp->s_fval[BLACK][3].s = 0x500;
					sp->s_fval[WHITE][3].s = 0x500;
				}
			}
			/*
			 * Allocate a frame structure for non blocked frames.
			 */
			for (r = 4; --r >= 0; ) {
				if (sp->s_bflg & (BFLAG << r))
					continue;
				cbp->c_combo.s = sp->s_fval[BLACK][r].s;
				cbp->c_vertex = sp - board;
				cbp->c_nframes = 1;
				cbp->c_dir = r;
				sp->s_frame[r] = cbp;
				cbp++;
			}
		}
		sp->s_occ = BORDER;		/* left & right border */
		sp->s_flg = 0;
		sp->s_bflg = BFLAGALL;
	}

	/* mark the borders as such */
	for (i = BSZ1; --i >= 0; sp++) {
		sp->s_occ = BORDER;		/* bottom border */
		sp->s_flg = 0;
		sp->s_bflg = BFLAGALL;
	}

	sortframes[BLACK] = (struct combostr *)0;
	sortframes[WHITE] = (struct combostr *)0;
}

/*
 * Coherent port: 4.4BSD keeps overlap[FAREA * FAREA] (1.6M bytes) and
 * intersect[FAREA * FAREA] (3.3M bytes), filled here and patched by
 * update_overlap() after every move. A 16-bit machine with 64K segments
 * cannot hold them, so frame_overlap() works the same answer out from
 * the board when it is asked:
 *
 * Bit n (n = 2 * (A is open) + (B is open)) is set if frames A and B
 * share an empty spot, counting A's sixth spot only when A is open and
 * B's sixth only when B is open; bit 0x10 << n if they share two or
 * more. *ip gets a shared empty spot (the last one along A), as
 * intersect[] held. Occupied spots no longer count, which is what
 * update_overlap() kept the tables saying.
 */
int
frame_overlap(a, b, ip)
	struct combostr *a, *b;
	int *ip;
{
	int i, j, sa, sb, da, db, sg, c, mask;
	int cnt[4];

	for (c = 0; c < 4; c++)
		cnt[c] = 0;
	da = dd[a->c_dir];
	db = dd[b->c_dir];
	sg = 1;
	if (db < 0) {
		sg = -1;
		db = -db;
	}
	for (i = 0, sa = a->c_vertex; i < 6; i++, sa += da) {
		if (board[sa].s_occ != EMPTY)
			continue;
		/* is sa one of B's six spots? B's spots are vertex + j * db,
		 * j = 0..5, all in a row of the board array, so any spot
		 * at such an offset is one of them */
		sb = (sa - b->c_vertex) * sg;
		if (sb < 0 || sb % db != 0 || (j = sb / db) > 5)
			continue;
		*ip = sa;
		for (c = 0; c < 4; c++) {
			if (i == 5 && !(c & 2))
				continue;
			if (j == 5 && !(c & 1))
				continue;
			cnt[c]++;
		}
	}
	mask = 0;
	for (c = 0; c < 4; c++) {
		if (cnt[c] >= 1)
			mask |= 1 << c;
		if (cnt[c] >= 2)
			mask |= 0x10 << c;
	}
	return (mask);
}

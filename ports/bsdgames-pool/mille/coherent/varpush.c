/*-
 * Copyright (c) 1982, 1993
 *	The Regents of the University of California.  All rights reserved.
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
 * @(#)varpush.c	8.1 (Berkeley) 5/31/93
 * $FreeBSD: src/games/mille/varpush.c,v 1.6 1999/12/12 06:17:25 billf Exp $
 * $DragonFly: src/games/mille/varpush.c,v 1.3 2006/08/27 17:17:23 pavalos Exp $
 */

#include <errno.h>
#include <c900.h>	/* was <paths.h> */
#include "mille.h"

/*
 * @(#)varpush.c	1.1 (Berkeley) 4/1/82
 */

/*
 *	push variables around via the routine func() on the file
 * channel file.  func() is either readv or writev.
 */
bool
varpush(file, writing)
	int file;
	int writing;
{
	int		temp, i, n;
	/* Coherent has no readv/writev: move each block with read/write */
	static struct { char *base; int len; } iov[13];

	i = 0;
	iov[i].base = (char *) &Debug;		iov[i++].len = sizeof Debug;
	iov[i].base = (char *) &Finished;	iov[i++].len = sizeof Finished;
	iov[i].base = (char *) &Order;		iov[i++].len = sizeof Order;
	iov[i].base = (char *) &End;		iov[i++].len = sizeof End;
	iov[i].base = (char *) &On_exit;	iov[i++].len = sizeof On_exit;
	iov[i].base = (char *) &Handstart;	iov[i++].len = sizeof Handstart;
	iov[i].base = (char *) &Numgos;		iov[i++].len = sizeof Numgos;
	iov[i].base = (char *)  Numseen;	iov[i++].len = sizeof Numseen;
	iov[i].base = (char *) &Play;		iov[i++].len = sizeof Play;
	iov[i].base = (char *) &Window;		iov[i++].len = sizeof Window;
	iov[i].base = (char *)  Deck;		iov[i++].len = sizeof Deck;
	iov[i].base = (char *) &Discard;	iov[i++].len = sizeof Discard;
	iov[i].base = (char *)  Player;		iov[i++].len = sizeof Player;
	for (n = 0; n < i; n++) {
		if ((writing ? write(file, iov[n].base, iov[n].len)
		    : read(file, iov[n].base, iov[n].len)) != iov[n].len) {
			error(strerror(errno));
			return FALSE;
		}
	}

	if (!writing) {
		if ((read(file, (char *) &temp, sizeof temp)) < 0) {
			error(strerror(errno));
			return FALSE;
		}
		Topcard = &Deck[temp];
#ifdef DEBUG
		if (Debug) {
			char	buf[80];
over:
			printf("Debug file:");
			fgets(buf, 80, stdin);
			if ((outf = fopen(buf, "w")) == NULL) {
				perror(buf);
				goto over;
			}
			if (strcmp(buf, _PATH_DEVNULL) != 0)
				setbuf(outf, NULL);
		}
#endif
	} else {
		temp = (int) (Topcard - Deck);
		if ((write(file, (char *) &temp, sizeof temp)) < 0) {
			error(strerror(errno));
			return FALSE;
		}
	}
	return TRUE;
}

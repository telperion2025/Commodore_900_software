#include <c900.h>
/*-
 * Copyright (c) 1990, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Ed James.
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
 *	@(#)extern.h	8.1 (Berkeley) 5/31/93
 * $DragonFly: src/games/atc/extern.h,v 1.2 2006/08/08 15:03:02 pavalos Exp $
 */

/*
 * Copyright (c) 1987 by Ed James, UC Berkeley.  All rights reserved.
 *
 * Copy permission is hereby granted provided that this notice is
 * retained on all partial or complete copies.
 *
 * For more info on this and all of my stuff, mail edjames@berkeley.edu.
 */

extern char		GAMES[];
extern const char	*filename;

extern int		clck, safe_planes, test_mode;
extern long		start_time;

extern FILE		*filein, *fileout;

extern C_SCREEN		screen, *sp;

extern LIST		air, ground;

extern struct sgttyb	tty_start, tty_new;

extern DISPLACEMENT	displacement[MAXDIR];

/* graphics.c */
extern void	done_screen __P((void));
extern void	draw_all __P((void));
extern void	erase_all __P((void));
extern int	getAChar __P((void));
extern void	init_gr __P((void));
extern void	ioaddstr __P((int, const char *));
extern void	ioclrtobot __P((void));
extern void	ioclrtoeol __P((int));
extern void	ioerror __P((int, int, const char *));
extern void	iomove __P((int));
extern void	loser __P((const PLANE *, const char *));
extern void	planewin __P((void));
extern void	redraw __P((void));
extern void	setup_screen __P((const C_SCREEN *));
extern void	quit __P((void));
/* input.c */
extern int	dir_no __P((int));
extern int	getcommand __P((void));
/* list.c */
extern void	append __P((LIST *, PLANE *));
extern void	delete __P((LIST *, PLANE *));
/* coh.c (Coherent: alarm() instead of setitimer()) */
extern void	atc_timer __P((int, int));
extern void	atc_rearm __P((void));
extern PLANE	*newplane __P((void));
/* log.c */
extern int	log_score __P((int));
extern void	open_score_file __P((void));
/* update.c */
extern int	addplane __P((void));
extern const char	*command __P((const PLANE *));
extern PLANE	*findplane __P((int));
extern char	name __P((const PLANE *));
extern char	number __P((int));
extern void	update __P((void));


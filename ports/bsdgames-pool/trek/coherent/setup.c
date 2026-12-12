/*-
 * Copyright (c) 1980, 1993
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
 * @(#)setup.c	8.1 (Berkeley) 5/31/93
 * $FreeBSD: src/games/trek/setup.c,v 1.6 1999/11/30 03:49:54 billf Exp $
 * $DragonFly: src/games/trek/setup.c,v 1.3 2006/09/07 21:19:44 pavalos Exp $
 */

#include "trek.h"
#include "getpar.h"

/*
**  INITIALIZE THE GAME
**
**	The length, skill, and password are read, and the game
**	is initialized.  It is far too difficult to describe all
**	that goes on in here, but it is all straight-line code;
**	give it a look.
**
**	Game restart and tournament games are handled here.
*/

struct cvntab Lentab[] = {
	{ "s",		"hort",		(cmdfun)1,	1 },
	{ "m",		"edium",	(cmdfun)2,	2 },
	{ "l",		"ong",		(cmdfun)4,	4 },
	{ "restart",	"",		NULL,		0 },
	{ NULL,		NULL,		NULL,		0 }
};

struct cvntab Skitab[] = {
	{ "n",		"ovice",	(cmdfun)1,	1 },
	{ "f",		"air",		(cmdfun)2,	2 },
	{ "g",		"ood",		(cmdfun)3,	3 },
	{ "e",		"xpert",	(cmdfun)4,	4 },
	{ "c",		"ommodore",	(cmdfun)5,	5 },
	{ "i",		"mpossible",	(cmdfun)6,	6 },
	{ NULL,		NULL,		NULL,		0 }
};

void
setup()
{
	struct cvntab		*r;
	int		i, j;
	double			f;
	int			d;
	int			klump;
	int			ix, iy;
	struct quad	*q;
	struct event		*e;
	int		trekdebug;

	trekdebug = getenv("TREKDEBUG") != NULL;	/* Coherent port: CI smoke trace */
	while (1) {
		r = getcodpar("What length game", Lentab);
		/* Coherent port: the number is in value2 as well - a
		 * segmented (cmdfun)1 does not come back as 1 */
		Game.length = r->value2;
		if (Game.length == 0) {
			if (restartgame())
				continue;
			return;
		}
		break;
	}
	r = getcodpar("What skill game", Skitab);
	Game.skill = r->value2;
	Game.tourn = 0;
	getstrpar("Enter a password", Game.passwd, 14, 0);
	if (sequal(Game.passwd, "tournament")) {
		getstrpar("Enter tournament code", Game.passwd, 14, 0);
		Game.tourn = 1;
		d = 0;
		for (i = 0; Game.passwd[i]; i++)
			d += Game.passwd[i] << i;
		srandom(d);
	}
	if (trekdebug)
		fprintf(stderr, "setup: length %d skill %d\n", Game.length, Game.skill);
	Param.pa_bases = Now.nw_bases = ranf(6 - Game.skill) + 2;
	if (Game.skill == 6)
		Param.pa_bases = Now.nw_bases = 1;
	Param.pa_time = Now.nw_time = 6.0 * Game.length + 2.0;
	i = Game.skill;
	j = Game.length;
	Param.pa_klings = Now.nw_klings = i * j * 3.5 * (franf() + 0.75);
	if (Param.pa_klings < i * j * 5)
		Param.pa_klings = Now.nw_klings = i * j * 5;
	if (Param.pa_klings <= i)		/* numerical overflow problems */
		Param.pa_klings = Now.nw_klings = 127;
	Param.pa_energy = Ship.energy = 5000;
	Param.pa_torped = Ship.torped = 10;
	Ship.ship = ENTERPRISE;
	Ship.shipname = "Enterprise";
	Param.pa_shield = Ship.shield = 1500;
	Param.pa_resource = Now.nw_resource = Param.pa_klings * Param.pa_time;
	Param.pa_reserves = Ship.reserves = (6 - Game.skill) * 2.0;
	Param.pa_crew = Ship.crew = 387;
	Param.pa_brigfree = Ship.brigfree = 400;
	Ship.shldup = 1;
	Ship.cond = GREEN;
	Ship.warp = 5.0;
	Ship.warp2 = 25.0;
	Ship.warp3 = 125.0;
	Ship.sinsbad = 0;
	Ship.cloaked = 0;
	Param.pa_date = Now.nw_date = (ranf(20) + 20) * 100;
	f = Game.skill;
	f = log(f + 0.5);
	for (i = 0; i < NDEV; i++)
		if (Device[i].name[0] == '*')
			Param.pa_damfac[i] = 0;
		else
			Param.pa_damfac[i] = f;
	/* these probabilities must sum to 1000 */
	Param.pa_damprob[WARP] = 70;	/* warp drive		 7.0% */
	Param.pa_damprob[SRSCAN] = 110;	/* short range scanners	11.0% */
	Param.pa_damprob[LRSCAN] = 110;	/* long range scanners	11.0% */
	Param.pa_damprob[PHASER] = 125;	/* phasers		12.5% */
	Param.pa_damprob[TORPED] = 125;	/* photon torpedoes	12.5% */
	Param.pa_damprob[IMPULSE] = 75;	/* impulse engines	 7.5% */
	Param.pa_damprob[SHIELD] = 150;	/* shield control	15.0% */
	Param.pa_damprob[COMPUTER] = 20;	/* computer		 2.0% */
	Param.pa_damprob[SSRADIO] = 35;	/* subspace radio	 3.5% */
	Param.pa_damprob[LIFESUP] = 30;	/* life support		 3.0% */
	Param.pa_damprob[SINS] = 20;	/* navigation system	 2.0% */
	Param.pa_damprob[CLOAK] = 50;	/* cloaking device	 5.0% */
	Param.pa_damprob[XPORTER] = 80;	/* transporter		 8.0% */
	/* check to see that I didn't blow it */
	for (i = j = 0; i < NDEV; i++)
		j += Param.pa_damprob[i];
	if (j != 1000)
		syserr("Device probabilities sum to %d", j);
	Param.pa_dockfac = 0.5;
	Param.pa_regenfac = (5 - Game.skill) * 0.05;
	if (Param.pa_regenfac < 0.0)
		Param.pa_regenfac = 0.0;
	Param.pa_warptime = 10;
	Param.pa_stopengy = 50;
	Param.pa_shupengy = 40;
	i = Game.skill;
	Param.pa_klingpwr = 100 + 150 * i;
	if (i >= 6)
		Param.pa_klingpwr += 150;
	Param.pa_phasfac = 0.8;
	Param.pa_hitfac = 0.5;
	Param.pa_klingcrew = 200;
	Param.pa_srndrprob = 0.0035;
	Param.pa_moveprob[KM_OB] = 45;
	Param.pa_movefac[KM_OB] = .09;
	Param.pa_moveprob[KM_OA] = 40;
	Param.pa_movefac[KM_OA] = -0.05;
	Param.pa_moveprob[KM_EB] = 40;
	Param.pa_movefac[KM_EB] = 0.075;
	Param.pa_moveprob[KM_EA] = 25 + 5 * Game.skill;
	Param.pa_movefac[KM_EA] = -0.06 * Game.skill;
	Param.pa_moveprob[KM_LB] = 0;
	Param.pa_movefac[KM_LB] = 0.0;
	Param.pa_moveprob[KM_LA] = 10 + 10 * Game.skill;
	Param.pa_movefac[KM_LA] = 0.25;
	Param.pa_eventdly[E_SNOVA] = 0.5;
	Param.pa_eventdly[E_LRTB] = 25.0;
	Param.pa_eventdly[E_KATSB] = 1.0;
	Param.pa_eventdly[E_KDESB] = 3.0;
	Param.pa_eventdly[E_ISSUE] = 1.0;
	Param.pa_eventdly[E_SNAP] = 0.5;
	Param.pa_eventdly[E_ENSLV] = 0.5;
	Param.pa_eventdly[E_REPRO] = 2.0;
	Param.pa_navigcrud[0] = 1.50;
	Param.pa_navigcrud[1] = 0.75;
	Param.pa_cloakenergy = 1000;
	Param.pa_energylow = 1000;
	for (i = 0; i < MAXEVENTS; i++) {
		e = &Event[i];
		e->date = TOOLARGE;
		e->evcode = 0;
	}
	xsched(E_SNOVA, 1, 0, 0, 0);
	xsched(E_LRTB, Param.pa_klings, 0, 0, 0);
	xsched(E_KATSB, 1, 0, 0, 0);
	xsched(E_ISSUE, 1, 0, 0, 0);
	xsched(E_SNAP, 1, 0, 0, 0);
	Ship.sectx = ranf(NSECTS);
	Ship.secty = ranf(NSECTS);
	Game.killk = Game.kills = Game.killb = 0;
	Game.deaths = Game.negenbar = 0;
	Game.captives = 0;
	Game.killinhab = 0;
	Game.helps = 0;
	Game.killed = 0;
	Game.snap = 0;
	Move.mv_endgame = 0;

	if (trekdebug)
		fprintf(stderr, "setup: %d bases %d klingons\n", Param.pa_bases, Param.pa_klings);
	/* setup stars */
	for (i = 0; i < NQUADS; i++) {
		for (j = 0; j < NQUADS; j++) {
			q = &Quad[i][j];
			q->klings = q->bases = 0;
			q->scanned = -1;
			q->stars = ranf(9) + 1;
			q->holes = ranf(3) - q->stars / 5;
			q->qsystemname = 0;
		}
	}

	/* select inhabited starsystems */
	for (d = 1; d < NINHAB; d++) {
		do {
			i = ranf(NQUADS);
			j = ranf(NQUADS);
			q = &Quad[i][j];
		} while (q->qsystemname);
		q->qsystemname = d;
	}

	if (trekdebug)
		fprintf(stderr, "setup: stars and systems placed\n");
	/* position starbases */
	for (i = 0; i < Param.pa_bases; i++) {
		while (1) {
			ix = ranf(NQUADS);
			iy = ranf(NQUADS);
			q = &Quad[ix][iy];
			if (q->bases > 0)
				continue;
			break;
		}
		q->bases = 1;
		Now.nw_base[i].x = ix;
		Now.nw_base[i].y = iy;
		q->scanned = 1001;
		/* start the Enterprise near starbase */
		if (i == 0) {
			Ship.quadx = ix;
			Ship.quady = iy;
		}
	}

	if (trekdebug)
		fprintf(stderr, "setup: starbases placed\n");
	/* position klingons */
	for (i = Param.pa_klings; i > 0; ) {
		klump = ranf(4) + 1;
		if (klump > i)
			klump = i;
		while (1) {
			ix = ranf(NQUADS);
			iy = ranf(NQUADS);
			q = &Quad[ix][iy];
			if (q->klings + klump > MAXKLQUAD)
				continue;
			q->klings += klump;
			i -= klump;
			break;
		}
	}

	if (trekdebug)
		fprintf(stderr, "setup: klingons placed\n");
	/* initialize this quadrant */
	printf("%d Klingons\n%d starbase", Param.pa_klings, Param.pa_bases);
	if (Param.pa_bases > 1)
		printf("s");
	printf(" at %d,%d", Now.nw_base[0].x, Now.nw_base[0].y);
	for (i = 1; i < Param.pa_bases; i++)
		printf(", %d,%d", Now.nw_base[i].x, Now.nw_base[i].y);
	printf("\nIt takes %d units to kill a Klingon\n", Param.pa_klingpwr);
	Move.mv_free = 0;
	initquad(0);
	srscan(1);
	attack(0);
}

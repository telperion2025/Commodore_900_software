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
 *	@(#)trek.h	8.1 (Berkeley) 5/31/93
 * $DragonFly: src/games/trek/trek.h,v 1.2 2006/09/07 21:19:44 pavalos Exp $
 */

#include <math.h>
#include <setjmp.h>
#include <c900.h>	/* was <stdbool.h> */
#include <stdio.h>
/*
**  Global Declarations
**
**	Virtually all non-local variable declarations are made in this
**	file.  Exceptions are those things which are initialized, which
**	are defined in "externs.c", and things which are local to one
**	program file.
**
**	So far as I know, nothing in here must be preinitialized to
**	zero.
**
**	You may have problems from the loader if you move this to a
**	different machine.  These things actually get allocated in each
**	source file, which UNIX allows; however, you may (on other
**	systems) have to change everything in here to be "extern" and
**	actually allocate stuff in "externs.c"
*/

extern	jmp_buf	env;
/*********************  GALAXY  **************************/

/* galactic parameters */
#define NSECTS		10	/* dimensions of quadrant in sectors */
#define NQUADS		8	/* dimension of galazy in quadrants */
#define NINHAB		32	/* number of quadrants which are inhabited */

/* definition for each quadrant */
struct quad {
	char	bases;		/* number of bases in this quadrant */
	char	klings;		/* number of Klingons in this quadrant */
	char	holes;		/* number of black holes in this quadrant */
	int	scanned;	/* star chart entry (see below) */
	char	stars;		/* number of stars in this quadrant */
	char	qsystemname;	/* starsystem name (see below) */
};

#define Q_DISTRESSED	0200
#define Q_SYSTEM	077

/*
 *  systemname conventions:
 *	1 -> NINHAB	index into Systemname table for live system.
 *	+ Q_DISTRESSED	distressed starsystem -- systemname & Q_SYSTEM
 *			is the index into the Event table which will
 *			have the system name
 *	0		dead or nonexistent starsystem
 *
 *  starchart ("scanned") conventions:
 *	0 -> 999	taken as is
 *	-1		not yet scanned ("...")
 *	1000		supernova ("///")
 *	1001		starbase + ??? (".1.")
 */

/* ascii names of systems */
extern const char	*Systemname[NINHAB];

/* quadrant definition */
struct quad	Quad[NQUADS][NQUADS];

/* defines for sector map  (below) */
#define EMPTY		'.'
#define STAR		'*'
#define BASE		'#'
#define ENTERPRISE	'E'
#define QUEENE		'Q'
#define KLINGON		'K'
#define INHABIT		'@'
#define HOLE		' '

/* current sector map */
char	Sect[NSECTS][NSECTS];


/************************ DEVICES ******************************/

#define	NDEV		16	/* max number of devices */

/* device tokens */
#define WARP		0	/* warp engines */
#define SRSCAN		1	/* short range scanners */
#define LRSCAN		2	/* long range scanners */
#define PHASER		3	/* phaser control */
#define TORPED		4	/* photon torpedo control */
#define IMPULSE		5	/* impulse engines */
#define SHIELD		6	/* shield control */
#define COMPUTER	7	/* on board computer */
#define SSRADIO		8	/* subspace radio */
#define LIFESUP		9	/* life support systems */
#define SINS		10	/* Space Inertial Navigation System */
#define CLOAK		11	/* cloaking device */
#define XPORTER		12	/* transporter */
#define SHUTTLE		13	/* shuttlecraft */

/* device names */
struct device {
	const char	*name;		/* device name */
	const char	*person;	/* the person who fixes it */
};

extern struct device	Device[NDEV];

/***************************  EVENTS  ****************************/

#define	NEVENTS		12	/* number of different event types */

#define E_LRTB		1	/* long range tractor beam */
#define E_KATSB		2	/* Klingon attacks starbase */
#define E_KDESB		3	/* Klingon destroys starbase */
#define E_ISSUE		4	/* distress call is issued */
#define E_ENSLV		5	/* Klingons enslave a quadrant */
#define E_REPRO		6	/* a Klingon is reproduced */
#define E_FIXDV		7	/* fix a device */
#define E_ATTACK	8	/* Klingon attack during rest period */
#define E_SNAP		9	/* take a snapshot for time warp */
#define E_SNOVA		10	/* supernova occurs */

#define E_GHOST		0100	/* ghost of a distress call if ssradio out */
#define E_HIDDEN	0200	/* event that is unreportable because ssradio out */
#define E_EVENT		077	/* mask to get event code */

struct event {
	short	x, y;			/* coordinates */
	double	date;			/* trap stardate */
	char	evcode;			/* event type */
	short	systemname;		/* starsystem name */
};

/*
 * systemname conventions:
 *	1 -> NINHAB	index into Systemname table for reported distress calls
 *
 * evcode conventions:
 *	1 -> NEVENTS-1	event type
 *	+ E_HIDDEN	unreported (SSradio out)
 *	+ E_GHOST	actually already expired
 *	0		unallocated
 */

/* max number of concurrently pending events */
#define MAXEVENTS	25

/* dynamic event list; one entry per pending event */
struct event	Event[MAXEVENTS];

/*****************************  KLINGONS  *******************************/

struct kling {
	short	x, y;		/* coordinates */
	int	power;		/* power left */
	double	dist;		/* distance to Enterprise */
	double	avgdist;	/* average over this move */
	char	srndreq;	/* set if surrender has been requested */
};

#define MAXKLQUAD	9	/* maximum klingons per quadrant */

/********************** MISCELLANEOUS ***************************/

/* condition codes */
#define GREEN		0
#define DOCKED		1
#define YELLOW		2
#define RED		3

/* starbase coordinates */
#define MAXBASES	9	/* maximum number of starbases in galaxy */

/*  distress calls  */
#define MAXDISTR	5	/* maximum concurrent distress calls */

/* phaser banks */
#define NBANKS		6	/* number of phaser banks */

struct xy {
	short	x, y;		/* coordinates */
};


/*
 *	note that much of the stuff in the following structs CAN NOT
 *	be moved around!!!!
 */


/* information regarding the state of the starship */
struct Ship_struct {
	double	warp;		/* warp factor */
	double	warp2;		/* warp factor squared */
	double	warp3;		/* warp factor cubed */
	char	shldup;		/* shield up flag */
	char	cloaked;	/* set if cloaking device on */
	int	energy;		/* starship's energy */
	int	shield;		/* energy in shields */
	double	reserves;	/* life support reserves */
	int	crew;		/* ship's complement */
	int	brigfree;	/* space left in brig */
	char	torped;		/* torpedoes */
	char	cloakgood;	/* set if we have moved */
	int	quadx;		/* quadrant x coord */
	int	quady;		/* quadrant y coord */
	int	sectx;		/* sector x coord */
	int	secty;		/* sector y coord */
	short	cond;		/* condition code */
	/* sinsbad is set if SINS is working but not calibrated */
	char	sinsbad;	/* Space Inertial Navigation System condition */
	const char *shipname;	/* name of current starship */
	char	ship;		/* current starship */
	int	distressed;	/* number of distress calls */
};
struct Ship_struct Ship;


/* game related information, mostly scoring */
struct Game_struct {
	int	killk;		/* number of klingons killed */
	int	deaths;		/* number of deaths onboard Enterprise */
	char	negenbar;	/* number of hits on negative energy barrier */
	char	killb;		/* number of starbases killed */
	int	kills;		/* number of stars killed */
	char	skill;		/* skill rating of player */
	char	length;		/* length of game */
	char	killed;		/* set if you were killed */
	char	killinhab;	/* number of inhabited starsystems killed */
	char	tourn;		/* set if a tournament game */
	char	passwd[15];	/* game password */
	char	snap;		/* set if snapshot taken */
	char	helps;		/* number of help calls */
	int	captives;	/* total number of captives taken */
};
struct Game_struct Game;

/* per move information */
struct Move_struct {
	char	mv_free;		/* set if a move is free */
	char	mv_endgame;	/* end of game flag */
	char	mv_shldchg;	/* set if shields changed this move */
	char	mv_newquad;	/* set if just entered this quadrant */
	char	mv_resting;	/* set if this move is a rest */
	double	mv_time;		/* time used this move */
};
struct Move_struct Move;

/* parametric information */
struct Param_struct {
	char	pa_bases;		/* number of starbases */
	char	pa_klings;		/* number of klingons */
	double	pa_date;		/* stardate */
	double	pa_time;		/* time left */
	double	pa_resource;	/* Federation resources */
	int	pa_energy;		/* starship's energy */
	int	pa_shield;		/* energy in shields */
	double	pa_reserves;	/* life support reserves */
	int	pa_crew;		/* size of ship's complement */
	int	pa_brigfree;	/* max possible number of captives */
	char	pa_torped;		/* photon torpedos */
	double	pa_damfac[NDEV];	/* damage factor */
	double	pa_dockfac;	/* docked repair time factor */
	double	pa_regenfac;	/* regeneration factor */
	int	pa_stopengy;	/* energy to do emergency stop */
	int	pa_shupengy;	/* energy to put up shields */
	int	pa_klingpwr;	/* Klingon initial power */
	int	pa_warptime;	/* time chewer multiplier */
	double	pa_phasfac;	/* Klingon phaser power eater factor */
	char	pa_moveprob[6];	/* probability that a Klingon moves */
	double	pa_movefac[6];	/* Klingon move distance multiplier */
	double	pa_eventdly[NEVENTS];	/* event time multipliers */
	double	pa_navigcrud[2];	/* navigation crudup factor */
	int	pa_cloakenergy;	/* cloaking device energy per stardate */
	double	pa_damprob[NDEV];	/* damage probability */
	double	pa_hitfac;		/* Klingon attack factor */
	int	pa_klingcrew;	/* number of Klingons in a crew */
	double	pa_srndrprob;	/* surrender probability */
	int	pa_energylow;	/* low energy mark (cond YELLOW) */
};
struct Param_struct Param;

/* Sum of damage probabilities must add to 1000 */

/* other information kept in a snapshot */
struct Now_struct {
	short	nw_bases;		/* number of starbases */
	char	nw_klings;		/* number of klingons */
	double	nw_date;		/* stardate */
	double	nw_time;		/* time left */
	double	nw_resource;	/* Federation resources */
	char	nw_distressed;	/* number of currently distressed quadrants */
	struct event	*nw_eventptr[NEVENTS];	/* pointer to event structs */
	struct xy	nw_base[MAXBASES];		/* locations of starbases */
};
struct Now_struct Now;

/* Other stuff, not dumped in a snapshot */
struct Etc_struct {
	struct kling klingon[MAXKLQUAD];/* sorted Klingon list */
	int		nkling;		/* number of Klingons in this sector */
					/* < 0 means automatic override mode */
	struct xy	starbase;	/* starbase in current quadrant */
	char		snapshot[sizeof Quad + sizeof Event + sizeof Now];
					/* snapshot for time warp */
	char		statreport;	/* set to get a status report on a srscan */
};
struct Etc_struct Etc;

/*
 *	eventptr is a pointer to the event[] entry of the last
 *	scheduled event of each type.  Zero if no such event scheduled.
 */

/* Klingon move indicies */
#define KM_OB		0	/* Old quadrant, Before attack */
#define KM_OA		1	/* Old quadrant, After attack */
#define KM_EB		2	/* Enter quadrant, Before attack */
#define KM_EA		3	/* Enter quadrant, After attack */
#define KM_LB		4	/* Leave quadrant, Before attack */
#define KM_LA		5	/* Leave quadrant, After attack */

/* you lose codes */
#define L_NOTIME	1	/* ran out of time */
#define L_NOENGY	2	/* ran out of energy */
#define L_DSTRYD	3	/* destroyed by a Klingon */
#define L_NEGENB	4	/* ran into the negative energy barrier */
#define L_SUICID	5	/* destroyed in a nova */
#define L_SNOVA		6	/* destroyed in a supernova */
#define L_NOLIFE	7	/* life support died (so did you) */
#define L_NOHELP	8	/* you could not be rematerialized */
#define L_TOOFAST	9	/* pretty stupid going at warp 10 */
#define L_STAR		10	/* ran into a star */
#define L_DSTRCT	11	/* self destructed */
#define L_CAPTURED	12	/* captured by Klingons */
#define L_NOCREW	13	/* you ran out of crew */

/******************  COMPILE OPTIONS  ***********************/

/* Trace info */
/* Coherent port: xTRACE is off - its printfs put the text over 64K */
/* #define xTRACE		1 */
int	Trace;

#define TOOLARGE	(1e50)	/* FIXME, make this DBL_MAX/2 for portability */

/* external function definitions */
void	abandon __P((int));
void	attack __P((int));
void	autover __P((void));
void	capture __P((int));
int	cgetc __P((int));
bool	check_out __P((int));
void	checkcond __P((void));
void	compkldist __P((int));
void	computer __P((int));
void	damage __P((int, double));
bool	damaged __P((int));
void	dcrept __P((int));
void	destruct __P((int));
void	dock __P((int));
void	undock __P((int));
void	dumpgame __P((int));
bool	restartgame __P((void));
void	dumpme __P((int));
int	dumpssradio __P((void));
void	events __P((int));
bool	getcodi __P((int *, double *));
void	help __P((int));
void	impulse __P((int));
void	initquad __P((int));
void	sector __P((int *, int *));
void	killk __P((int, int));
void	killb __P((int, int));
void	kills __P((int, int, int));
void	killd __P((int, int, int));
void	klmove __P((int));
void	lose __P((int));
void	lrscan __P((int));
double	move __P((int, int, double, double));
void	nova __P((int, int));
void	out __P((int));
void	phaser __P((int));
void	play __P((void));
void	ram __P((int, int));
int	ranf __P((int));
double	franf __P((void));
void	rest __P((int));
struct event	*schedule __P((int, double, int, int, int));
void	reschedule __P((struct event *, double));
void	unschedule __P((struct event *));
struct event	*xsched __P((int, int, int, int, int));
void	xresched __P((struct event *, int, int));
long	score __P((void));
void	setup __P((void));
void	setwarp __P((int));
void	shield __P((int));
void	snova __P((int, int));
void	srscan __P((int));
const char	*systemname __P((struct quad *));
void	torped __P((int));
char	*bmove __P((const char *, char *, int));
bool	sequal __P((const char *, const char *));
void	syserr() ;
void	visual __P((int));
void	warp __P((int, int, double));
void	dowarp __P((int));
void	win __P((void));

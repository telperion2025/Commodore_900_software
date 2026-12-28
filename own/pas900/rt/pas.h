/*
 * pas.h - the pas900 runtime interface, included by every translated
 * program (installed as /usr/include/pas.h on the C900).
 * MIT licence, (c) 2026 Andrew Christison.
 */
#include <stdio.h>

struct pfile {			/* a Pascal text file */
	FILE *fp;
	int la;			/* look-ahead character, -2 = none */
	char mode;		/* 0 closed, 'r' or 'w' */
	char name[64];
};
struct pset {			/* set of 0..255 */
	unsigned char b[32];
};

extern struct pfile ps_in, ps_out;  /* input and output */
extern long ps_x;  /* holds the x of "x in [...]" */
extern short ps_argc;  /* paramcount */

/* K&R C takes a function that it does not know to return an int. All those
 * that return something else must be declared here.
 */
unsigned char *ps_cat(), *ps_chs(), *ps_copy(), *ps_upstr(), *ps_argv();
unsigned char *ps_sret(), *ps_itostr(), *ps_rtostr();
struct pset ps_sempty(), ps_sadd(), ps_srange(), ps_sunion(), ps_sdiff();
struct pset ps_sinter();
double ps_rabs(), ps_rsqr(), ps_frac(), ps_int(), ps_rrandom(), ps_rreal();
double ps_rval();
long ps_labs(), ps_lsqr(), ps_trunc(), ps_round(), ps_lmod(), ps_lshr();
long ps_random(), ps_rlong(), ps_lval();
char *ps_new();
double sqrt(), sin(), cos(), atan(), exp(), log();

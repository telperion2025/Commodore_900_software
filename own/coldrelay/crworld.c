/*
 * crworld.c - Cold Relay: things that move. Doors are sectors whose
 * ceiling rises from their floor; lifts are sectors whose floor
 * travels between two heights. Both are started with the use key and
 * go back on their own after a wait. The renderer needs nothing new:
 * a closed door is a portal with no opening.
 */

#include "cr.h"

#define DSPEED  8       /* units per frame */
#define LSPEED  4
#define WAIT    4L      /* seconds a door stays open / a lift waits */
#define USEDIST 96      /* how close the use key reaches */

/* mover states */
#define REST    0       /* at its start: door shut, lift at start */
#define GO      1       /* moving to the far end */
#define HOLD    2       /* waiting at the far end */
#define BACK    3       /* returning */

static int mstate[MAXMOV];
static long mwhen[MAXMOV];      /* when a HOLD ends (time(), seconds) */

long time();

/* the far-end height a mover heads for, and where its start is */
static int
mfar(m)
int m;
{
	return mkind[m] == 'd' ? mopen[m] : mhigh[m];
}

static int
mnear(m)
int m;
{
	return mkind[m] == 'd' ? sfloor[msect[m]] : mlow[m];
}

/* the moving surface of mover m */
static int *
msurf(m)
int m;
{
	return mkind[m] == 'd' ? &sceil[msect[m]] : &sfloor[msect[m]];
}

/* a door does not shut on the player standing in it */
static int
blocked(m)
int m;
{
	return mkind[m] == 'd' && ps == msect[m];
}

/* step v toward t by at most d */
static int
toward(v, t, d)
int v, t, d;
{
	if (v < t)
		return v + d < t ? v + d : t;
	return v - d > t ? v - d : t;
}

/* one frame of every mover; nonzero while any is busy */
int
wtick()
{
	int m, *v, t, busy, sp;

	busy = 0;
	for (m = 0; m < nmov; m++) {
		if (mstate[m] == REST)
			continue;
		busy = 1;
		v = msurf(m);
		sp = mkind[m] == 'd' ? DSPEED : LSPEED;
		switch (mstate[m]) {
		case GO:
			t = mfar(m);
			*v = toward(*v, t, sp);
			if (*v == t) {
				mstate[m] = HOLD;
				mwhen[m] = time((long *)0) + WAIT;
			}
			break;
		case HOLD:
			if (time((long *)0) >= mwhen[m] && !blocked(m))
				mstate[m] = BACK;
			break;
		case BACK:
			t = mnear(m);
			*v = toward(*v, t, sp);
			if (*v == t)
				mstate[m] = REST;
			break;
		}
	}
	/* a lift carries whoever stands on it */
	pz = sfloor[ps] + EYE;
	return busy;
}

/* distance from the player to the middle of wall w, roughly */
static int
wdist(w)
int w;
{
	int dx, dy;

	dx = (vx[wv1[w]] + vx[wv2[w]]) / 2 - px;
	dy = (vy[wv1[w]] + vy[wv2[w]]) / 2 - py;
	if (dx < 0)
		dx = -dx;
	if (dy < 0)
		dy = -dy;
	return dx > dy ? dx + dy / 2 : dy + dx / 2;
}

static void
start(m)
int m;
{
	if (mstate[m] == REST || mstate[m] == BACK)
		mstate[m] = GO;
}

/*
 * The use key: a mover the player stands in, or one behind a wall of
 * the player's sector within reach.
 */
void
wuse()
{
	int m, w, wend;

	for (m = 0; m < nmov; m++)
		if (msect[m] == ps) {
			start(m);
			return;
		}
	w = swall0[ps];
	wend = w + snwall[ps];
	for (; w < wend; w++) {
		if (wnext[w] < 0 || wdist(w) > USEDIST)
			continue;
		for (m = 0; m < nmov; m++)
			if (msect[m] == wnext[w]) {
				start(m);
				return;
			}
	}
}

int write();

/* text without stdio (whose printf family costs some 4K of the 64K):
   cps appends a string, cpi/cpl a number, cout writes b up to p */
char *
cps(p, s)
char *p, *s;
{
	while (*s)
		*p++ = *s++;
	return p;
}

char *
cpl(p, n)
char *p;
long n;
{
	char t[12];
	int i;

	if (n < 0) {
		*p++ = '-';
		n = -n;
	}
	i = 0;
	do {
		t[i++] = '0' + (int)(n % 10);
		n /= 10;
	} while (n != 0);
	while (i)
		*p++ = t[--i];
	return p;
}

char *
cpi(p, n)
char *p;
int n;
{
	return cpl(p, (long)n);
}

void
cout(b, p)
char *b, *p;
{
	write(1, b, p - b);
}

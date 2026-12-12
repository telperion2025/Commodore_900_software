/*
 * actor.c - enemies, pickups, shooting, the weapon in hand.
 */
#include "ray.h"
#include "trig.h"

int nact;
int ax[MAXACT], ay[MAXACT], akind[MAXACT], ast[MAXACT];
int ahp[MAXACT], atm[MAXACT];

/* enemy states */
#define S_IDLE	0
#define S_CHASE	1
#define S_SHOOT	2
#define S_PAIN	3
#define S_DEAD	4

extern int sprbase[];		/* data.c: first image of each kind */

static int sprite();
static int frame;
static int flash;		/* frames of muzzle flash left */
static int hurtfl;		/* frames of the hurt border left */
static unsigned seed = 12345;

int rnd(n)
int n;
{
	seed = seed * 25173 + 13849;
	return (int)((seed >> 4) % n);
}

static int iabs(v)
int v;
{
	return v < 0 ? -v : v;
}

/* rough distance, 8.8 */
static int dist(dx, dy)
int dx, dy;
{
	dx = iabs(dx);
	dy = iabs(dy);
	return dx > dy ? dx + (dy >> 1) : dy + (dx >> 1);
}

/* clear line of sight between two points? */
static int los(x0, y0, x1, y1)
int x0, y0, x1, y1;
{
	int n, i, sx, sy;

	n = dist(x1 - x0, y1 - y0) / 64 + 1;
	sx = (x1 - x0) / n;
	sy = (y1 - y0) / n;
	for (i = 1; i < n; i++) {
		x0 += sx;
		y0 += sy;
		if (!passable(x0 >> 8, y0 >> 8))
			return 0;
	}
	return 1;
}

int addactor(kind, x, y)
int kind, x, y;
{
	if (nact >= MAXACT)
		return;
	akind[nact] = kind;
	ax[nact] = x;
	ay[nact] = y;
	ast[nact] = S_IDLE;
	ahp[nact] = kind == K_RUSH ? 20 : kind == K_TURRET ? 30 :
		kind == K_WARDEN ? 70 : 1;
	atm[nact] = rnd(8);
	nact++;
}

int actorin(c)
int c;
{
	int i;

	for (i = 0; i < nact; i++)
		if (akind[i] < K_HEALTH && ast[i] != S_DEAD &&
		    (ay[i] >> 8) * MAPW + (ax[i] >> 8) == c)
			return 1;
	return 0;
}

static hurtplayer(n)
int n;
{
	health -= n;
	hurtfl = 2;
	if (health < 0)
		health = 0;
	message("HIT");
	hudsay();
}

/* move actor i toward the player */
static chase(i, speed)
int i, speed;
{
	int dx, dy, d, mx, my, c;

	dx = px - ax[i];
	dy = py - ay[i];
	d = dist(dx, dy);
	if (d < 160)
		return;
	mx = (int)(((long)dx * speed) / d);
	my = (int)(((long)dy * speed) / d);
	/* walk into a shut door: open it */
	c = ((ay[i] + my * 4) >> 8) * MAPW + ((ax[i] + mx * 4) >> 8);
	if (map[c] == C_DOOR && doorpos[c] < 255)
		dooract(c, 1);
	if (!blocked(ax[i] + mx, ay[i], 64))
		ax[i] += mx;
	if (!blocked(ax[i], ay[i] + my, 64))
		ay[i] += my;
}

/* one game tick for every actor; also builds the sprite list */
actors()
{
	int i, k, d, see, hit;

	frame++;
	nspr = 0;
	for (i = 0; i < nact; i++) {
		k = akind[i];
		if (k < 0)
			continue;
		if (k < K_HEALTH && ast[i] != S_DEAD) {
			d = dist(px - ax[i], py - ay[i]);
			see = d < 12 * 256 && ((frame + i) & 1) == 0 ?
				los(ax[i], ay[i], px, py) : -1;
			if (atm[i] > 0)
				atm[i]--;
			switch (ast[i]) {
			case S_IDLE:
				if (see == 1)
					ast[i] = S_CHASE;
				break;
			case S_PAIN:
				if (atm[i] == 0)
					ast[i] = S_CHASE;
				break;
			case S_SHOOT:
				if (atm[i] == 0) {
					ast[i] = S_CHASE;
					atm[i] = 4 + rnd(6);
				}
				break;
			case S_CHASE:
				if (k == K_RUSH) {
					if (d < 300) {
						if (atm[i] == 0) {
							hurtplayer(6 + rnd(7));
							ast[i] = S_SHOOT;
							atm[i] = 2;
						}
					} else
						chase(i, 48);
				} else {
					if (see == 1 && atm[i] == 0 && d < 10 * 256) {
						/* ranged: closer is likelier */
						hit = 90 - (d >> 5);
						if (rnd(100) < hit)
							hurtplayer(k == K_WARDEN ?
							    8 + rnd(9) : 4 + rnd(7));
						ast[i] = S_SHOOT;
						atm[i] = 2;
					} else if (k == K_WARDEN)
						chase(i, 28);
				}
				break;
			}
		}
		if (nspr < MAXSPR) {
			sprx[nspr] = ax[i];
			spry[nspr] = ay[i];
			sprimg[nspr] = sprite(i);
			nspr++;
		}
	}
	if (flash > 0)
		flash--;
}

/* which image actor i shows now */
static int sprite(i)
int i;
{
	int b;

	b = sprbase[akind[i]];
	if (akind[i] >= K_HEALTH)
		return b;
	switch (ast[i]) {
	case S_SHOOT:
		return b + 2;
	case S_PAIN:
		return b + 2;
	case S_DEAD:
		return b + 3;
	}
	if (akind[i] == K_TURRET)
		return b;
	return b + ((frame >> 1) & 1);
}

/* walk over pickups */
pickup()
{
	int i, k;

	for (i = 0; i < nact; i++) {
		k = akind[i];
		if (k < K_HEALTH)
			continue;
		if (dist(px - ax[i], py - ay[i]) > 140)
			continue;
		if (k == K_HEALTH) {
			if (health >= 100)
				continue;
			health += 25;
			if (health > 100)
				health = 100;
			message("PATCHED UP");
		} else if (k == K_AMMO) {
			ammo += 8;
			message("CHARGES");
		} else if (k == K_KEY) {
			keys++;
			message("KEY");
		} else {
			score += 100;
			message("TREASURE");
		}
		akind[i] = -1;
		hudsay();
	}
}

/* hitscan straight down the middle of the view */
fire()
{
	int i, best, bd, sx, sy, depth, lat, dmg;

	if (weapon == 1) {
		if (ammo <= 0) {
			weapon = 0;
			hudsay();
			return;
		}
		ammo--;
		hudsay();
	}
	flash = 2;
	best = -1;
	bd = zbuf[NRAY / 2];
	for (i = 0; i < nact; i++) {
		if (akind[i] < 0 || akind[i] >= K_HEALTH || ast[i] == S_DEAD)
			continue;
		sx = ax[i] - px;
		sy = ay[i] - py;
		depth = (int)(((long)COS(pang) * sx + (long)SIN(pang) * sy) >> 14);
		if (depth <= 0 || depth >= bd)
			continue;
		lat = (int)(((long)COS(pang) * sy - (long)SIN(pang) * sx) >> 14);
		if (iabs(lat) > 90)
			continue;
		best = i;
		bd = depth;
	}
	/* the noise wakes everyone who can see you */
	for (i = 0; i < nact; i++)
		if (akind[i] >= 0 && akind[i] < K_HEALTH && ast[i] == S_IDLE &&
		    los(ax[i], ay[i], px, py))
			ast[i] = S_CHASE;
	if (best < 0)
		return;
	dmg = weapon == 1 ? 30 + rnd(20) : 8 + rnd(8);
	if (bd > 6 * 256)
		dmg >>= 1;
	ahp[best] -= dmg;
	if (ahp[best] <= 0) {
		ast[best] = S_DEAD;
		score += akind[best] == K_WARDEN ? 500 : 100;
		hudsay();
	} else {
		ast[best] = S_PAIN;
		atm[best] = 1;
	}
}

/*
 * The weapon in hand, drawn into the bottom middle of the view:
 * 64x40, mask and bits made by art/gen.py.
 */
extern unsigned char wmask[4][40][8], wbits[4][40][8];

#ifndef NOASM
/* the weapon as a list of the bytes it touches (about 120 of the 320),
 * for wpnops() in blit.s: fb offset, ~mask, bits */
#define MAXWOP	136
static int wopn[4], wopo[4][MAXWOP];
static unsigned char wopm[4][MAXWOP], wopb[4][MAXWOP];
static int wsetn[4], wseto[4][MAXWOP];	/* opaque bytes: a plain store */
static unsigned char wsetb[4][MAXWOP];
#endif

wpninit()
{
#ifndef NOASM
	int f, y, x, n;

	int o, k;

	for (f = 0; f < 4; f++) {
		n = k = 0;
		for (y = 0; y < 40; y++)
			for (x = 0; x < 8; x++) {
				o = (VH - 40 + y) * FBP + SCR_X + VWB / 2 - 4 + x;
				if (wmask[f][y][x] == 0xFF && k < MAXWOP) {
					wseto[f][k] = o;
					wsetb[f][k] = wbits[f][y][x];
					k++;
				} else if ((wmask[f][y][x] || wbits[f][y][x]) &&
				    n < MAXWOP) {
					wopo[f][n] = o;
					wopm[f][n] = ~wmask[f][y][x];
					wopb[f][n] = wbits[f][y][x];
					n++;
				}
			}
		wopn[f] = n;
		wsetn[f] = k;
	}
#endif
}

drawweapon()
{
	int y, x, f, v;
	register unsigned char *p, *m;
	register unsigned char *b;

	if (hurtfl > 0) {
		/* a dithered border round the view when you are hit */
		hurtfl--;
		for (y = 0; y < VH; y++) {
			p = &fb[y][SCR_X];
			v = (y & 1) ? 0x55 : 0xAA;
			if (y < 6 || y >= VH - 6)
				for (x = 0; x < VWB; x++)
					p[x] = v;
			else {
				p[0] = v;
				p[VWB - 1] = v;
			}
		}
	}
	f = 2 * weapon + (flash > 0);
#ifdef NOASM
	for (y = 0; y < 40; y++) {
		p = &fb[VH - 40 + y][SCR_X + VWB / 2 - 4];
		m = wmask[f][y];
		b = wbits[f][y];
		for (x = 0; x < 8; x++) {
			*p = (*p & ~*m) | *b;
			p++;
			m++;
			b++;
		}
	}
#else
	wpnops(wopn[f], wopo[f], wopm[f], wopb[f]);
	wpnset(wsetn[f], wseto[f], wsetb[f]);
#endif
}

/*
 * crthing.c - Cold Relay: things in the world (the maintenance
 * machines that hunt the player, and pickups), the player's tools and
 * health, and drawing things into the view.
 *
 * Drawing: a portal renderer draws front to back, so a thing cannot
 * simply be drawn over the walls. When the walk enters a sector that
 * holds things, snap() keeps that visit's window (ytop/ybot over its
 * columns); after the walls, thdraw() draws the visits back to front
 * and each visit's things far to near, every column clipped to the
 * window its sector was seen through. Anything nearer than the thing
 * is outside that window; anything beyond it is overdrawn.
 *
 * The world advances one tick per frame in play (thtick), and one per
 * key in the test mode the CI harness uses, so its tour is repeatable.
 */
#include "cr.h"
#include "crspr.h"

#define MAXTH   32
#define MAXSNAP 6
#define MAXSECT 64

/* kinds: the two machines, then the pickups */
#define K_CRAWL 0
#define K_WARD  1
#define K_RIV   2
#define K_CEL   3
#define K_PAT   4
#define ISFOE(k) ((k) <= K_WARD)

/* states */
#define S_IDLE  0       /* waiting; wakes on sight or on noise */
#define S_CHASE 1
#define S_ATK   2       /* attack picture showing */
#define S_PAIN  3
#define S_DEAD  4       /* a wreck: drawn, not solid */
#define S_GONE  5       /* a pickup taken */

static int kwid[] = { 48, 32, 24, 24, 24 };     /* world width */
static int khgt[] = { 32, 64, 16, 16, 16 };     /* world height */
static int krad[] = { 20, 14, 0, 0, 0 };        /* collision radius */
static int khp[] = { 3, 6, 0, 0, 0 };
static int kspd[] = { 10, 6, 0, 0, 0 };         /* units per tick */
static int kpic[] = { SP_CRW0, SP_WRD0, SP_RIV, SP_CEL, SP_PAT };

/* map placements (crmap.c, from 'e' records) */
extern int nthm, thmk[], thmx[], thmy[], thms[];

int nth;
int thx[MAXTH], thy[MAXTH], ths[MAXTH], thk[MAXTH];
int thhp[MAXTH], thst[MAXTH], thtm[MAXTH], thcd[MAXTH], thnx[MAXTH];
int shead[MAXSECT];             /* first thing in each sector, -1 none */
int aimth;                      /* the foe under the view centre, -1 */

/* the player */
int php, prv, pcl, pwep, pcd, pfl, pdead, ptk;
char *pmsg;                     /* status message and its ticks left */
int pmsgt;
int hudchg;                     /* the status strip needs redrawing */

#define PMAX    100
#define RIVMAX  99
#define CELMAX  40

static unsigned rs = 12345;
static int
rnd()
{
	rs = rs * 25173 + 13849;
	return (rs >> 4) & 0x7FF;
}

static void
say(m)
char *m;
{
	pmsg = m;
	pmsgt = 40;
	hudchg = 1;
}

/* the per-sector lists */
static void
thlink()
{
	int i;

	for (i = 0; i < nsect && i < MAXSECT; i++)
		shead[i] = -1;
	for (i = nth - 1; i >= 0; i--) {
		if (thst[i] == S_GONE) {
			thnx[i] = -1;
			continue;
		}
		thnx[i] = shead[ths[i]];
		shead[ths[i]] = i;
	}
}

void
thinit()
{
	int i;

	nth = nthm < MAXTH ? nthm : MAXTH;
	for (i = 0; i < nth; i++) {
		thk[i] = thmk[i];
		thx[i] = thmx[i];
		thy[i] = thmy[i];
		ths[i] = thms[i];
		thhp[i] = khp[thk[i]];
		thst[i] = S_IDLE;
		thtm[i] = 0;
		thcd[i] = 0;
	}
	thlink();
	php = PMAX;
	prv = 30;
	pcl = 0;
	pwep = 0;
	pcd = pfl = pdead = 0;
	ptk = 0;
	pmsg = "";
	pmsgt = 0;
	hudchg = 1;
	aimth = -1;
	rs = 12345;
}

/* ---------------------------------------------------------- drawing */

int snn;                        /* visits kept this frame (render) */
int snsec[MAXSNAP], snxa[MAXSNAP], snxb[MAXSNAP];
int snt[MAXSNAP][VW], snb[MAXSNAP][VW];

/* the walk enters sector s over columns xa..xb (rloop / rloop_);
   snap_ in crblit.s (block moves) on the C900 */
#ifdef HOST
void
snap(s, xa, xb)
int s, xa, xb;
{
	register int x;

	if (snn >= MAXSNAP)
		return;
	snsec[snn] = s;
	snxa[snn] = xa;
	snxb[snn] = xb;
	for (x = xa; x <= xb; x++) {
		snt[snn][x] = ytop[x];
		snb[snn][x] = ybot[x];
	}
	snn++;
}
#endif

extern long vsn, vcs;
long thtx;                      /* thxz's view-space x */

/*
 * The parameter block of sprrun (globals: the C900 version, sprrun_
 * in crblit.s, reads them by direct address). Picture data spd, sph
 * texels a column and spw columns; spu the 8.8 texel column at view
 * column spxa, stepping by spus; spvs the 8.8 row step; rows spy0 up
 * to (not including) spy1; spt/spb the clip rows a column (spt 0:
 * none); spadj the shade move. sphit: set when view column hw drew.
 */
char *spd;
int sph, spw, spu, spus, spvs, spxa, spxb, spy0, spy1, spadj, sphit;
int *spt, *spb;

#ifdef HOST
/*
 * Columns spxa..spxb of the picture; a texel is shade + 1 (0 is
 * see-through), black stays black and the rest move by spadj within
 * 0..16.
 */
void
sprrun()
{
	register int x, n, v, c, d;
	register char *p, *col;
	int ya, yb;

	sphit = 0;
	for (x = spxa; x <= spxb; x++, spu += spus) {
		ya = spy0;
		yb = spy1;
		if (spt) {
			if (spt[x] > ya)
				ya = spt[x];
			if (spb[x] + 1 < yb)
				yb = spb[x] + 1;
		}
		n = yb - ya;
		if (n <= 0)
			continue;
		c = (unsigned)spu >> 8;
		if (c >= spw)
			c = spw - 1;
		col = spd + c * sph;
		v = (ya - spy0) * spvs;
		p = scr + COL(x) + ya;
		d = 0;
		do {
			c = col[(unsigned)v >> 8];
			if (c) {
				if (--c) {
					c += spadj;
					c = c < 0 ? 0 : (c > 16 ? 16 : c);
				}
				*p = c;
				d++;
			}
			p++;
			v += spvs;
		} while (--n);
		if (d && x == hw)
			sphit = 1;
	}
}
/* a 16 x 16 -> 32 bit product (smul_, one MULT, on the C900) */
long
smul(a, b)
int a, b;
{
	return (long)a * b;
}
/* thing th in view space: z returned, x in thtx (thxz_, four MULTs,
   on the C900) */
long
thxz(th)
int th;
{
	long dx, dy;

	dx = thx[th] - px;
	dy = thy[th] - py;
	thtx = (dx * (int)vsn - dy * (int)vcs) >> 14;
	return (dx * (int)vcs + dy * (int)vsn) >> 14;
}
#else
void sprrun();
long smul();
long thxz();
#endif
long ldv();

/*
 * Picture n over view columns x0..x1-1 and rows y0..y1-1, shades
 * moved by adj, in columns xa..xb, each clipped to rows t[x]..b[x]
 * (t 0: the whole height). th: the thing, for aim and sight. Every
 * step is 8.8 in 16 bits: a picture is at most 32 texels a side.
 */
static void
sprdraw(n, x0, x1, y0, y1, adj, xa, xb, t, b, th)
int n, x0, x1, y0, y1, adj, xa, xb;
int *t, *b;
int th;
{
	int w, h;

	if (x1 <= x0 || y1 <= y0)
		return;
	if (x0 > xa)
		xa = x0;
	if (x1 - 1 < xb)
		xb = x1 - 1;
	if (xa > xb)
		return;
	w = sprw[n];
	h = sprh[n];
	spd = sprdat + sproff[n];
	sph = h;
	spw = w;
	spus = (w << 8) / (x1 - x0);
	spvs = (h << 8) / (y1 - y0);
	spu = (xa - x0) * spus;
	spxa = xa;
	spxb = xb;
	spy1 = y1;
	spt = t;
	spb = b;
	spy0 = y0;		/* t 0 (the tool): y0 >= 0, y1 <= vh */
	spadj = adj;
	sprrun();
	if (sphit && th >= 0)
		aimth = th;
}

/* the picture a thing shows now */
static int
thpic(i)
int i;
{
	int k, st;

	k = thk[i];
	st = thst[i];
	if (k == K_CRAWL || k == K_WARD) {
		if (st == S_DEAD)
			return k == K_CRAWL ? SP_CRWX : SP_WRDX;
		if (st == S_ATK)
			return kpic[k] + 2;
		if (st == S_PAIN)
			return kpic[k] + 3;
		if (st == S_CHASE)
			return kpic[k] + ((ptk >> 2) & 1);
	}
	return kpic[k];
}

/*
 * The tool's run cache: the steady picture at this view size and
 * light, as runs per column. Each column: a run count, then per run
 * the rows skipped (from the column top, or the last run's end), the
 * length and the shades. wpdraw_ in crblit.s copies the runs with
 * LDIRB; rebuilt only when the tool, the size or the light changes.
 */
#define WCMAX (720 << VSH)
char wcbuf[WCMAX];
int wcx0, wcy0, wcn;
static int wckn = -1, wckw, wcka;

static void
wpbuild(n, x0, y0, i, j, adj)
int n, x0, y0, i, j, adj;
{
	int w, h, us, vs, u, v, x, y, c, k, nr, ry;
	char *d, *col, *q, *nq;

	wckn = n;
	wckw = vw;
	wcka = adj;
	w = sprw[n];
	h = sprh[n];
	d = sprdat + sproff[n];
	us = (w << 8) / i;
	vs = (h << 8) / j;
	wcx0 = x0;
	wcy0 = y0;
	wcn = 0;
	q = wcbuf;
	for (x = x0, u = 0; x < x0 + i && x < vw; x++, u += us) {
		if (q + 1 + 3 * j > wcbuf + WCMAX)
			break;		/* never at these sizes */
		c = (unsigned)u >> 8;
		if (c >= w)
			c = w - 1;
		col = d + c * h;
		nq = q++;		/* the run count */
		nr = 0;
		ry = 0;		/* where the last run ended */
		for (y = 0, v = 0; y < j; ) {
			if (!col[(unsigned)v >> 8]) {
				y++;
				v += vs;
				continue;
			}
			*q++ = y - ry;
			k = 0;
			q++;
			while (y < j && (c = col[(unsigned)v >> 8]) != 0) {
				if (--c) {
					c += adj;
					c = c < 0 ? 0 : (c > 16 ? 16 : c);
				}
				q[k++] = c;
				y++;
				v += vs;
			}
			q[-1] = k;
			q += k;
			ry = y;
			nr++;
		}
		*nq = nr;
		wcn++;
	}
}

#ifdef HOST
void
wpdraw()
{
	int x, nr, k;
	char *q, *p;

	q = wcbuf;
	for (x = 0; x < wcn; x++) {
		p = scr + COL(wcx0 + x) + wcy0;
		for (nr = *q++ & 255; nr; nr--) {
			p += *q++ & 255;
			k = *q++ & 255;
			while (k--)
				*p++ = *q++;
		}
	}
}
#else
void wpdraw();
#endif

void
thdraw()
{
	int i, j, k, n, s, nl, th, sx, half, adj, fl, ix, r;
	int lst[MAXTH];
	long lz[MAXTH], lx[MAXTH], tz, tx;

	aimth = -1;
	for (i = snn - 1; i >= 0; i--) {
		s = snsec[i];
		/* this sector's things, far to near */
		nl = 0;
		for (th = shead[s]; th >= 0; th = thnx[th]) {
			tz = thxz(th);
			if (tz <= NEARZ)
				continue;
			tx = thtx;
			/* outside the 90-degree view (foc is hw): no divide */
			if (tx > tz + kwid[thk[th]] || -tx > tz + kwid[thk[th]])
				continue;
			for (j = nl; j > 0 && lz[j - 1] < tz; j--) {
				lz[j] = lz[j - 1];
				lx[j] = lx[j - 1];
				lst[j] = lst[j - 1];
			}
			lz[j] = tz;
			lx[j] = tx;
			lst[j] = th;
			nl++;
		}
		for (j = 0; j < nl; j++) {
			th = lst[j];
			tz = lz[j];
			tx = lx[j];
			k = thk[th];
			/* one divide: r is foc / tz in 4.12 */
			r = (int)ldv((long)foc << 12, tz);
			sx = hw + (int)(smul((int)tx, r) >> (12 - VSH));
			half = (int)(smul(kwid[k], r) >> (13 - VSH));
			if (half < 1)
				half = 1;
			/* off this visit's columns: nothing to draw */
			if (sx + half <= snxa[i] || sx - half > snxb[i])
				continue;
			fl = sfloor[s];
			ix = r >> 7;
			if (ix > 255)
				ix = 255;
			adj = slight[s] - 13 - fogtab[ix];
			n = thpic(th);
			sprdraw(n, sx - half, sx + half,
			    hh - (int)(smul(fl + khgt[k] - pz, r) >> 12),
			    hh - (int)(smul(fl - pz, r) >> 12),
			    adj, snxa[i], snxb[i], snt[i], snb[i],
			    ISFOE(k) && thst[th] != S_DEAD ? th : -1);
		}
	}
	/* the tool in hand, scaled with the view: the steady picture from
	   its run cache, the flash drawn directly */
	if (!pdead) {
		n = pwep ? (pfl ? SP_ARC1 : SP_ARC0) : (pfl ? SP_DRV1 : SP_DRV0);
		i = (sprw[n] << VSH) * vw / VW;
		j = sprh[n] * vw / VW;
		adj = slight[ps] - 13;
		if (pfl)
			sprdraw(n, hw - i / 2, hw - i / 2 + i, vh - j, vh,
			    adj, 0, vw - 1, (int *)0, (int *)0, -1);
		else {
			if (n != wckn || vw != wckw || adj != wcka)
				wpbuild(n, hw - i / 2, vh - j, i, j, adj);
			wpdraw();
		}
	}
	/* a sight mark: one pixel, against whatever is behind it */
	k = COL(hw) + hh;
	scr[k] = scr[k] > 8 ? 0 : 16;
}

/* ------------------------------------------------------------ world */

/* rough distance */
static int
rdist(dx, dy)
int dx, dy;
{
	if (dx < 0)
		dx = -dx;
	if (dy < 0)
		dy = -dy;
	return dx > dy ? dx + dy / 2 : dy + dx / 2;
}

/*
 * Line of sight from (x0, y0) in sector s to (x1, y1) in sector t:
 * follow the segment out of each convex sector through the wall it
 * leaves by; a solid wall or a portal with no opening stops it.
 */
int
los(s, x0, y0, x1, y1, t)
int s, x0, y0, x1, y1, t;
{
	int n, w, wend, a, ex, ey, l, best, open, lo, hi;
	long d0, d1, al, cx, cy;

	for (n = 0; n < 16; n++) {
		if (s == t)
			return 1;
		best = -1;
		w = swall0[s];
		wend = w + snwall[s];
		for (; w < wend; w++) {
			a = wv1[w];
			ex = vx[wv2[w]] - vx[a];
			ey = vy[wv2[w]] - vy[a];
			l = wlen[w];
			d1 = ((long)(x1 - vx[a]) * ey - (long)(y1 - vy[a]) * ex) / l;
			if (d1 >= 0)
				continue;
			d0 = ((long)(x0 - vx[a]) * ey - (long)(y0 - vy[a]) * ex) / l;
			if (d0 < 0)
				d0 = 0;
			cx = x0 + (long)(x1 - x0) * d0 / (d0 - d1);
			cy = y0 + (long)(y1 - y0) * d0 / (d0 - d1);
			al = ((cx - vx[a]) * ex + (cy - vy[a]) * ey) / l;
			if (al < -1 || al > l + 1)
				continue;
			best = w;
			x0 = (int)cx;
			y0 = (int)cy;
			break;
		}
		if (best < 0)
			return 1;       /* already past every wall: in view */
		open = wnext[best];
		if (open < 0)
			return 0;
		lo = sfloor[s] > sfloor[open] ? sfloor[s] : sfloor[open];
		hi = sceil[s] < sceil[open] ? sceil[s] : sceil[open];
		if (hi - lo < 24)
			return 0;
		s = open;
	}
	return 0;
}

/* thing i steps by (dx, dy): walls push it back as they do the player
   (crmain.c move), open portals let it through */
static void
tmove(i, dx, dy)
int i, dx, dy;
{
	int w, wend, a, ex, ey, l, n, pass, cross, r, s, f;
	long nx, ny, d, t;

	s = ths[i];
	r = krad[thk[i]];
	nx = thx[i] + dx;
	ny = thy[i] + dy;
	/* not into the player */
	if (rdist((int)nx - px, (int)ny - py) < r + RADIUS)
		return;
	cross = -1;
	for (pass = 0; pass < 2; pass++) {
		w = swall0[s];
		wend = w + snwall[s];
		for (; w < wend; w++) {
			a = wv1[w];
			ex = vx[wv2[w]] - vx[a];
			ey = vy[wv2[w]] - vy[a];
			l = wlen[w];
			d = ((nx - vx[a]) * ey - (ny - vy[a]) * ex) / l;
			if (d >= r)
				continue;
			t = ((nx - vx[a]) * ex + (ny - vy[a]) * ey) / l;
			n = wnext[w];
			f = n >= 0 ? (sfloor[n] > sfloor[s] ? sfloor[n] : sfloor[s]) : 0;
			if (n >= 0 && sfloor[n] - sfloor[s] <= STEPUP &&
			    sceil[n] - f >= khgt[thk[i]]) {
				if (t > r && t < l - r) {
					if (d < 0)
						cross = n;
					continue;
				}
				if (t < 0 || t > l)
					continue;
			} else if (t < -r || t > l + r)
				continue;
			nx += (r - d) * ey / l;
			ny -= (r - d) * ex / l;
		}
	}
	thx[i] = (int)nx;
	thy[i] = (int)ny;
	if (cross >= 0)
		ths[i] = cross;
}

static void
hurt(d)
int d;
{
	if (pdead)
		return;
	php -= d;
	hudchg = 1;
	if (php <= 0) {
		php = 0;
		pdead = 1;
		say("SIGNAL LOST - R RESTARTS");
	}
}

/* a foe is hit */
static void
damage(i, d)
int i, d;
{
	thhp[i] -= d;
	if (thhp[i] <= 0) {
		thst[i] = S_DEAD;
		thtm[i] = 0;
	} else {
		thst[i] = S_PAIN;
		thtm[i] = 3;
	}
}

/* the foes that can see (x, y) in sector s within dist wake */
static void
noise(s, x, y, dist)
int s, x, y, dist;
{
	int i;

	for (i = 0; i < nth; i++)
		if (ISFOE(thk[i]) && thst[i] == S_IDLE &&
		    rdist(thx[i] - x, thy[i] - y) < dist &&
		    los(ths[i], thx[i], thy[i], x, y, s))
			thst[i] = S_CHASE;
}

/* the fire key */
void
thfire()
{
	int d;

	if (pdead || pcd > 0)
		return;
	if (pwep == 0) {
		if (prv <= 0) {
			say("NO RIVETS");
			return;
		}
		prv--;
		pcd = 3;
		d = 1;
	} else {
		if (pcl <= 0) {
			say("NO CELLS");
			return;
		}
		pcl--;
		pcd = 8;
		d = 4;
	}
	pfl = 2;
	hudchg = 1;
	if (aimth >= 0 && thst[aimth] != S_DEAD)
		damage(aimth, d);
	noise(ps, px, py, 900);
}

/* the tool keys */
void
thtool(k)
int k;
{
	if (k == 1 && pcl <= 0 && pwep == 0) {
		say("NO ARC CASTER CELLS");
		return;
	}
	if (pwep != k) {
		pwep = k;
		hudchg = 1;
	}
}

/* one foe's tick */
static void
foe(i)
int i;
{
	int k, dx, dy, dist, sp;

	k = thk[i];
	if (thcd[i] > 0)
		thcd[i]--;
	dx = px - thx[i];
	dy = py - thy[i];
	dist = rdist(dx, dy);
	switch (thst[i]) {
	case S_IDLE:
		/* look round every few ticks, not every tick */
		if (((ptk + i) & 3) == 0 && dist < 1200 &&
		    los(ths[i], thx[i], thy[i], px, py, ps))
			thst[i] = S_CHASE;
		return;
	case S_ATK:
	case S_PAIN:
		if (--thtm[i] <= 0)
			thst[i] = S_CHASE;
		return;
	case S_CHASE:
		break;
	default:
		return;
	}
	if (pdead)
		return;
	if (k == K_CRAWL) {
		if (dist < 56 && thcd[i] == 0) {
			thst[i] = S_ATK;
			thtm[i] = 4;
			thcd[i] = 12;
			hurt(6 + (rnd() & 3));
			return;
		}
	} else {
		if (thcd[i] == 0 && dist < 1000 &&
		    los(ths[i], thx[i], thy[i], px, py, ps)) {
			thst[i] = S_ATK;
			thtm[i] = 4;
			thcd[i] = 24 + (rnd() & 7);
			if ((rnd() & 127) < 100 - dist / 12)
				hurt(5 + (rnd() & 3));
			return;
		}
		if (dist < 160)
			return;         /* close enough to shoot from */
	}
	sp = kspd[k];
	if (dist > 0)
		tmove(i, (int)((long)dx * sp / dist), (int)((long)dy * sp / dist));
}

/* the player walks over pickups */
static void
pickup()
{
	int i, k;

	for (i = 0; i < nth; i++) {
		k = thk[i];
		if (ISFOE(k) || thst[i] == S_GONE)
			continue;
		if (rdist(thx[i] - px, thy[i] - py) > 32)
			continue;
		if (k == K_RIV) {
			if (prv >= RIVMAX)
				continue;
			prv = prv + 15 < RIVMAX ? prv + 15 : RIVMAX;
			say("RIVETS");
		} else if (k == K_CEL) {
			if (pcl >= CELMAX)
				continue;
			pcl = pcl + 10 < CELMAX ? pcl + 10 : CELMAX;
			say("ARC CELLS");
		} else {
			if (php >= PMAX)
				continue;
			php = php + 25 < PMAX ? php + 25 : PMAX;
			say("PATCH KIT");
		}
		thst[i] = S_GONE;
	}
}

/* wrecked machines, for the exit report */
int
thkills()
{
	int i, n;

	n = 0;
	for (i = 0; i < nth; i++)
		if (ISFOE(thk[i]) && thst[i] == S_DEAD)
			n++;
	return n;
}

/* one world tick; nonzero while anything is still happening */
int
thtick()
{
	int i, busy;

	ptk++;
	busy = 0;
	if (pcd > 0) {
		pcd--;
		busy = 1;
	}
	if (pfl > 0) {
		pfl--;
		busy = 1;
	}
	if (pmsgt > 0) {
		if (--pmsgt == 0) {
			pmsg = "";
			hudchg = 1;
		}
		busy = 1;
	}
	if (!pdead)
		pickup();
	for (i = 0; i < nth; i++) {
		if (!ISFOE(thk[i]))
			continue;
		foe(i);
		if (thst[i] != S_IDLE && thst[i] != S_DEAD)
			busy = 1;
	}
	thlink();
	return busy;
}

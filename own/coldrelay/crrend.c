/*
 * crrend.c - Cold Relay sector/portal renderer.
 *
 * Front to back through convex sectors joined by portals. Every
 * screen column keeps an open window ytop..ybot; a sector draws its
 * ceiling, floor and walls inside the window of each column it owns,
 * then narrows the window to the opening of every portal before the
 * sector behind it is queued. Each logical pixel is written once.
 *
 * Output is a shade buffer (0 black .. 16 white) that crplat.c turns
 * into ordered dither. It is stored column by column (COL(x) + y), so
 * the column fills that are most of the work run along memory. Interpolation across a wall is linear in
 * screen x with 8 fraction bits: the projected top and bottom edges
 * of a wall are straight lines, and 1/z is linear in screen x.
 */
#include "cr.h"
extern int shead[];
void snap();
#ifdef HOST
#include <string.h>
#endif

int scrbuf[VW * VH / 2];
char *scr = (char *)scrbuf;

/* the view size in use (vsize) */
int vw, vh, hw, hh, vsz;
int vsh = VSH;
long foc;
char fogtab[256], frow[VH];
static int szw[NSIZE] = { 128 << VSH, 112 << VSH, 96 << VSH, 80 << VSH,
    64 << VSH };
static int szh[NSIZE] = { 80, 70, 60, 50, 40 };

/* shade lost to distance z: one step per 112 units, at most 13 */
static int
loss(z)
long z;
{
	z /= 112;
	return z > 13 ? 13 : (int)z;
}

/*
 * Pick view size i (0 = 128x80 logical, 512x320 on screen, down to
 * 4 = 64x40, 256x160): the smaller, the faster. The depth-fade
 * tables follow the focal length, which is half the width in square
 * pixels: in the HD build (CRHD) columns are half as wide, so screen x
 * is that projection doubled (>> 12 - VSH) and everything else is as
 * it was.
 */
void
vsize(i)
int i;
{
	int y;
	extern int lrowok;

	if (i < 0)
		i = 0;
	if (i >= NSIZE)
		i = NSIZE - 1;
	vsz = i;
	vw = szw[i];
	vh = szh[i];
	hw = vw / 2;
	hh = vh / 2;
	foc = hw >> VSH;
	for (y = 0; y < vh; y++)
		if (y < hh)
			frow[y] = loss(128L * foc / (2 * (hh - y) - 1));
		else
			frow[y] = loss(88L * foc / (2 * (y - hh) + 1));
	for (y = 0; y < 256; y++)
		fogtab[y] = loss(foc * 1024L / (y * 32 + 16));
	lrowok = 0;
}
int ytop[VW], ybot[VW];

int qsec[MAXQ], qxa[MAXQ], qxb[MAXQ], qtl;   /* portal queue, qtl its tail */
/* where the walk stopped, and whether a portal found the queue full:
   unless one of them left work undone every column is closed and the
   black fill rfin has nothing to do */
int qhd, qdrop;
/* ceiling and floor shade per row for each light level, built once;
   word aligned for tfill's word copy. csh/fsh point at the current
   sector's pair. */
int lrow[NSHADE][2][VH / 2];     /* rloop_ (crblit.s) indexes it too */
int lrowok;
static char *csh, *fsh;

/* the parameter block of the column loop wcol (crblit.s on the C900,
   the C reference below on a host): 8.8 fixed-point edges and 1/z
   with their per-column steps, u/z (2 fraction bits) for panel seams,
   two trim lines, the column range, the portal (or -1), light, and
   the edge columns */
long wyc, wycs, wyf, wyfs, wnyc, wnycs, wnyf, wnyfs, wiz, wizs;
long wuz, wuzs, wtl, wtls, wth, wths;
int wca, wcb, wn, wlt, we1, we2, wsh, wedg;   /* not wxa/wxb: wall() has parameters by those names */
int wpmsk, wprev, wseam, wtle, wthe, wcf;   /* wcf: wcol_'s step flags */
int wnb, wnbv;                  /* the next panel boundary, and whether set */
long wp1, wst;                  /* wall_'s scratch (crblit.s) */
int wz, wdx, wt;
/* wcol_'s first pass (crblit.s): per column (v >> 8) of yc, yf, 1/z,
   the portal's edges and the trim lines, and u/z whole */
int wcy[VW], wfy[VW], wizr[VW], wncy[VW], wnfy[VW], wtly[VW], wthy[VW];
long wuzv[VW];

/* debug (coldrelay x): each wall's parameter block, as wcol gets it,
   so the C900's wall_ can be diffed against the host's wall() */
int wdbgon;
void
wdbg()
{
	char b[300], *p;
	int i;
	static int *wi[] = { &wca, &wcb, &wn, &wlt, &we1, &we2 };
	static long *wl[] = { &wyc, &wycs, &wyf, &wyfs, &wnyc, &wnycs,
	    &wnyf, &wnyfs, &wiz, &wizs };

	p = cps(b, "W");
	for (i = 0; i < 6; i++)
		p = cpi(cps(p, " "), *wi[i]);
	p = cps(p, " |");
	for (i = 0; i < 10; i++)
		p = cpl(cps(p, " "), *wl[i]);
	p = cpi(cps(p, " | "), wpmsk);
	p = cpl(cps(p, " "), wpmsk ? wuz : 0L);
	p = cpl(cps(p, " "), wpmsk ? wuzs : 0L);
	p = cpi(cps(p, " | "), wtle);
	p = cpl(cps(p, " "), wtle ? wtl : 0L);
	p = cpl(cps(p, " "), wtle ? wtls : 0L);
	p = cpi(cps(p, " | "), wthe);
	p = cpl(cps(p, " "), wthe ? wth : 0L);
	p = cpl(cps(p, " "), wthe ? wths : 0L);
	*p++ = '\n';
	cout(b, p);
}
char *wtab, *wtabc, *wtabf;
void wcol();
/* the flats the view starts from: rinit copies pfcol (rows above the
   horizon from the player's sector's ceiling table pfc, below from its
   floor table pff) into every column, and wcol skips a ceiling or
   floor fill that would write the same shades */
char *pfc, *pff;
int pfcol[VH / 2];
static int pfsz = -1;

/*
 * Column fills. On the C900 these are Z8000 assembly in crblit.s
 * (vfill_, tfill_); the C versions below are the host preview's and
 * the reference for what the assembly does.
 */
#ifdef HOST
/* fill rows y0..y1 of column x with shade v */
void
vfill(x, y0, y1, v)
int x, y0, y1, v;
{
	register char *p;
	register int n;

	n = y1 - y0 + 1;
	if (n <= 0)
		return;
	p = scr + COL(x) + y0;
	do
		*p++ = v;
	while (--n);
}

/* rows y0..y1 of column x from a per-row shade table */
void
tfill(x, y0, y1, t)
int x, y0, y1;
char *t;
{
	register char *p;
	register int n;

	n = y1 - y0 + 1;
	if (n <= 0)
		return;
	p = scr + COL(x) + y0;
	t += y0;
	do
		*p++ = *t++;
	while (--n);
}
#else
void vfill();
void tfill();
#endif

static int
clampsh(v)
int v;
{
	if (v < 0)
		return 0;
	if (v > 16)
		return 16;
	return v;
}

static long
lclamp(v)
long v;
{
	if (v > 16000L)
		return 16000L;
	if (v < -16000L)
		return -16000L;
	return v;
}

/* the ceiling and floor row tables of sector s */
void
rowtabs(s)
int s;
{
	register int y, l;
	char *c, *f;

	if (!lrowok) {
		for (l = 0; l < NSHADE; l++) {
			c = (char *)lrow[l][0];
			f = (char *)lrow[l][1];
			for (y = 0; y < vh; y++) {
				c[y] = clampsh(l - 9 - frow[y]);
				f[y] = clampsh(l - 5 - frow[y]);
			}
		}
		lrowok = 1;      /* vsize clears it */
	}
	l = clampsh(slight[s]);
	csh = (char *)lrow[l][0];
	fsh = (char *)lrow[l][1];
	wtabc = csh;
	wtabf = fsh;
}

/* the view-space position of a wall end, and its projection */
long tx1, tz1, tx2, tz2;      /* global: wall_ in crblit.s uses them */
long vsn, vcs;   /* view sine and cosine, Q14, set per frame */

/* view-space vertices, transformed once per frame: most vertices end
   two walls, and portal walls are seen from both sides */
#define MAXVERT 256
int vfr[MAXVERT], fno;
long vtz[MAXVERT], vtx[MAXVERT];

static void
xform(a, b)
int a, b;
{
	register long dx, dy;

	if (vfr[a] != fno) {
		vfr[a] = fno;
		dx = vx[a] - px;
		dy = vy[a] - py;
		vtz[a] = (dx * vcs + dy * vsn) >> 14;
		vtx[a] = (dx * vsn - dy * vcs) >> 14;
	}
	if (vfr[b] != fno) {
		vfr[b] = fno;
		dx = vx[b] - px;
		dy = vy[b] - py;
		vtz[b] = (dx * vcs + dy * vsn) >> 14;
		vtx[b] = (dx * vsn - dy * vcs) >> 14;
	}
	tz1 = vtz[a];
	tx1 = vtx[a];
	tz2 = vtz[b];
	tx2 = vtx[b];
}

/* clip the wall to z >= NEARZ; 0 if nothing is left. u1/u2 are the
   distances along the wall (from its first vertex, length len) of the
   two ends that are left. */
long u1, u2;

long ldv(), smul();

int
nclip(len)
int len;
{
	u1 = 0;
	u2 = len;
	if (tz1 < NEARZ && tz2 < NEARZ)
		return 0;
	/* view-space values fit an int (the map is well inside +-16K):
	   one MULT each, and ldv's DIV as the quotients are small */
	if (tz1 < NEARZ) {
		u1 = ldv(smul(len, (int)(NEARZ - tz1)), tz2 - tz1);
		tx1 += ldv(smul((int)(tx2 - tx1), (int)(NEARZ - tz1)),
		    tz2 - tz1);
		tz1 = NEARZ;
	} else if (tz2 < NEARZ) {
		u2 = len - ldv(smul(len, (int)(NEARZ - tz2)), tz1 - tz2);
		tx2 += ldv(smul((int)(tx1 - tx2), (int)(NEARZ - tz2)),
		    tz1 - tz2);
		tz2 = NEARZ;
	}
	return 1;
}

/* a quantity linear in screen x, 8 fraction bits; and a long divide.
   lstep_ and ldv_ in crblit.s use the Z8000's 16-bit DIV (about 107
   cycles) when the quotient fits, DIVL (about 744) only when not. */
#ifdef HOST
long
lstep(q1, q2, dxw)
long q1, q2, dxw;
{
	return ((q2 - q1) << 8) / dxw;
}

long
ldv(n, d)
long n, d;
{
	return n / d;
}
#endif
long lstep();
long ldv();

#ifdef HOST
/*
 * The column loop of one wall, from the parameter block above. This
 * is the reference for wcol_ in crblit.s: the two must draw the same
 * pixels (the CI harness compares the emulator's screen with this).
 */
void
wcol()
{
	int x, cy, fy, ncy, nfy, yt, yb, sh, u, k;
	char *col;

	wnbv = 0;
	for (x = wca; x <= wcb; x++) {
		yt = ytop[x];
		yb = ybot[x];
		if (yt <= yb) {
			col = scr + COL(x);
			cy = (int)(wyc >> 8);
			fy = (int)(wyf >> 8);
			/* ceiling and floor of this sector */
			if (cy > yt) {
				k = (cy <= yb ? cy : yb + 1) - 1;
				if (wtabc != pfc || k >= hh)
					tfill(x, yt, k, wtabc);
			}
			if (fy < yb) {
				k = (fy >= yt ? fy : yt - 1) + 1;
				if (wtabf != pff || k < hh)
					tfill(x, k, yb, wtabf);
			}
			if (cy < yt)
				cy = yt;
			if (fy > yb)
				fy = yb;
			/* a panel seam where u crosses a panel boundary */
			wseam = 0;
			if (wpmsk) {
				/* u = u/z / 1/z only grows along a wall, so after
				   the first open column a multiply tells whether
				   it reached the next panel (wnb); divide only then */
				k = (int)(wiz >> 8);
				if (!wnbv || wuz >= (long)wnb * k) {
					u = (int)(wuz / k) & wpmsk;
					if (u != wprev && (wnbv || x != wca))
						wseam = 1;
					wprev = u;
					wnb = u - wpmsk;
					wnbv = 1;
				}
			}
			sh = (int)(wiz >> 13);
			if (sh > 255)
				sh = 255;
			sh = clampsh(wlt - fogtab[sh]);
			wedg = 0;
			if (x == we1 || x == we2 || wseam) {
				sh = 0;
				wedg = 1;
			}
			if (wn < 0) {
				if (cy <= fy) {
					vfill(x, cy, fy, sh);
					if (!wedg) {
						if ((int)(wyc >> 8) == cy)
							col[cy] = 0;
						if ((int)(wyf >> 8) == fy)
							col[fy] = 0;
						if (wtle) {
							k = (int)(wtl >> 8);
							if (k >= cy && k <= fy)
								col[k] = 0;
						}
						if (wthe) {
							k = (int)(wth >> 8);
							if (k >= cy && k <= fy)
								col[k] = 0;
						}
					}
				}
				ytop[x] = VH;   /* closed: any VH > ybot */
				ybot[x] = -1;
			} else {
				ncy = (int)(wnyc >> 8);
				nfy = (int)(wnyf >> 8);
				/* upper step: our ceiling down to theirs */
				if (ncy > cy) {
					if (ncy > fy + 1)
						ncy = fy + 1;
					vfill(x, cy, ncy - 1, sh);
					if (ncy - 1 >= cy)
						col[ncy - 1] = 0;
				} else
					ncy = cy;
				/* lower step: their floor down to ours */
				if (nfy < fy) {
					if (nfy < ncy - 1)
						nfy = ncy - 1;
					vfill(x, nfy + 1, fy, sh);
					if (nfy + 1 <= fy)
						col[nfy + 1] = 0;
				} else
					nfy = fy;
				ytop[x] = ncy;
				ybot[x] = nfy;
			}
		}
		wyc += wycs;
		wyf += wyfs;
		wnyc += wnycs;
		wnyf += wnyfs;
		wiz += wizs;
		wuz += wuzs;
		wtl += wtls;
		wth += wths;
	}
}
#endif

/*
 * One wall seen from sector s, clipped to columns wxa..wxb: project
 * it, set wcol's parameter block, draw its columns, and queue the
 * sector behind a portal. wall_ in crblit.s is the C900's; this is
 * the reference it must match pixel for pixel.
 */
#ifdef HOST
void
wall(s, w, wxa, wxb, qtail)
int s, w, wxa, wxb;
int *qtail;
{
	long sx1, sx2, dxw, zc, zf, nzc, nzf, r1, r2;
	long yc, ycs, yf, yfs, nyc, nycs, nyf, nyfs, iz, izs, t;
	int xa, xb, n, lt, a, b;

	/* the viewer behind the wall's line sees its back: skip it before
	   any of the expensive maths (inside is right of a->b) */
	a = wv1[w];
	b = wv2[w];
	if ((long)(px - vx[a]) * (vy[b] - vy[a]) -
	    (long)(py - vy[a]) * (vx[b] - vx[a]) <= 0)
		return;
	xform(a, b);
	if (!nclip(wlen[w]))
		return;
	/* one divide per end: r = foc / z with 12 fraction bits; every
	   projection is then a multiply (DIVL costs the Z8000 about 744
	   cycles, MULTL about 282) */
	r1 = ldv(foc << 12, tz1);
	r2 = ldv(foc << 12, tz2);
	if (r1 > 32767)                 /* 16 bits: wall_ multiplies by MULT */
		r1 = 32767;
	if (r2 > 32767)
		r2 = 32767;
	sx1 = hw + lclamp((tx1 * r1) >> (12 - VSH));
	sx2 = hw + lclamp((tx2 * r2) >> (12 - VSH));
	if (sx1 >= sx2)
		return;                 /* seen from behind, or edge-on */
	xa = sx1 < wxa ? wxa : (int)sx1;
	xb = sx2 - 1 > wxb ? wxb : (int)(sx2 - 1);
	if (xa > xb)
		return;

	dxw = sx2 - sx1;
	t = xa - sx1;
	zc = sceil[s] - pz;
	zf = sfloor[s] - pz;
	yc = lclamp(hh - ((zc * r1) >> 12)) << 8;
	ycs = lstep(yc >> 8, lclamp(hh - ((zc * r2) >> 12)), dxw);
	yc += ycs * t;
	yf = lclamp(hh - ((zf * r1) >> 12)) << 8;
	yfs = lstep(yf >> 8, lclamp(hh - ((zf * r2) >> 12)), dxw);
	yf += yfs * t;
	iz = r1 << 6;                   /* 65536 / z, 8 fraction bits */
	izs = lstep(r1 >> 2, r2 >> 2, dxw);
	iz += izs * t;

	n = wnext[w];
	nyc = nycs = nyf = nyfs = 0;
	if (n >= 0) {
		nzc = sceil[n] - pz;
		nzf = sfloor[n] - pz;
		nyc = lclamp(hh - ((nzc * r1) >> 12)) << 8;
		nycs = lstep(nyc >> 8, lclamp(hh - ((nzc * r2) >> 12)), dxw);
		nyc += nycs * t;
		nyf = lclamp(hh - ((nzf * r1) >> 12)) << 8;
		nyfs = lstep(nyf >> 8, lclamp(hh - ((nzf * r2) >> 12)), dxw);
		nyf += nyfs * t;
	}
	lt = slight[s] + wtone[w];

	/* panel seams: u/z is linear in screen x; wcol divides by 1/z */
	wpmsk = -(spanel[s] << 2);
	if (wpmsk) {
		wuz = (u1 << 2) * (r1 >> 2);
		wuzs = ldv((u2 << 2) * (r2 >> 2) - wuz, dxw);
		wuz += wuzs * t;
	}
	/* trim lines: strl above the floor, strh below the ceiling */
	wtle = strl[s] != 0 && n < 0;
	if (wtle) {
		zc = sfloor[s] + strl[s] - pz;
		wtl = lclamp(hh - ((zc * r1) >> 12)) << 8;
		wtls = lstep(wtl >> 8, lclamp(hh - ((zc * r2) >> 12)), dxw);
		wtl += wtls * t;
	}
	wthe = strh[s] != 0 && n < 0;
	if (wthe) {
		zc = sceil[s] - strh[s] - pz;
		wth = lclamp(hh - ((zc * r1) >> 12)) << 8;
		wths = lstep(wth >> 8, lclamp(hh - ((zc * r2) >> 12)), dxw);
		wth += wths * t;
	}
	wyc = yc; wycs = ycs;
	wyf = yf; wyfs = yfs;
	wnyc = nyc; wnycs = nycs;
	wnyf = nyf; wnyfs = nyfs;
	wiz = iz; wizs = izs;
	wca = xa;
	wcb = xb;
	wn = n;
	wlt = lt;
	we1 = sx1 >= 0 && sx1 < vw ? (int)sx1 : -1;
	we2 = sx2 - 1 >= 0 && sx2 - 1 < vw ? (int)(sx2 - 1) : -1;
	if (wdbgon)
		wdbg();
	wcol();
	if (n >= 0 && *qtail >= MAXQ)
		qdrop = 1;
	if (n >= 0 && *qtail < MAXQ) {
		qsec[*qtail] = n;
		qxa[*qtail] = xa;
		qxb[*qtail] = xb;
		(*qtail)++;
	}
}
#endif
void wall();

#ifdef HOST
/* every column open; rinit_ in crblit.s */
void
rinit()
{
	int x;

	for (x = 0; x < vw; x++) {
		ytop[x] = 0;
		ybot[x] = vh - 1;
		memcpy(scr + COL(x), (char *)pfcol, vh);
	}
}

/* anything still open (queue or visit cap hit) goes black; rfin_ */
void
rfin()
{
	int x;

	for (x = 0; x < vw; x++)
		if (ytop[x] <= ybot[x])
			vfill(x, ytop[x], ybot[x], 0);
}
/* the portal walk: each queued sector's walls, in its column range,
   at most MAXVIS visits; rloop_ in crblit.s */
void
rloop()
{
	int head, vis, s, w, wend;

	head = 0;
	for (vis = 0; head < qtl && vis < MAXVIS; vis++) {
		s = qsec[head];
		rowtabs(s);
		if (shead[s] >= 0)
			snap(s, qxa[head], qxb[head]);
		w = swall0[s];
		wend = w + snwall[s];
		for (; w < wend; w++)
			wall(s, w, qxa[head], qxb[head], &qtl);
		head++;
	}
	qhd = head;
}
#endif
void rinit();
void rfin();
void rloop();
extern int shead[], snn;
void snap();
void thdraw();

void
render()
{
	int x;

	rowtabs(ps);
	if (wtabc != pfc || wtabf != pff || vsz != pfsz) {
		pfc = wtabc;
		pff = wtabf;
		pfsz = vsz;
		for (x = 0; x < vh; x++)
			((char *)pfcol)[x] = x < hh ? pfc[x] : pff[x];
	}
	rinit();
	if (++fno == 0) {               /* wrapped: no stale matches */
		for (x = 0; x < MAXVERT; x++)
			vfr[x] = 0;
		fno = 1;
	}
	vsn = sintab[pa];
	vcs = sintab[(pa + ANG / 4) & AMASK];
	qtl = 1;
	qsec[0] = ps;
	qxa[0] = 0;
	qxb[0] = vw - 1;
	qdrop = 0;
	snn = 0;
	rloop();
	if (qhd < qtl || qdrop)
		rfin();
	thdraw();
}

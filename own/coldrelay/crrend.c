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

int scrbuf[VW * VH / 2];
char *scr = (char *)scrbuf;
int ytop[VW], ybot[VW];

static int qsec[MAXQ], qxa[MAXQ], qxb[MAXQ];
/* ceiling and floor shade per row for each light level, built once;
   word aligned for tfill's word copy. csh/fsh point at the current
   sector's pair. */
static int lrow[NSHADE][2][VH / 2];
static int lrowok;
static char *csh, *fsh;

#ifndef HOST
/* the parameter block of wcol_ (crblit.s), one wall's column loop:
   8.8 fixed-point edges and 1/z with their per-column steps, the
   column range, the portal (or -1), light, and the edge columns */
long wyc, wycs, wyf, wyfs, wnyc, wnycs, wnyf, wnyfs, wiz, wizs;
int wca, wcb, wn, wlt, we1, we2, wsh, wedg;   /* not wxa/wxb: wall() has parameters by those names */
char *wtab, *wtabc, *wtabf;
void wcol();
#endif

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
static void
rowtabs(s)
int s;
{
	register int y, l;
	char *c, *f;

	if (!lrowok) {
		for (l = 0; l < NSHADE; l++) {
			c = (char *)lrow[l][0];
			f = (char *)lrow[l][1];
			for (y = 0; y < VH; y++) {
				c[y] = clampsh(l - 9 - frow[y]);
				f[y] = clampsh(l - 5 - frow[y]);
			}
		}
		lrowok = 1;
	}
	l = clampsh(slight[s]);
	csh = (char *)lrow[l][0];
	fsh = (char *)lrow[l][1];
#ifndef HOST
	wtabc = csh;
	wtabf = fsh;
#endif
}

/* the view-space position of a wall end, and its projection */
static long tx1, tz1, tx2, tz2;
static long vsn, vcs;   /* view sine and cosine, Q14, set per frame */

static void
xform(a, b)
int a, b;
{
	register long dx, dy, cs, sn;

	sn = vsn;
	cs = vcs;
	dx = vx[a] - px;
	dy = vy[a] - py;
	tz1 = (dx * cs + dy * sn) >> 14;
	tx1 = (dx * sn - dy * cs) >> 14;
	dx = vx[b] - px;
	dy = vy[b] - py;
	tz2 = (dx * cs + dy * sn) >> 14;
	tx2 = (dx * sn - dy * cs) >> 14;
}

/* clip the wall to z >= NEARZ; 0 if nothing is left */
static int
nclip()
{
	if (tz1 < NEARZ && tz2 < NEARZ)
		return 0;
	if (tz1 < NEARZ) {
		tx1 += (tx2 - tx1) * (NEARZ - tz1) / (tz2 - tz1);
		tz1 = NEARZ;
	} else if (tz2 < NEARZ) {
		tx2 += (tx1 - tx2) * (NEARZ - tz2) / (tz1 - tz2);
		tz2 = NEARZ;
	}
	return 1;
}

/* a quantity linear in screen x, 8 fraction bits */
static long
lstep(q1, q2, dxw)
long q1, q2, dxw;
{
	return ((q2 - q1) << 8) / dxw;
}

static void
wall(s, w, wxa, wxb, qtail)
int s, w, wxa, wxb;
int *qtail;
{
	long sx1, sx2, dxw, zc, zf, nzc, nzf, r1, r2;
	long yc, ycs, yf, yfs, nyc, nycs, nyf, nyfs, iz, izs, t;
	int x, xa, xb, n, cy, fy, ncy, nfy, yt, yb, sh, lt, edge, a, b;

	/* the viewer behind the wall's line sees its back: skip it before
	   any of the expensive maths (inside is right of a->b) */
	a = wv1[w];
	b = wv2[w];
	if ((long)(px - vx[a]) * (vy[b] - vy[a]) -
	    (long)(py - vy[a]) * (vx[b] - vx[a]) <= 0)
		return;
	xform(a, b);
	if (!nclip())
		return;
	/* one divide per end: r = FOC / z with 12 fraction bits; every
	   projection is then a multiply (DIVL costs the Z8000 about 744
	   cycles, MULTL about 282) */
	r1 = (FOC << 12) / tz1;
	r2 = (FOC << 12) / tz2;
	sx1 = HW + lclamp((tx1 * r1) >> 12);
	sx2 = HW + lclamp((tx2 * r2) >> 12);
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
	yc = lclamp(HH - ((zc * r1) >> 12)) << 8;
	ycs = lstep(yc >> 8, lclamp(HH - ((zc * r2) >> 12)), dxw);
	yc += ycs * t;
	yf = lclamp(HH - ((zf * r1) >> 12)) << 8;
	yfs = lstep(yf >> 8, lclamp(HH - ((zf * r2) >> 12)), dxw);
	yf += yfs * t;
	iz = r1 << 6;                   /* 65536 / z, 8 fraction bits */
	izs = lstep(r1 >> 2, r2 >> 2, dxw);
	iz += izs * t;

	n = wnext[w];
	nyc = nycs = nyf = nyfs = 0;
	if (n >= 0) {
		nzc = sceil[n] - pz;
		nzf = sfloor[n] - pz;
		nyc = lclamp(HH - ((nzc * r1) >> 12)) << 8;
		nycs = lstep(nyc >> 8, lclamp(HH - ((nzc * r2) >> 12)), dxw);
		nyc += nycs * t;
		nyf = lclamp(HH - ((nzf * r1) >> 12)) << 8;
		nyfs = lstep(nyf >> 8, lclamp(HH - ((nzf * r2) >> 12)), dxw);
		nyf += nyfs * t;
	}
	lt = slight[s] + wtone[w];

#ifdef HOST
	for (x = xa; x <= xb; x++) {
		yt = ytop[x];
		yb = ybot[x];
		if (yt <= yb) {
			cy = (int)(yc >> 8);
			fy = (int)(yf >> 8);
			edge = (x == sx1 || x == sx2 - 1);
			sh = (int)(iz >> 13);
			if (sh > 255)
				sh = 255;
			sh = clampsh(lt - fogtab[sh]);
			/* ceiling and floor of this sector */
			if (cy > yt)
				tfill(x, yt, (cy <= yb ? cy : yb + 1) - 1, csh);
			if (fy < yb)
				tfill(x, (fy >= yt ? fy : yt - 1) + 1, yb, fsh);
			if (cy < yt)
				cy = yt;
			if (fy > yb)
				fy = yb;
			if (n < 0) {
				if (cy <= fy) {
					vfill(x, cy, fy, edge ? 0 : sh);
					if (!edge) {
						if ((int)(yc >> 8) == cy)
							scr[COL(x) + cy] = 0;
						if ((int)(yf >> 8) == fy)
							scr[COL(x) + fy] = 0;
					}
				}
				ytop[x] = VH;
				ybot[x] = -1;
			} else {
				ncy = (int)(nyc >> 8);
				nfy = (int)(nyf >> 8);
				/* upper step: our ceiling down to theirs */
				if (ncy > cy) {
					if (ncy > fy + 1)
						ncy = fy + 1;
					vfill(x, cy, ncy - 1, edge ? 0 : sh);
					if (ncy - 1 >= cy)
						scr[COL(x) + ncy - 1] = 0;
				} else
					ncy = cy;
				/* lower step: their floor down to ours */
				if (nfy < fy) {
					if (nfy < ncy - 1)
						nfy = ncy - 1;
					vfill(x, nfy + 1, fy, edge ? 0 : sh);
					if (nfy + 1 <= fy)
						scr[COL(x) + nfy + 1] = 0;
				} else
					nfy = fy;
				ytop[x] = ncy;
				ybot[x] = nfy;
			}
		}
		yc += ycs;
		yf += yfs;
		nyc += nycs;
		nyf += nyfs;
		iz += izs;
	}
#else
	/* the column loop is wcol_ in crblit.s; it reads these */
	wyc = yc; wycs = ycs;
	wyf = yf; wyfs = yfs;
	wnyc = nyc; wnycs = nycs;
	wnyf = nyf; wnyfs = nyfs;
	wiz = iz; wizs = izs;
	wca = xa;
	wcb = xb;
	wn = n;
	wlt = lt;
	we1 = sx1 >= 0 && sx1 < VW ? (int)sx1 : -1;
	we2 = sx2 - 1 >= 0 && sx2 - 1 < VW ? (int)(sx2 - 1) : -1;
	wcol();
#endif
	if (n >= 0 && *qtail < MAXQ) {
		qsec[*qtail] = n;
		qxa[*qtail] = xa;
		qxb[*qtail] = xb;
		(*qtail)++;
	}
}

void
render()
{
	int x, w, s, head, tail, vis, wend;

	for (x = 0; x < VW; x++) {
		ytop[x] = 0;
		ybot[x] = VH - 1;
	}
	vsn = sintab[pa];
	vcs = sintab[(pa + ANG / 4) & AMASK];
	head = 0;
	tail = 1;
	qsec[0] = ps;
	qxa[0] = 0;
	qxb[0] = VW - 1;
	for (vis = 0; head < tail && vis < MAXVIS; vis++) {
		s = qsec[head];
		rowtabs(s);
		w = swall0[s];
		wend = w + snwall[s];
		for (; w < wend; w++)
			wall(s, w, qxa[head], qxb[head], &tail);
		head++;
	}
	/* anything still open (queue or visit cap hit) goes black */
	for (x = 0; x < VW; x++)
		if (ytop[x] <= ybot[x])
			vfill(x, ytop[x], ybot[x], 0);
}

/*
 * render.c - 1-bit raycaster for the C900 hi-res screen.
 *
 * One ray per 4-pixel nibble.  Each ray becomes a short list of
 * vertical runs (ceiling bands, wall cells, floor bands), each run one
 * dithered shade.  Two rays share a byte, so a byte column is filled
 * by merging the two run lists and writing one whole byte per row:
 * the inner loop is a store and a pointer step, nothing per pixel.
 *
 * Coherent cc keeps only `register' variables in registers (r8-r12),
 * so the hot loops declare theirs carefully.
 */
#include "ray.h"
#include "trig.h"

unsigned char fb[CARDH > VH ? CARDH : VH][FBP];
unsigned char map[MAPH * MAPW];
unsigned char doorpos[MAPH * MAPW];
int zbuf[NRAY];
int px, py, pang;
int nspr;
int sprx[MAXSPR], spry[MAXSPR], sprimg[MAXSPR];

/* textures: 8 columns (u) by 8 cells (v), shade 0 (black) .. 16
   (white), one char per cell: 0-9 then a-g.  Each string is one v
   cell across the 8 u columns. */
extern char *textab[NTEX][8];
/* sprites: 16x16, two pixels a byte, nibble 15 = clear */
extern unsigned char sprpix[][16][8];
static unsigned char nibsh[15] = {
	0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15, 16
};

/* Bayer 4x4 thresholds: a pixel is lit when shade > threshold */
static int bayer[4][4] = {
	{ 0,  8,  2, 10},
	{12,  4, 14,  6},
	{ 3, 11,  1,  9},
	{15,  7, 13,  5}
};

static unsigned char patl[17][4];	/* shade, row&3 -> high nibble */
unsigned char pat2[256][4];		/* [left<<4|right][row&3] -> byte */
unsigned char pat4[4][256][4];		/* pat2 rotated: [phase][s][k] = pat2[s][(phase+k)&3] */
static unsigned char patr[17][4];	/* shade, row&3 -> low nibble */
int texs[NTEX][8][8];		/* [tex][u][v] shade (words for dda.s) */
unsigned char shadetab[17][17];	/* [light][shade] -> shade*17 (0..15 in both nibbles) */
int lighttab[64];		/* perp>>7 -> light 0..16 */

/* ceiling and floor bands: (end row, shade) */
int ceilend[] = { VH / 4, VMID };
int ceilsh[]  = { 17, 51 };	/* shades 1 3, times 17 */
int flend[] = { VMID + VH * 7 / 60, VMID + VH * 17 / 60, VH };
int flsh[]  = { 51, 85, 136 };	/* shades 3 5 8, times 17 */
#define NFL 3

/* the camera for this frame (dda.s reads these) */
int cdx, cdy, cplx, cply;
int camtab[NRAY];		/* camera x per ray, 1.14 */
int lowdet;			/* 1: one ray per byte (8 pixels) */
int ncast = NRAY;		/* rays castall() casts */
int rel8w[VH + 1][8];		/* (k+1)*h/8: wall cell ends below the top (dda.s) */
/* dda.s scratch */
int dray, rdx, rdy;

/* run lists per ray, bytes (fill.s reads these: 24 per list) */
unsigned char rend[NRAY][MAXRUN], rsh[NRAY][MAXRUN];

hexv(c)
int c;
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'g')
		return c - 'a' + 10;
	return -1;
}

rinit()
{
	int s, y, x, n, r, t, u, v;

	for (s = 0; s <= 16; s++)
		for (y = 0; y < 4; y++) {
			n = 0;
			for (x = 0; x < 4; x++)
				if (s > bayer[y][x])
					n |= 8 >> x;
			patl[s][y] = n << 4;
			patr[s][y] = n;
		}
	for (s = 0; s < 256; s++)
		for (y = 0; y < 4; y++)
			pat2[s][y] = patl[s >> 4][y] | patr[s & 15][y];
	for (n = 0; n < 4; n++)
		for (s = 0; s < 256; s++)
			for (y = 0; y < 4; y++)
				pat4[n][s][y] = pat2[s][(n + y) & 3];
	for (n = 0; n <= VH; n++)
		for (r = 0; r < 8; r++)
			rel8w[n][r] = ((r + 1) * n) >> 3;
	setdetail(0);
	for (t = 0; t < NTEX; t++)
		for (v = 0; v < 8; v++)
			for (u = 0; u < 8; u++) {
				s = textab[t][v] ? hexv(textab[t][v][u]) : 8;
				texs[t][u][v] = s < 0 ? 0 : s;
			}
	for (n = 0; n <= 16; n++)
		for (s = 0; s <= 16; s++)
			shadetab[n][s] = (n * s >> 4 > 15 ? 15 : n * s >> 4) * 17;
	for (n = 0; n < 64; n++) {
		s = 16 - n / 2;		/* half a level per half cell */
		if (s < 3)
			s = 3;
		lighttab[n] = s;
	}
}

#ifdef NOASM
/*
 * Cast ray r and build its run list in rend[r], rsh[r].
 */
castray(r)
int r;
{
	register int sdx, sdy, mi, ddx, ddy;
	int stx, sty, fx, fy, cell, side, u, h, top, light, k;
	int perp, tex, n, e, pos8, dp;
	unsigned char *ep, *sp;
	long t, wl;
	unsigned char *lp;
	int *tp;

	rdx = cdx + (int)(((long)cplx * camtab[r]) >> 14);
	rdy = cdy + (int)(((long)cply * camtab[r]) >> 14);
	mi = ((py >> 8) << 5) + (px >> 8);
	fx = px & 255;
	fy = py & 255;
	if (rdx < 0) {
		t = -rdx;
		stx = -1;
	} else {
		t = rdx;
		stx = 1;
		fx = 256 - fx;
	}
	if (t < 257)
		ddx = 16383;
	else
		ddx = (int)(4194304L / t);
	if (rdy < 0) {
		t = -rdy;
		sty = -MAPW;
	} else {
		t = rdy;
		sty = MAPW;
		fy = 256 - fy;
	}
	if (t < 257)
		ddy = 16383;
	else
		ddy = (int)(4194304L / t);
	sdx = (int)(((long)fx * ddx) >> 8);
	sdy = (int)(((long)fy * ddy) >> 8);

	/* DDA: the map has a solid border, so no bounds checks */
loop:
	if (sdx < sdy) {
		sdx += ddx;
		mi += stx;
		if ((cell = map[mi]) == C_EMPTY)
			goto loop;
		side = 0;
		if (cell >= C_DOOR) {
			wl = py + (((long)(sdx - (ddx >> 1)) * rdy) >> 14);
			if ((int)(wl >> 8) != (mi >> 5))
				goto loop;
			u = (int)wl & 255;
			if (u < (dp = doorpos[mi]))
				goto loop;
			u -= dp;
			perp = sdx - (ddx >> 1);
			goto hit;
		}
		perp = sdx - ddx;
		u = (int)(py + (((long)perp * rdy) >> 14)) & 255;
		if (rdx > 0)
			u = 255 - u;
	} else {
		sdy += ddy;
		mi += sty;
		if ((cell = map[mi]) == C_EMPTY)
			goto loop;
		side = 1;
		if (cell >= C_DOOR) {
			wl = px + (((long)(sdy - (ddy >> 1)) * rdx) >> 14);
			if ((int)(wl >> 8) != (mi & (MAPW - 1)))
				goto loop;
			u = (int)wl & 255;
			if (u < (dp = doorpos[mi]))
				goto loop;
			u -= dp;
			perp = sdy - (ddy >> 1);
			goto hit;
		}
		perp = sdy - ddy;
		u = (int)(px + (((long)perp * rdx) >> 14)) & 255;
		if (rdy < 0)
			u = 255 - u;
	}
hit:
	if (perp < 24)
		perp = 24;
	zbuf[r] = perp;

	/* wall height in rows: (VW/2)/0.66 per cell at distance 1 */
	h = (int)(HSCALE / perp);
	if (h > 4 * VH)
		h = 4 * VH;
	top = VMID - (h >> 1);
	light = lighttab[(perp >> 7) & 63];
	if (side)
		light = (light * 3) >> 2;
	tex = cell == C_DOOR ? T_DOOR : cell == C_LOCK ? T_LOCK :
		(cell - 1) & (NTEX - 1);
	tp = texs[tex][u >> 5];
	lp = shadetab[light];

	ep = rend[r];
	sp = rsh[r];
	n = 0;
	/* ceiling bands down to the wall top */
	for (k = 0; ceilend[k] < top; k++) {
		*ep++ = ceilend[k];
		*sp++ = ceilsh[k];
	}
	e = top < 0 ? 0 : top;
	*ep++ = e;
	*sp++ = ceilsh[k];
	if (h > 12) {
		*ep++ = e + 1;
		*sp++ = 0;		/* dark edge on the wall top */
	}
	/* eight wall cells, ends stepped in eighths of a row; a short
	   wall takes every second (or fourth) texel, so fewer runs */
	n = h > 64 ? 1 : h > 20 ? 2 : 4;
	pos8 = top << 3;
	for (k = 0; k < 8; k += n) {
		pos8 += h * n;
		e = pos8 >> 3;
		if (e < 0)
			e = 0;
		else if (e > VH)
			e = VH;
		*ep++ = e;
		*sp++ = lp[tp[k]];
	}
	/* floor bands below the wall */
	for (k = 0; k < NFL; k++)
		if (flend[k] > e) {
			*ep++ = flend[k];
			*sp++ = flsh[k];
		}
}

#endif

#ifdef NOASM
/*
 * Merge each byte column's two run lists into fb.  The machine uses
 * the same routine hand-written in fill.s.
 */
fillall()
{
	int b;

	for (b = 0; b < VWB; b++)
		fillcol(b);
}

/* low detail: one run list a byte column, the shade byte is the
   pattern index (shade in both nibbles) */
fillall1()
{
	register unsigned char *p;
	register int r, b;
	unsigned char *e, *sp, *c;

	for (b = 0; b < VWB; b++) {
		p = &fb[0][SCR_X + b];
		e = rend[b];
		sp = rsh[b];
		for (r = 0; r < VH; e++, sp++) {
			c = pat2[*sp];
			for (; r < *e; r++) {
				*p = c[r & 3];
				p += FBP;
			}
		}
	}
}

fillcol(b)
int b;
{
	register unsigned char *p;
	register int r, e;
	unsigned char *le, *ls, *re, *rs;
	unsigned char *a, *c;
	unsigned char c0, c1, c2, c3;

	p = &fb[0][SCR_X + b];
	r = 0;
	le = rend[2 * b];
	ls = rsh[2 * b];
	re = rend[2 * b + 1];
	rs = rsh[2 * b + 1];
	while (r < VH) {
		e = *le < *re ? *le : *re;
		if (e > r) {
			a = patl[*ls & 15];
			c = patr[*rs & 15];
			c0 = a[0] | c[0];
			c1 = a[1] | c[1];
			c2 = a[2] | c[2];
			c3 = a[3] | c[3];
			/* rows r..e-1: align to a multiple of 4, then unroll */
			switch (r & 3) {
			case 1:
				*p = c1; p += FBP;
				if (++r == e)
					break;
			case 2:
				*p = c2; p += FBP;
				if (++r == e)
					break;
			case 3:
				*p = c3; p += FBP;
				++r;
			}
			while (r + 4 <= e) {
				*p = c0; p += FBP;
				*p = c1; p += FBP;
				*p = c2; p += FBP;
				*p = c3; p += FBP;
				r += 4;
			}
			if (r < e) {
				*p = c0; p += FBP;
				if (++r < e) {
					*p = c1; p += FBP;
					if (++r < e) {
						*p = c2; p += FBP;
						++r;
					}
				}
			}
		}
		if (*le == e) {
			le++;
			ls++;
		}
		if (*re == e) {
			re++;
			rs++;
		}
	}
}
#endif

/*
 * Draw sprites, far to near, masked by zbuf.
 */
#ifdef NOASM
#define MULS(a, b)	((long)(a) * (b))
#define DIVS(n, d)	((int)((n) / (d)))
#else
/* blit.s: 16x16->32 mult and 32/16 div (quotient must fit an int) */
extern long muls();
#define MULS(a, b)	muls(a, b)
#define DIVS(n, d)	divs((long)(n), d)
#endif

drawsprites()
{
	int i, j, k, t, n, sx, sy, depth, lat, h, top, c0, c1, c, tu, v;
	int ra, rb, s, light, w, sh;
	int ord[MAXSPR], dep[MAXSPR], lats[MAXSPR];
	int rows[17];
	unsigned char spal[16];
	unsigned char m, nm, *pt, *p;
	unsigned char *col;

	n = 0;
	for (i = 0; i < nspr; i++) {
		sx = sprx[i] - px;
		sy = spry[i] - py;
		depth = (int)((MULS(cdx, sx) + MULS(cdy, sy)) >> 14);
		if (depth < 40)
			continue;
		/* far to the side (|lat| >= 16 depth puts the centre more
		 * than 18 view widths out): never on screen, and the
		 * projection below needs |lat| * 100 * NRAY/2 / depth to fit
		 * an int */
		lat = (int)((MULS(cdx, sy) - MULS(cdy, sx)) >> 14);
		if ((lat < 0 ? -lat : lat) >> 4 >= depth)
			continue;
		/* insertion sort, far first */
		for (j = n; j > 0 && dep[j - 1] < depth; j--) {
			dep[j] = dep[j - 1];
			ord[j] = ord[j - 1];
			lats[j] = lats[j - 1];
		}
		dep[j] = depth;
		ord[j] = i;
		lats[j] = lat;
		n++;
	}
	for (k = 0; k < n; k++) {
		i = ord[k];
		depth = dep[k];
		lat = lats[k];
		/* ray coordinate of the centre: NRAY/2 * (1 + lat/(0.66 depth));
		 * (x/depth)/66 truncates exactly as x/(66 depth) */
		c = NRAY / 2 + DIVS(MULS(lat, NRAY / 2 * 100), depth) / 66;
		h = DIVS(HSCALE, depth);
		if (h > 4 * VH)
			h = 4 * VH;
		w = h >> 2;		/* rays across: square sprite */
		if (w < 1)
			w = 1;
		c0 = c - (w >> 1);
		c1 = c0 + w;
		top = VMID - (h >> 1);
		light = lighttab[(depth >> 7) & 63];
		j = 0;
		for (c = c0 < 0 ? 0 : c0; c < c1 && c < NRAY; c++) {
			if (zbuf[c] <= depth)
				continue;
			if (!j) {
				/* once per visible sprite, not per texel: row
				 * ends (h <= 4*VH, so h*16 fits an int) and
				 * the lit shades */
				j = 1;
				for (v = 0, t = 0; v <= 16; v++, t += h) {
					ra = top + (t >> 4);
					rows[v] = ra < 0 ? 0 : ra > VH ? VH : ra;
				}
				for (s = 0; s < 15; s++)
					spal[s] = shadetab[light][nibsh[s]] & 15;
			}
			tu = ((c - c0) * 16) / w;
			m = (c & 1) ? 0x0F : 0xF0;
			nm = ~m;
			sh = (tu & 1) ? 0 : 4;
			for (v = 0; v < 16; v++) {
				col = sprpix[sprimg[i]][v];
				s = (col[tu >> 1] >> sh) & 15;
				if (s == 15)
					continue;
				s = spal[s];
				ra = rows[v];
				rb = rows[v + 1];
				pt = (c & 1) ? patr[s] : patl[s];
				p = &fb[ra][SCR_X + (c >> 1)];
				for (t = ra; t < rb; t++) {
					*p = (*p & nm) | pt[t & 3];
					p += FBP;
				}
			}
		}
	}
}

/*
 * Detail: 0 casts a ray per 4 pixels, 1 a ray per byte (8 pixels),
 * which halves the rays and lets the fill skip the merge.
 */
setdetail(lo)
int lo;
{
	register int r;

	lowdet = lo;
	ncast = lo ? VWB : NRAY;
	for (r = 0; r < ncast; r++)
		camtab[r] = (int)(((long)(2 * r + 1 - ncast) * 16384L) / ncast);
}

/*
 * Render one frame into fb.
 */
render()
{
	register int b;

	cdx = COS(pang);
	cdy = SIN(pang);
	cplx = DIVS(MULS(-cdy, 66), 100);
	cply = DIVS(MULS(cdx, 66), 100);
#ifdef BOOT
	pltick();		/* the boot build's clock is polled (plat.c) */
#endif
#ifdef NOASM
	for (b = 0; b < ncast; b++)
		castray(b);
#else
	castall();		/* dda.s */
#endif
#ifdef BOOT
	pltick();
#endif
	if (lowdet) {
#ifdef NOASM
		for (b = VWB - 1; b >= 0; b--)	/* the sprites want a depth a ray */
			zbuf[2 * b + 1] = zbuf[2 * b] = zbuf[b];
#endif
		fillall1();
	} else
		fillall();
#ifdef BOOT
	pltick();
#endif
	drawsprites();
}

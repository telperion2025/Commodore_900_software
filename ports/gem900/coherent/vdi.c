/*
 * vdi.c - GEM VDI drawing primitives for the C900 hi-res bitmap.
 *
 * K&R C for Coherent 0.7.3 cc (16-bit int, no prototypes). The GEM
 * screen drivers were always machine-specific assembly; this is the
 * C900's driver, written fresh against the VDI's documented semantics
 * (writing modes, fill styles, line styles, the 8x16 system font).
 *
 * Screen: 1024x800, 1 bit per pixel, 128 bytes per row, MSB leftmost.
 * Bit sense: the Coherent console clears the screen to 1 bits and draws
 * text with 0 bits (white paper, black ink, as the hi-res window shows
 * it), so GEM colour 1 (black) is a 0 bit. Internally everything is
 * computed in INK bits (1 = black) and stored inverted.
 *
 * Under Coherent the kernel maps the bitmap into every process as
 * segments 0x3A (rows 0-511) and 0x3B (rows 512-799). Built with
 * -DHOSTFB on a host compiler, the screen is a plain array instead and
 * vdi_dump() writes it out as a PBM, so drawing can be checked off-line.
 */

#define V_W	1024
#define V_H	800
#define V_PITCH	128

/* writing modes (vswr_mode) */
#define MD_REPLACE	1
#define MD_TRANS	2
#define MD_XOR		3
#define MD_ERASE	4

/* fill interior styles (vsf_interior) */
#define FIS_HOLLOW	0
#define FIS_SOLID	1
#define FIS_PATTERN	2

#include "vfont.h"

int vtclip();

#ifdef HOSTFB
static char hostfb[V_H * V_PITCH];
#define FBROW(y) (hostfb + (y) * V_PITCH)
#else
#define FBROW(y) ((y) < 512 ? (char *)0x3A000000L + ((unsigned)(y) << 7) \
	: (char *)0x3B000000L + ((unsigned)((y) - 512) << 7))
#endif

/* current attributes (one workstation) */
int v_mode = MD_REPLACE;
int v_lcolor = 1, v_lstyle = 0xFFFF;
int v_fcolor = 1, v_finterior = FIS_SOLID, v_fperim = 1;
int v_tcolor = 1;
int v_cx1 = 0, v_cy1 = 0, v_cx2 = V_W - 1, v_cy2 = V_H - 1;
int v_fpat[16];		/* 16x16 fill pattern, MSB leftmost, 1 = ink */

static int lmask[8] = { 0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 0x07, 0x03, 0x01 };
static int rmask[8] = { 0x80, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE, 0xFF };

/*
 * Combine source ink bits s into the screen byte at p for the pixels
 * selected by m, honouring the writing mode. fg says whether s is drawn
 * in black (colour 1) or white (colour 0).
 */
int vput(p, m, s, fg)
char *p;
int m, s, fg;
{
	int ink;

	ink = ~*p & 0xFF;
	m &= 0xFF;
	s &= 0xFF;
	switch (v_mode) {
	case MD_REPLACE:
		ink = (ink & ~m) | ((fg ? s : 0) & m);
		break;
	case MD_TRANS:
		if (fg)
			ink |= s & m;
		else
			ink &= ~(s & m);
		break;
	case MD_XOR:
		ink ^= s & m;
		break;
	case MD_ERASE:
		if (fg)
			ink |= ~s & m;
		else
			ink &= ~(~s & m);
		break;
	}
	*p = ~ink;
	return 0;
}

/* horizontal span x1..x2 on row y with a 16-bit pattern word */
int vhspan(x1, x2, y, pat, fg)
int x1, x2, y, pat, fg;
{
	char *row;
	int b1, b2, b, s;

	if (y < v_cy1 || y > v_cy2)
		return 0;
	if (x1 > x2) {
		b = x1; x1 = x2; x2 = b;
	}
	if (x1 < v_cx1)
		x1 = v_cx1;
	if (x2 > v_cx2)
		x2 = v_cx2;
	if (x1 > x2)
		return 0;
	row = FBROW(y);
	b1 = x1 >> 3;
	b2 = x2 >> 3;
	for (b = b1; b <= b2; b++) {
		s = (b & 1) ? pat : (pat >> 8);
		if (b == b1 && b == b2)
			vput(row + b, lmask[x1 & 7] & rmask[x2 & 7], s, fg);
		else if (b == b1)
			vput(row + b, lmask[x1 & 7], s, fg);
		else if (b == b2)
			vput(row + b, rmask[x2 & 7], s, fg);
		else
			vput(row + b, 0xFF, s, fg);
	}
	return 0;
}

int vpixel(x, y, fg)
int x, y, fg;
{
	if (x < v_cx1 || x > v_cx2 || y < v_cy1 || y > v_cy2)
		return 0;
	vput(FBROW(y) + (x >> 3), 0x80 >> (x & 7), 0xFF, fg);
	return 0;
}

/* --------------------------------------------------- attributes */

int d_clip(on, x1, y1, x2, y2)
int on, x1, y1, x2, y2;
{
	if (!on) {
		v_cx1 = 0; v_cy1 = 0; v_cx2 = V_W - 1; v_cy2 = V_H - 1;
		return 0;
	}
	v_cx1 = x1 < 0 ? 0 : x1;
	v_cy1 = y1 < 0 ? 0 : y1;
	v_cx2 = x2 >= V_W ? V_W - 1 : x2;
	v_cy2 = y2 >= V_H ? V_H - 1 : y2;
	return 0;
}

/* d_fstyle (vsf_style) for FIS_PATTERN: GEM's dither ramp 1..8 (8 = solid) */
int d_fstyle(n)
int n;
{
	int y, a, b;

	switch (n) {
	case 1: a = 0x8080; b = 0x0000; break;	/* sparse dots */
	case 2: a = 0x8888; b = 0x0000; break;
	case 3: a = 0x8888; b = 0x2222; break;
	case 4: a = 0xAAAA; b = 0x5555; break;	/* 50% grey (desktop) */
	case 5: a = 0xAAAA; b = 0xFFFF; break;
	case 6: a = 0xEEEE; b = 0xFFFF; break;
	case 7: a = 0x7F7F; b = 0xFFFF; break;
	default: a = 0xFFFF; b = 0xFFFF; break;
	}
	for (y = 0; y < 16; y++)
		v_fpat[y] = (y & 1) ? b : a;
	if (n == 1)
		for (y = 0; y < 16; y++)
			v_fpat[y] = (y & 3) == 0 ? (y & 4 ? 0x0808 : 0x8080) : 0;
	return 0;
}

/* --------------------------------------------------- output */

/* d_recfl (vr_recfl): fill a rectangle with the current fill attributes */
int d_recfl(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
	int y, t;

	if (y1 > y2) {
		t = y1; y1 = y2; y2 = t;
	}
	for (y = y1; y <= y2; y++) {
		if (v_finterior == FIS_HOLLOW)
			vhspan(x1, x2, y, 0xFFFF, 0);
		else if (v_finterior == FIS_SOLID)
			vhspan(x1, x2, y, 0xFFFF, v_fcolor);
		else
			vhspan(x1, x2, y, v_fpat[y & 15], v_fcolor);
	}
	return 0;
}

/* d_pline segment (v_pline): Bresenham with the 16-bit line style */
int vline(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
	int dx, dy, sx, sy, err, e2, bit;

	if (y1 == y2 && v_lstyle == (int)0xFFFF)
		return vhspan(x1, x2, y1, 0xFFFF, v_lcolor);
	dx = x2 > x1 ? x2 - x1 : x1 - x2;
	dy = y2 > y1 ? y2 - y1 : y1 - y2;
	sx = x1 < x2 ? 1 : -1;
	sy = y1 < y2 ? 1 : -1;
	err = dx - dy;
	bit = 0;
	for (;;) {
		if (v_lstyle & ((unsigned)0x8000 >> (bit & 15)))
			vpixel(x1, y1, v_lcolor);
		bit++;
		if (x1 == x2 && y1 == y2)
			break;
		e2 = err + err;
		if (e2 > -dy) {
			err -= dy;
			x1 += sx;
		}
		if (e2 < dx) {
			err += dx;
			y1 += sy;
		}
	}
	return 0;
}

/* v_pline: n points in pts[] as x,y pairs */
int d_pline(n, pts)
int n;
int *pts;
{
	int i;

	for (i = 0; i + 1 < n; i++)
		vline(pts[2 * i], pts[2 * i + 1], pts[2 * i + 2], pts[2 * i + 3]);
	return 0;
}

/* d_bar (v_bar): filled rectangle plus perimeter if enabled */
int d_bar(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
	int pts[10], oc, os;

	d_recfl(x1, y1, x2, y2);
	if (!v_fperim)
		return 0;
	oc = v_lcolor; os = v_lstyle;
	v_lcolor = v_fcolor ? v_fcolor : 1;
	v_lstyle = 0xFFFF;
	pts[0] = x1; pts[1] = y1; pts[2] = x2; pts[3] = y1;
	pts[4] = x2; pts[5] = y2; pts[6] = x1; pts[7] = y2;
	pts[8] = x1; pts[9] = y1;
	d_pline(5, pts);
	v_lcolor = oc; v_lstyle = os;
	return 0;
}

/*
 * d_gtext (v_gtext): 8x16 system font, (x,y) = top-left of the first cell (GEM
 * aligns on the baseline by default; the AES uses top alignment via
 * vst_alignment, which is what this matches).
 */
int d_gtext(x, y, s)
int x, y;
char *s;
{
	int c, r, g, sh, b;
	char *glyph;
	static char boxg[16] = { 0, 0, 126, 66, 66, 66, 66, 66, 66, 66, 66,
		126, 0, 0, 0, 0 };
	/* 0x13: GEM's menu-divider segment (the AES turns "----" into it) */
	static char lineg[16] = { 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0,
		0, 0, 0, 0 };
	/* the window gadgets, at the codes the AES's frame objects use */
	static char gadg[7][16] = {
		/* 0x06 sizer: a small square in the corner of a big one */
		{ 0, 0, 0, -2, -126, -126, -126, -98, -110, -110, -2, 0,
		  0, 0, 0, 0 },
		/* 0x07 fuller: a square inside a square */
		{ 0, 0, 0, -2, -126, -70, -86, -86, -70, -126, -2, 0,
		  0, 0, 0, 0 },
		/* 0x0C up arrow */
		{ 0, 0, 0, 16, 56, 124, -2, 56, 56, 56, 56, 0, 0, 0, 0, 0 },
		/* 0x0D down arrow */
		{ 0, 0, 0, 56, 56, 56, 56, -2, 124, 56, 16, 0, 0, 0, 0, 0 },
		/* 0x0E right arrow */
		{ 0, 0, 0, 16, 24, -4, -2, -4, 24, 16, 0, 0, 0, 0, 0, 0 },
		/* 0x0F left arrow */
		{ 0, 0, 0, 16, 48, 126, -2, 126, 48, 16, 0, 0, 0, 0, 0, 0 },
		/* 0x12 closer: a cross */
		{ 0, 0, 0, -126, 68, 40, 16, 40, 68, -126, 0, 0, 0, 0, 0, 0 }
	};

	for (; *s; s++, x += 8) {
		c = *s & 0x7F;
		if (c >= 32 && c <= 126)
			glyph = vfont + (c - 32) * 16;
		else if (c == 0x13)
			glyph = lineg;
		else if (c == 6 || c == 7)
			glyph = gadg[c - 6];
		else if (c >= 0x0C && c <= 0x0F)
			glyph = gadg[c - 0x0C + 2];
		else if (c == 0x12)
			glyph = gadg[6];
		else
			glyph = boxg;
		if (x + 7 < v_cx1 || x > v_cx2)
			continue;
		sh = x & 7;
		b = x >> 3;
		for (r = 0; r < 16; r++) {
			if (y + r < v_cy1 || y + r > v_cy2)
				continue;
			g = glyph[r] & 0xFF;
			/* in REPLACE mode the cell background is painted too */
			if (sh == 0) {
				if (x >= v_cx1 && x + 7 <= v_cx2)
					vput(FBROW(y + r) + b, 0xFF, g, v_tcolor);
				else
					vtclip(x, y + r, g);
			} else if (x >= v_cx1 && x + 7 <= v_cx2) {
				vput(FBROW(y + r) + b, 0xFF >> sh, g >> sh, v_tcolor);
				vput(FBROW(y + r) + b + 1, (0xFF << (8 - sh)) & 0xFF,
					(g << (8 - sh)) & 0xFF, v_tcolor);
			} else
				vtclip(x, y + r, g);
		}
	}
	return 0;
}

/* a glyph row that straddles the clip edge: per pixel */
int vtclip(x, y, g)
int x, y, g;
{
	int i, xx;

	for (i = 0; i < 8; i++) {
		xx = x + i;
		if (xx < v_cx1 || xx > v_cx2)
			continue;
		vput(FBROW(y) + (xx >> 3), 0x80 >> (xx & 7),
			(g & (0x80 >> i)) ? 0xFF : 0, v_tcolor);
	}
	return 0;
}

/*
 * d_cpyfm (vro_cpyfm), screen to screen, mode S_ONLY (3): copy the w x h block at
 * (sx,sy) to (dx,dy). Rows are walked in the safe order for overlap.
 */
int d_cpyfm(sx, sy, dx, dy, w, h)
int sx, sy, dx, dy, w, h;
{
	int r, i, ys, yd, step, x, bit;
	char *ps, *pd;

	if (dy > sy) {
		ys = sy + h - 1; yd = dy + h - 1; step = -1;
	} else {
		ys = sy; yd = dy; step = 1;
	}
	for (r = 0; r < h; r++, ys += step, yd += step) {
		if (yd < v_cy1 || yd > v_cy2)
			continue;
		ps = FBROW(ys);
		pd = FBROW(yd);
		if (((sx | dx | w) & 7) == 0 && dx >= v_cx1 && dx + w - 1 <= v_cx2) {
			/* byte-aligned fast path */
			if (dx <= sx)
				for (i = 0; i < (w >> 3); i++)
					pd[(dx >> 3) + i] = ps[(sx >> 3) + i];
			else
				for (i = (w >> 3) - 1; i >= 0; i--)
					pd[(dx >> 3) + i] = ps[(sx >> 3) + i];
			continue;
		}
		for (i = 0; i < w; i++) {
			x = dx <= sx ? i : w - 1 - i;
			if (dx + x < v_cx1 || dx + x > v_cx2)
				continue;
			bit = ps[(sx + x) >> 3] & (0x80 >> ((sx + x) & 7));
			if (bit)
				pd[(dx + x) >> 3] |= 0x80 >> ((dx + x) & 7);
			else
				pd[(dx + x) >> 3] &= ~(0x80 >> ((dx + x) & 7));
		}
	}
	return 0;
}

/* d_clrwk (v_clrwk): clear the whole screen to white */
int d_clrwk()
{
	int y, i;
	char *row;

	for (y = 0; y < V_H; y++) {
		row = FBROW(y);
		for (i = 0; i < V_PITCH; i++)
			row[i] = -1;
	}
	return 0;
}

#ifdef HOSTFB
#include <stdio.h>
int vdi_dump(name)
char *name;
{
	FILE *f;
	int i;

	f = fopen(name, "wb");
	if (f == NULL)
		return -1;
	fprintf(f, "P4\n%d %d\n", V_W, V_H);
	for (i = 0; i < V_H * V_PITCH; i++)
		fputc(~hostfb[i] & 0xFF, f);	/* PBM: 1 = black */
	fclose(f);
	return 0;
}
#endif

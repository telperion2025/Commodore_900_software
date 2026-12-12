/*
 * c9gfx.c - tile and text screen for Umoria on the C900 (see c9gfx.h).
 * K&R C for Coherent cc. GPL-3.0-or-later.
 */
#include <stdio.h>
#include "c9gfx.h"

#define FB_BASE		0x3E0000L
#define FB_PITCH	128
#define FB_H		800
#define BAND		32
#define NBANDS		(FB_H / BAND)
#define MAP_PX_H	(GX_MAPH * 32)		/* 608 */
#define PANEL_X		98			/* byte column of the panel */
#define PANEL_Y		8
#define MSG_Y		(MAP_PX_H + 12)
#define ROW_PITCH	20
#define PG_X		8			/* byte column of the page */
#define PG_Y		16
#define PG_PITCH	24
#define MAXTILES	128
#ifndef GX_MEMDEV
#define GX_MEMDEV	"/dev/mem"
#endif

int open(), read(), write(), close();
long lseek();

static int memfd = -1;
static char tiles[MAXTILES * 32];
static char font[95 * 16];
static unsigned dbl[256];		/* byte -> 16 bits, each bit doubled */
static char mapt[GX_MAPH][GX_MAPW];
static char ptext[GX_PROWS][GX_PCOLS];
static char mtext[GX_MROWS][GX_MCOLS];
static char pgtext[GX_PGROWS][GX_PGCOLS];
static int pgmode;
static char dirty[NBANDS];
static char buf[BAND * FB_PITCH];

static int loadfile(name, dst, max)
char *name, *dst;
int max;
{
	int fd, n;

	if ((fd = open(name, 0)) < 0)
		return (-1);
	n = read(fd, dst, max);
	close(fd);
	return (n);
}

int gx_open(tilefile, fontfile)
char *tilefile, *fontfile;
{
	int i, b;
	unsigned v, m;

	if (loadfile(tilefile, tiles, sizeof tiles) < 32)
		return (-1);
	if (loadfile(fontfile, font, sizeof font) != sizeof font)
		return (-1);
	/* m is unsigned so the shift is logical: on Coherent 0xC000 is a
	 * negative int and 0xC000 >> 2 would smear the sign bit */
	for (i = 0; i < 256; i++) {
		v = 0;
		m = 0xC000;
		for (b = 0; b < 8; b++) {
			if (i & (0x80 >> b))
				v |= m;
			m >>= 2;
		}
		dbl[i] = v;
	}
	if ((memfd = open(GX_MEMDEV, 2)) < 0)
		return (-1);
	gx_clrpanel();
	gx_clrmsg();
	for (i = 0; i < GX_MAPH; i++)
		for (b = 0; b < GX_MAPW; b++)
			mapt[i][b] = 0;
	gx_redraw();
	return (0);
}

void gx_close()
{
	if (memfd >= 0)
		close(memfd);
	memfd = -1;
}

void gx_redraw()
{
	int i;

	for (i = 0; i < NBANDS; i++)
		dirty[i] = 1;
}

static void touch(y0, h)
int y0, h;
{
	int b;

	for (b = y0 / BAND; b <= (y0 + h - 1) / BAND && b < NBANDS; b++)
		dirty[b] = 1;
}

void gx_tile(x, y, t)
int x, y, t;
{
	if (x < 0 || y < 0 || x >= GX_MAPW || y >= GX_MAPH)
		return;
	if (mapt[y][x] == t)
		return;
	mapt[y][x] = t;
	dirty[y] = 1;		/* map row y is exactly band y */
}

static void puttext(line, cols, col, s)
char *line, *s;
int cols, col;
{
	while (*s && col < cols)
		line[col++] = *s++;
}

void gx_panel(row, col, s)
int row, col;
char *s;
{
	if (row < 0 || row >= GX_PROWS)
		return;
	puttext(ptext[row], GX_PCOLS, col, s);
	touch(PANEL_Y + row * ROW_PITCH, 16);
}

void gx_msg(row, col, s)
int row, col;
char *s;
{
	if (row < 0 || row >= GX_MROWS)
		return;
	puttext(mtext[row], GX_MCOLS, col, s);
	touch(MSG_Y + row * ROW_PITCH, 16);
}

void gx_clrpanel()
{
	int r, c;

	for (r = 0; r < GX_PROWS; r++)
		for (c = 0; c < GX_PCOLS; c++)
			ptext[r][c] = ' ';
	touch(0, MAP_PX_H);
}

void gx_page(on)
int on;
{
	int r, c;

	if (on == pgmode)
		return;
	pgmode = on;
	if (on)
		for (r = 0; r < GX_PGROWS; r++)
			for (c = 0; c < GX_PGCOLS; c++)
				pgtext[r][c] = ' ';
	touch(0, MAP_PX_H);
}

void gx_ptext(row, col, s)
int row, col;
char *s;
{
	if (row < 0 || row >= GX_PGROWS)
		return;
	puttext(pgtext[row], GX_PGCOLS, col, s);
	touch(PG_Y + row * PG_PITCH, 16);
}

void gx_clrmsg()
{
	int r, c;

	for (r = 0; r < GX_MROWS; r++)
		for (c = 0; c < GX_MCOLS; c++)
			mtext[r][c] = ' ';
	touch(MAP_PX_H, FB_H - MAP_PX_H);
}

/* one 8-pixel glyph row of character ch, scanline gy of the glyph */
static int glyph(ch, gy)
int ch, gy;
{
	int c, v;

	c = ch & 0x7F;
	if (c < 32 || c > 126)
		c = ' ';
	v = font[(c - 32) * 16 + gy] & 0xFF;
	if (ch & GX_INVERSE)
		v ^= 0xFF;
	return (v);
}

static void textline(p, text, cols, gy)
char *p, *text;
int cols, gy;
{
	int c;

	for (c = 0; c < cols; c++)
		p[c] = glyph(text[c], gy);
}

static void band(b)
int b;
{
	int y, ly, x, r, ty;
	unsigned w;
	char *p, *t;

	for (ly = 0; ly < BAND; ly++) {
		y = b * BAND + ly;
		p = &buf[ly * FB_PITCH];
		for (x = 0; x < FB_PITCH; x++)
			p[x] = 0;
		if (y < MAP_PX_H && pgmode) {
			r = (y - PG_Y) / PG_PITCH;
			if (y >= PG_Y && r < GX_PGROWS &&
			    (y - PG_Y) % PG_PITCH < 16)
				textline(p + PG_X, pgtext[r], GX_PGCOLS,
				    (y - PG_Y) % PG_PITCH);
		} else if (y < MAP_PX_H) {
			ty = ly >> 1;			/* tile row, art is 2x */
			for (x = 0; x < GX_MAPW; x++) {
				t = &tiles[(mapt[b][x] & 0x7F) * 32 + ty * 2];
				w = dbl[t[0] & 0xFF];
				p[4 * x] = w >> 8;
				p[4 * x + 1] = w;
				w = dbl[t[1] & 0xFF];
				p[4 * x + 2] = w >> 8;
				p[4 * x + 3] = w;
			}
		}
		if (y < MAP_PX_H) {
			p[96] = 0x0C;			/* panel rule at x 772 */
			r = (y - PANEL_Y) / ROW_PITCH;
			if (y >= PANEL_Y && r < GX_PROWS &&
			    (y - PANEL_Y) % ROW_PITCH < 16)
				textline(p + PANEL_X, ptext[r], GX_PCOLS,
				    (y - PANEL_Y) % ROW_PITCH);
		} else if (y == MAP_PX_H + 4 || y == MAP_PX_H + 5) {
			for (x = 0; x < FB_PITCH; x++)
				p[x] = 0xFF;		/* message rule */
		} else if (y >= MSG_Y) {
			r = (y - MSG_Y) / ROW_PITCH;
			if (r < GX_MROWS && (y - MSG_Y) % ROW_PITCH < 16)
				textline(p, mtext[r], GX_MCOLS,
				    (y - MSG_Y) % ROW_PITCH);
		}
	}
	lseek(memfd, FB_BASE + (long)b * BAND * FB_PITCH, 0);
	write(memfd, buf, BAND * FB_PITCH);
}

void gx_flush()
{
	int b;

	if (memfd < 0)
		return;
	for (b = 0; b < NBANDS; b++)
		if (dirty[b]) {
			band(b);
			dirty[b] = 0;
		}
}

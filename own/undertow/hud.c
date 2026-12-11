/*
 * hud.c - status bar under the view and a message line above it,
 * drawn with an 8x8 font at double size into small row buffers and
 * sent to the screen only when they change.
 */
#include "ray.h"
#include "font.h"

#define HROWS	20
#define HUD_Y	(SCR_Y + VH + 12)	/* status bar */
#define MSG_Y	(SCR_Y - 32)		/* message line */
#define FB_BASE 0x3E0000L

long lseek();
int write();
extern int memfd;
extern char *hudword[];		/* data.c: labels for the status bar */

static unsigned char hbuf[HROWS][VWB];	/* the view's width only */
static char msgtext[40];
static int msgtime;

/* 8x8 text at byte column col, each row doubled: 8x16 characters */
static dtext(buf, col, s)
unsigned char buf[][VWB];
int col;
char *s;
{
	int c, y;
	unsigned char *g;

	for (; *s && col < VWB; s++, col++) {
		c = *s;
		if (c >= 'a' && c <= 'z')
			c -= 32;
		if (c < 32 || c > 95)
			c = 32;
		g = font8[c - 32];
		for (y = 0; y < 8; y++) {
			buf[2 + 2 * y][col] = g[y];
			buf[3 + 2 * y][col] = g[y];
		}
	}
}

static clearbuf()
{
	register unsigned char *p;
	register int n;

	p = hbuf[0];
	for (n = HROWS * VWB; n > 0; n--)
		*p++ = 0;
}

static putrows(y)
int y;
{
	int i;
	long off;

	off = FB_BASE + (long)y * FBP + SCR_X;
	for (i = 0; i < HROWS; i++, off += FBP) {
		lseek(memfd, off, 0);
		write(memfd, hbuf[i], VWB);
	}
}

static char *num(n, s)
int n;
char *s;
{
	char t[8];
	int i;

	i = 0;
	do {
		t[i++] = '0' + n % 10;
		n /= 10;
	} while (n > 0 && i < 7);
	while (i > 0)
		*s++ = t[--i];
	*s = 0;
	return s;
}

static char *cat(d, s)
char *d, *s;
{
	while (*s)
		*d++ = *s++;
	*d = 0;
	return d;
}

/* redraw the status bar */
hudsay()
{
	char line[64], *p, *sep;

	clearbuf();
	/* a narrow view drops the floor number and the double spaces */
	sep = VWB >= 40 ? "  " : " ";
	p = cat(line, hudword[0]);
	p = num(health, p);
	p = cat(p, sep);
	p = cat(p, hudword[1]);
	p = num(ammo, p);
	p = cat(p, sep);
	p = cat(p, hudword[2]);
	p = num(keys, p);
	p = cat(p, sep);
	if (VWB >= 40) {
		p = cat(p, hudword[3]);
		p = num(level + 1, p);
		p = cat(p, sep);
	}
	p = num(score, p);
	dtext(hbuf, 0, line);
	dtext(hbuf, VWB - 4, weapon ? hudword[5] : hudword[4]);
	putrows(HUD_Y);
}

/* show a message above the view for a few frames */
message(s)
char *s;
{
	int i;

	for (i = 0; i < 39 && s[i]; i++)
		msgtext[i] = s[i];
	msgtext[i] = 0;
	clearbuf();
	dtext(hbuf, (VWB - i) / 2, msgtext);
	putrows(MSG_Y);
	msgtime = 12;
}

/* once a frame: expire the message */
hudtick()
{
	if (msgtime > 0 && --msgtime == 0) {
		clearbuf();
		putrows(MSG_Y);
	}
}

/* 16x16 text (the font doubled both ways) into the view at row y */
static unsigned char dbl4[16] = {
	0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F,
	0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF
};

bigtext(y, s)
int y;
char *s;
{
	int n, col, c, r;
	unsigned char *g, *p;

	for (n = 0; s[n]; n++)
		;
	col = SCR_X + (VWB - 2 * n) / 2;
	for (; *s; s++, col += 2) {
		c = *s;
		if (c >= 'a' && c <= 'z')
			c -= 32;
		if (c < 32 || c > 95)
			c = 32;
		g = font8[c - 32];
		for (r = 0; r < 8; r++) {
			p = &fb[y + 2 * r][col];
			p[0] = dbl4[g[r] >> 4];
			p[1] = dbl4[g[r] & 15];
			p[FBP] = p[0];
			p[FBP + 1] = p[1];
		}
	}
}

/* 8x8 text centred in the view at row y */
smalltext(y, s)
int y;
char *s;
{
	int n, col, c, r;
	unsigned char *g;

	for (n = 0; s[n]; n++)
		;
	col = SCR_X + (VWB - n) / 2;
	for (; *s; s++, col++) {
		c = *s;
		if (c >= 'a' && c <= 'z')
			c -= 32;
		if (c < 32 || c > 95)
			c = 32;
		g = font8[c - 32];
		for (r = 0; r < 8; r++)
			fb[y + r][col] = g[r];
	}
}

/* clear the view to black */
fbclear()
{
	register unsigned char *p;
	register int n;

	p = fb[0];
	for (n = VH * FBP; n > 0; n--)
		*p++ = 0;
}

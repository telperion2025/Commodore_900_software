/*
 * term.c - the terminal screen: a 96x40 glass teletype drawn into
 * the hi-res bitmap, a status bar above it and a tide gauge below.
 */
#include <stdio.h>
#include "tw.h"

int open();
int read();
int close();

char tbuf[TROWS][TCOLS + 1];  /* what the terminal shows */
int crow, ccol;  /* the cursor */
int cursor_on = 1;  /* 0 while the screen is shifted */

/* The frame around the text (BZ_) and the tide gauge below it (GY). */
#define BZ_X0 (TX - 14)
#define BZ_X1 (TX + TCOLS * 8 + 13)
#define BZ_Y0 (TY - 12)
#define BZ_Y1 (TY + TROWS * 16 + 11)
#define GY0   736
#define GY1   791

/* Empty the terminal and put the cursor at the top left. Each row ends in a
 * zero byte, so gtext() can draw it as a string.
 */
void tclear()
{
	int r, c;

	for (r = 0; r < TROWS; r++) {
		for (c = 0; c < TCOLS; c++)
			tbuf[r][c] = ' ';
		tbuf[r][TCOLS] = 0;
	}
	crow = ccol = 0;
	markdirty(TY, TY + TROWS * 16 - 1);
}

/* Text row r must be drawn again. A text row is as high as a band and lies
 * on a band boundary, so this is always just one band.
 */
static void rowdirty(r)
int r;
{
	markdirty(TY + r * 16, TY + r * 16 + 15);
}

/* Move the text up one row. Drawing 40 rows again would be slow, so the
 * picture is copied inside the screen memory and only the new bottom row is
 * drawn.
 */
static void scroll()
{
	int r, c;

	/* the screen must match tbuf, without the cursor, before it is
	   shifted up a row */
	if (mode == M_TERM) {
		cursor_on = 0;
		rowdirty(crow);
		present();
		cursor_on = 1;
	}
	for (r = 1; r < TROWS; r++) {
		for (c = 0; c < TCOLS; c++)
			tbuf[r - 1][c] = tbuf[r][c];
		if (mode == M_TERM)
			fbcopy(TY + r * 16, TY + (r - 1) * 16);
	}
	for (c = 0; c < TCOLS; c++)
		tbuf[TROWS - 1][c] = ' ';
	if (mode == M_TERM)
		rowdirty(TROWS - 1);
	else
		markdirty(TY, TY + TROWS * 16 - 1);
}

/* Go to the start of the next line. Both rows are marked: the old one to
 * remove the cursor, the new one to show it.
 */
void tnl()
{
	rowdirty(crow);
	ccol = 0;
	if (crow == TROWS - 1)
		scroll();
	else
		crow++;
	rowdirty(crow);
}

/* Print one character. A newline and a backspace, which also removes the
 * character, are understood. Lines longer than the screen are wrapped.
 */
void tputc(c)
int c;
{
	if (c == '\n') {
		tnl();
		return;
	}
	if (c == '\b') {
		if (ccol > 0) {
			ccol--;
			tbuf[crow][ccol] = ' ';
			rowdirty(crow);
		}
		return;
	}
	if (ccol >= TCOLS)
		tnl();
	tbuf[crow][ccol++] = c;
	rowdirty(crow);
}

/* Print a string. It appears at the next present(). */
void tputs(s)
char *s;
{
	while (*s)
		tputc(*s++);
}

/* a whole line, then a newline, shown at once (teletype pacing) */
void tline(s)
char *s;
{
	tputs(s);
	tnl();
	present();
}

/* ------------------------------------------------------------ */

extern void statusline();

/* Draw the tide gauge: the sea on the left, the wall on the right. */
static void drawgauge()
{
	long lvl;
	int wy, x, i, ph;

	if (bandy + BANDH <= GY0 - 16 || bandy > FB_H)
		return;
	gtext(BZ_X0, GY0 - 18, "TIDE", T_BOLD);
	gtext(BZ_X1 - 8 * 15, GY0 - 18, "SEA WALL  6.0 M", 0);
	/* frame */
	grect(BZ_X0, GY0, BZ_X1, GY1);
	/* the wall at the right-hand end */
	gfill(BZ_X1 - 40, GY0 + 1, BZ_X1 - 1, GY1 - 1, 6, 0);
	/* water: 4.2 m at 03:10 rising to 6.1 m at high water */
	/* Time stands for the level: 36 rows between the start and high water. */
	lvl = st.elapsed + st.penalty;
	if (lvl > HW_SECS - START_SECS)
		lvl = HW_SECS - START_SECS;
	wy = GY1 - 4 - (int)((lvl * 36L) / (HW_SECS - START_SECS)) - 12;  /* row of the surface */
	if (wy < GY0 + 2)
		wy = GY0 + 2;
	gfill(BZ_X0 + 1, wy, BZ_X1 - 41, GY1 - 1, 2, 0);
	/* a moving crest along the top of the water */
	/* The crest moves because its phase follows the station clock. */
	ph = (int)(st.elapsed & 63);
	for (x = BZ_X0 + 1; x < BZ_X1 - 41; x += 2) {
		i = (x >> 2) + ph;
		pset(x, wy - 1 - sine(i) / 500);  /* two rows up or down */
	}
	/* the wall's crest line marks 6.0 m */
	hline(BZ_X1 - 44, BZ_X1, GY0 + 4);
}

/* Draw the terminal screen, or rather the part of it in the current band. */
void drawterm()
{
	char sb[130];
	int r, x;

	/* status bar */
	if (bandy < 40 && bandy + BANDH > 8) {
		gfill(0, 8, FB_W - 1, 39, 4, 0);
		statusline(sb);
		gtext(16, 16, sb, T_INV);
	}
	/* bezel */
	grect(BZ_X0, BZ_Y0, BZ_X1, BZ_Y1);
	grect(BZ_X0 + 3, BZ_Y0 + 3, BZ_X1 - 3, BZ_Y1 - 3);
	/* text */
	if (bandy >= TY && bandy < TY + TROWS * 16) {
		r = (bandy - TY) / 16;  /* one text row in each band */
		gtext(TX, TY + r * 16, tbuf[r], 0);
		if (r == crow && cursor_on) {
			x = TX + ccol * 8;
			if (ccol >= TCOLS)
				x = TX + (TCOLS - 1) * 8;
			gfill(x, TY + r * 16 + 1, x + 7, TY + r * 16 + 14, 4, 2);  /* the cursor, by xor */
		}
	}
	drawgauge();
}

/* ------------------------------------------------------------ */
/* the data file: sections "@NAME" followed by text lines         */

/* Places to look for the texts: installed, or the current directory. */
static char *datpaths[] = {
	"/usr/games/lib/tidewatch.dat",
	"tidewatch.dat",
	0
};

/* The open file, a buffer of one disk block, the next byte to take from it
 * and the number of bytes in it.
 */
static int dfd;
static char dbuf[512];
static int dpos, dlen;

/* The next byte of the data file, -1 at the end. */
static int dgetc()
{
	if (dpos >= dlen) {
		dlen = read(dfd, dbuf, 512);
		dpos = 0;
		if (dlen <= 0)
			return -1;
	}
	return dbuf[dpos++] & 0xFF;
}

/* read one line (no newline); -1 at end of file */
static int dgetline(s, max)
char *s;
int max;
{
	int c, n;

	n = 0;
	while ((c = dgetc()) >= 0 && c != '\n')
		if (n < max - 1)
			s[n++] = c;
	s[n] = 0;
	if (c < 0 && n == 0)
		return -1;
	return n;
}

/*
 * Print section NAME on the terminal, one line at a time if pace is
 * set, otherwise all at once.
 * Returns the number of lines printed, -1 if there is no data file,
 * 0 if the section is missing.
 */
int dat_print(name, pace)
char *name;
int pace;
{
	char line[TCOLS + 8];
	int i, found, n;

	/* The file is opened and read from the start every time. It is short, and
	 * no memory is needed to hold it.
	 */
	dfd = -1;
	for (i = 0; datpaths[i]; i++)
		if ((dfd = open(datpaths[i], 0)) >= 0)
			break;
	if (dfd < 0)
		return -1;
	dpos = dlen = 0;
	found = 0;
	n = 0;
	while (dgetline(line, sizeof line) >= 0) {
		/* A new section: the end, if ours has just been printed. */
		if (line[0] == '@') {
			if (found)
				break;
			if (s_eq(line + 1, name))
				found = 1;
			continue;
		}
		if (!found)
			continue;
		tputs(line);
		tnl();
		n++;
		if (pace)  /* show each line as it comes */
			present();
	}
	close(dfd);
	present();
	return n;
}

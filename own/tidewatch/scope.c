/*
 * scope.c - TUNE: lock the channel lamp to the shore light's sync.
 *
 * The oscilloscope shows the sync received from Penvarra (solid) and
 * the station's own oscillator (dotted).  Match frequency and phase,
 * then LOCK.
 */
#include <stdio.h>
#include "tw.h"

/* The part of the screen where the traces run, and its middle row. */
#define SX0 112
#define SX1 911
#define SY0 112
#define SY1 591
#define SCY ((SY0 + SY1) / 2)
#define SW  (SX1 - SX0 + 1)  /* columns: 800 */
#define AMP 180  /* height of a trace above the middle */

static int ytgt[SW], yown[SW];  /* screen row of both traces */
static char smsg[90];  /* message below the scope */
extern void tick();

/* sine of a in 1024ths of a turn, scaled 1000 */
/* sine() has only 64 steps to a turn, too coarse for a smooth trace, so
 * this goes between two of them in a straight line.
 */
static int isin(a)
long a;
{
	int i, f, s0, s1;

	a &= 1023;
	i = (int)(a >> 4);
	f = (int)(a & 15);
	s0 = sine(i);
	s1 = sine(i + 1);
	return s0 + (s1 - s0) * f / 16;
}

/* Work out a trace: f whole waves over the width, starting ph sixteenths of
 * a turn along. The rows are kept in y, because drawscope() is called for
 * every band and must not calculate them each time.
 */
static void trace(y, f, ph, amp)
int *y;
int f, ph, amp;
{
	int x;
	long a;

	for (x = 0; x < SW; x++) {
		a = (long)x * f * 1024L / SW + (long)ph * 64;
		y[x] = SCY - (int)((long)isin(a) * amp / 1000);
	}
}

/* Do the traces lie on each other? */
static int matched()
{
	return st.freq == st.tfreq && st.phase == st.tphase;
}

/* Draw the scope screen, or the part of it in the current band. */
void drawscope()
{
	char t[100];
	int x, y, ya, yb, i;

	if (bandy < 72) {
		gfill(0, 8, FB_W - 1, 39, 4, 0);
		t[0] = 0;
		s_cat(t, "KR/7 LAMP SYNC - OSCILLOSCOPE           ");
		clockstr(t + s_len(t), START_SECS + st.elapsed + st.penalty);
		s_cat(t, "                    HIGH WATER 03:50:00");
		gtext(16, 16, t, T_INV);
		gtext(16, 48, ", .  FREQUENCY      [ ]  PHASE      L  LOCK      Q  RETURN", 0);
	}
	if (bandy + BANDH <= SY0 - 4 || bandy > 760)
		return;
	/* graticule */
	grect(SX0 - 4, SY0 - 4, SX1 + 4, SY1 + 4);
	grect(SX0 - 2, SY0 - 2, SX1 + 2, SY1 + 2);
	for (i = 1; i < 10; i++)
		for (y = SY0; y <= SY1; y += 4)
			pset(SX0 + i * SW / 10, y);
	for (i = 1; i < 8; i++)
		hspan(SX0, SX1, SY0 + i * (SY1 - SY0) / 8, 0x88, 0);
	hspan(SX0, SX1, SCY, 0xAA, 0);
	/* traces: solid shore sync, own oscillator dotted */
	for (x = 0; x < SW; x++) {
		ya = ytgt[x];
		yb = x > 0 ? ytgt[x - 1] : ya;
		/* Join each point to the one before with a vertical bar, or a steep trace
		 * would fall apart into dots.
		 */
		if (yb < ya) { i = ya; ya = yb; yb = i; }
		gfill(SX0 + x, ya - 1, SX0 + x, yb + 1, 4, 0);
		if (x & 1) {  /* every second column: dotted */
			ya = yown[x];
			yb = yown[x - 1];
			if (yb < ya) { i = ya; ya = yb; yb = i; }
			vline(SX0 + x, ya, yb);
		}
	}
	gtext(SX0, SY1 + 16, "SOLID: PENVARRA LIGHT SYNC, RECEIVED", 0);
	gtext(SX0, SY1 + 36, "DOTTED: KR/7 LAMP OSCILLATOR", 0);
	t[0] = 0;
	s_cat(t, "OSC FREQ ");
	s_num(t, (long)st.freq, 2);
	s_cat(t, "    PHASE ");
	s_num(t, (long)(st.phase * 45 / 2), 3);  /* 22.5 degrees a step */
	s_cat(t, " DEG");
	gtext(SX1 - 8 * 32, SY1 + 16, t, T_BOLD);
	if (matched())
		gtext(SX1 - 8 * 32, SY1 + 36, "TRACES COINCIDE", T_INV);
	if (smsg[0])
		gtext(SX0, SY1 + 72, smsg, T_INV);
}

/* TUNE: let the player adjust the oscillator until it is locked, given up
 * or too late. st.lamp tells the caller whether the lamp was locked.
 */
void scope_run()
{
	int k, ch;

	smsg[0] = 0;
	trace(ytgt, st.tfreq, st.tphase, AMP);
	trace(yown, st.freq, st.phase, AMP);
	mode = M_SCOPE;
	redraw();
	for (;;) {
		k = getkey();
		if (k == K_EOF)
			return;
		tick();
		if (k == K_TICK) {
			if (st.elapsed + st.penalty >= HW_SECS - START_SECS)
				return;
			markdirty(8, 39);
			present();
			continue;
		}
		ch = 0;  /* set when the trace must change */
		smsg[0] = 0;
		spend(5);
		markdirty(8, 39);
		switch (k) {
		case ',': case '<': case 'z': case 'Z':
			if (st.freq > 1) st.freq--;
			ch = 1;
			break;
		case '.': case '>': case 'x': case 'X':
			if (st.freq < 14) st.freq++;
			ch = 1;
			break;
		case '[': case 'c': case 'C':
			st.phase = (st.phase + 15) & 15;  /* one step back */
			ch = 1;
			break;
		case ']': case 'v': case 'V':
			st.phase = (st.phase + 1) & 15;
			ch = 1;
			break;
		case 'l': case 'L':
			/* Both must be exact. The target frequency is 7 to 9 and the phase 3 to
			 * 13.
			 */
			if (matched()) {
				st.lamp = 1;
				return;
			}
			s_cpy(smsg, "NO LOCK: THE TRACES MUST LIE ONE ON THE OTHER.");
			ch = 1;
			break;
		case 'q': case 'Q': case 27:
			return;
		}
		if (st.elapsed + st.penalty >= HW_SECS - START_SECS)
			return;
		if (ch) {
			trace(yown, st.freq, st.phase, AMP);
			markdirty(SY0 - 4, 760);
			present();
		}
	}
}

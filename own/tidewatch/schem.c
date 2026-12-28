/*
 * schem.c - SCAN: the station's power schematic.
 *
 * Two sources (turbine 6 kW, battery 3 kW) feed two buses through
 * relays R1-R4; four loads hang off the buses through R5-R8.  A bus
 * whose load exceeds its supply trips its breaker, which opens the
 * source relays feeding it and costs the keeper two minutes.
 */
#include <stdio.h>
#include "tw.h"

/* relay index: 0..7 = R1..R8 */
#define R_TA 0     /* turbine -> bus A */
#define R_TB 1     /* turbine -> bus B */
#define R_BA 2     /* battery -> bus A */
#define R_BB 3     /* battery -> bus B */
#define R_GATE 4   /* bus A -> gate 2 motor */
#define R_LAMP 5   /* bus B -> channel lamp */
#define R_PUMP 6   /* bus A -> drainage pumps */
#define R_HEAT 7   /* bus B -> quarters heating */

#define KW_TURB 6
#define KW_BATT 3
#define KW_GATE 5
#define KW_LAMP 2
#define KW_PUMP 4
#define KW_HEAT 3

#define XA 420     /* bus A */
#define XB 560     /* bus B */
#define BUS_Y0 290
#define BUS_Y1 640
#define TURB_Y 220
#define BATT_Y 700
#define RLX 640    /* load relays */
#define LBX 760    /* load boxes */

static char msg[100];  /* last message, bottom line */
extern void tick();

/* The power fed into bus 0 (A) or 1 (B), in kW. */
static int supply(bus)
int bus;
{
	int s;

	s = 0;
	if (bus == 0) {
		if (st.relay[R_TA]) s += KW_TURB;
		if (st.relay[R_BA]) s += KW_BATT;
	} else {
		if (st.relay[R_TB]) s += KW_TURB;
		if (st.relay[R_BB]) s += KW_BATT;
	}
	return s;
}

/* The power asked of a bus, in kW. */
static int load(bus)
int bus;
{
	int l;

	l = 0;
	if (bus == 0) {
		if (st.relay[R_GATE]) l += KW_GATE;
		if (st.relay[R_PUMP]) l += KW_PUMP;
	} else {
		if (st.relay[R_LAMP]) l += KW_LAMP;
		if (st.relay[R_HEAT]) l += KW_HEAT;
	}
	return l;
}

/* Does the bus have a source that can carry its load? */
int bus_live(bus)
int bus;
{
	return supply(bus) > 0 && load(bus) <= supply(bus);
}

/* Can the motor of gate 2 run? */
int gate_power()
{
	return st.relay[R_GATE] && bus_live(0);
}

/* Can the channel lamp be lit? */
int lamp_power()
{
	return st.relay[R_LAMP] && bus_live(1);
}

/* Operate relay r. A source can feed only one bus at a time, so closing its
 * second relay is refused. Then each bus is checked for overload. A bus
 * with no source at all is just dead and trips nothing.
 */
static void toggle(r)
int r;
{
	int bus;

	msg[0] = 0;
	if (!st.relay[r]) {
		if ((r == R_TA && st.relay[R_TB]) || (r == R_TB && st.relay[R_TA])) {
			s_cpy(msg, "INTERLOCK: THE TURBINE CANNOT FEED BOTH BUSES.");
			return;
		}
		if ((r == R_BA && st.relay[R_BB]) || (r == R_BB && st.relay[R_BA])) {
			s_cpy(msg, "INTERLOCK: THE BATTERY CANNOT FEED BOTH BUSES.");
			return;
		}
	}
	st.relay[r] = !st.relay[r];
	for (bus = 0; bus < 2; bus++)
		if (load(bus) > supply(bus) && supply(bus) > 0) {
			s_cpy(msg, "BREAKER ");
			s_cat(msg, bus ? "B" : "A");
			s_cat(msg, " TRIPPED: ");
			s_num(msg, (long)load(bus), 1);
			s_cat(msg, " KW ASKED OF ");
			s_num(msg, (long)supply(bus), 1);
			s_cat(msg, " KW. RESET TOOK 2 MINUTES.");
			/* The breaker opens both source relays of the bus. The load relays stay
			 * as they are.
			 */
			if (bus == 0) {
				st.relay[R_TA] = 0;
				st.relay[R_BA] = 0;
			} else {
				st.relay[R_TB] = 0;
				st.relay[R_BB] = 0;
			}
			st.trips++;
			st.penalty += TRIP_PENALTY;
		}
}

/* ---------------------------------------------------------- drawing */

/* axis-aligned wire: live = solid 3 px, dead = dashed 1 px */
static void wire(x0, y0, x1, y1, live)
int x0, y0, x1, y1, live;
{
	int t, y;

	if (x0 > x1) { t = x0; x0 = x1; x1 = t; }
	if (y0 > y1) { t = y0; y0 = y1; y1 = t; }
	if (live) {
		gfill(x0 - 1, y0 - 1, x1 + 1, y1 + 1, 4, 0);
		return;
	}
	if (y0 == y1)
		hspan(x0, x1, y0, 0xCC, 0);
	else
		for (y = y0; y <= y1; y++)
			if (y & 2)
				pset(x0, y);
}

/* horizontal wire that hops over bus B */
/* Horizontal wire from x0 to x1 that hops over bus B: a wire, a small arch
 * drawn with three lines, and a wire again. A live one gets a second arch
 * just above, to look thicker.
 */
static void hopwire(x0, x1, y, live)
int x0, x1, y, live;
{
	wire(x0, y, XB - 9, y, live);
	gline(XB - 9, y, XB - 5, y - 7);
	gline(XB - 5, y - 7, XB + 5, y - 7);
	gline(XB + 5, y - 7, XB + 9, y);
	if (live) {
		gline(XB - 9, y - 1, XB - 5, y - 8);
		gline(XB - 5, y - 8, XB + 5, y - 8);
		gline(XB + 5, y - 8, XB + 9, y - 1);
	}
	wire(XB + 9, y, x1, y, live);
}

/* Draw relay n with its label. A vertical one reaches 40 pixels down from
 * x, y and a horizontal one 40 pixels to the right. Closed, it is a piece
 * of wire; open, a slanted arm. live tells whether a closed one carries
 * current.
 */
static void relay(x, y, vert, n, live)
int x, y, vert, n, live;
{
	char lab[4];
	int on;

	on = st.relay[n];
	lab[0] = 'R';
	lab[1] = '1' + n;
	lab[2] = 0;
	if (vert) {
		gcircle(x, y, 3);
		gcircle(x, y + 40, 3);
		if (on) {
			wire(x, y + 3, x, y + 37, live);
		} else {
			gline(x, y + 40, x - 18, y + 6);
		}
		gtext(x + 10, y + 12, lab, T_BOLD);
	} else {
		gcircle(x, y, 3);
		gcircle(x + 40, y, 3);
		if (on)
			wire(x + 3, y, x + 37, y, live);
		else
			gline(x, y, x + 36, y - 18);
		gtext(x + 12, y + 8, lab, T_BOLD);
	}
}

/* Draw a source or a load: double frame, name, power and a line of text. A
 * box shown inverted (inv) is one that needs the player's attention.
 */
static void box(x0, y0, x1, y1, name, kw, state, inv)
int x0, y0, x1, y1;
char *name;
int kw;
char *state;
int inv;
{
	char t[16];

	gfill(x0, y0, x1, y1, 0, 1);  /* clear what lies below */
	grect(x0, y0, x1, y1);
	grect(x0 + 2, y0 + 2, x1 - 2, y1 - 2);
	if (inv)
		gfill(x0 + 3, y0 + 3, x1 - 3, y1 - 3, 4, 0);
	gtext(x0 + 10, y0 + 8, name, inv ? T_INV : T_BOLD);
	t[0] = 0;
	s_num(t, (long)kw, 1);
	s_cat(t, " KW");
	gtext(x1 - 10 - 8 * s_len(t), y0 + 8, t, inv ? T_INV : 0);
	gtext(x0 + 10, y0 + 30, state, inv ? T_INV : 0);
}

/* Build the summary of a bus: supply, load, and dead, live or overloaded. */
static void busline(t, bus)
char *t;
int bus;
{
	t[0] = 0;
	s_cat(t, bus ? "BUS B  " : "BUS A  ");
	s_cat(t, "SUPPLY ");
	s_num(t, (long)supply(bus), 1);
	s_cat(t, " KW   LOAD ");
	s_num(t, (long)load(bus), 1);
	s_cat(t, " KW   ");
	s_cat(t, supply(bus) == 0 ? "DEAD" : (bus_live(bus) ? "LIVE" : "OVER"));
}

/* Draw the schematic, or the part of it in the current band. The wires show
 * what is live, so the drawing answers why a load does not run.
 */
void drawschem()
{
	char t[100];
	int la, lb, tl, bl;

	/* skip bands with nothing on them */
	/* la, lb: is bus A or B live? tl, bl: is the turbine or the battery
	 * connected to anything?
	 */
	la = bus_live(0);
	lb = bus_live(1);
	tl = st.relay[R_TA] || st.relay[R_TB];
	bl = st.relay[R_BA] || st.relay[R_BB];

	if (bandy < 72) {
		gfill(0, 8, FB_W - 1, 39, 4, 0);
		t[0] = 0;
		s_cat(t, "KR/7 POWER SCHEMATIC                    ");
		clockstr(t + s_len(t), START_SECS + st.elapsed + st.penalty);
		s_cat(t, "                    HIGH WATER 03:50:00");
		gtext(16, 16, t, T_INV);
		gtext(16, 48, "KEYS 1-8 OPERATE RELAYS R1-R8.   Q RETURNS TO THE TERMINAL.", 0);
	}

	/* sources */
	box(60, TURB_Y - 40, 240, TURB_Y + 40, "TURBINE", KW_TURB,
	    "FLOOD TIDE", 0);
	box(60, BATT_Y - 40, 240, BATT_Y + 40, "BATTERY", KW_BATT,
	    "CHARGED", 0);
	wire(240, TURB_Y, XB, TURB_Y, tl);
	wire(240, BATT_Y, XB, BATT_Y, bl);

	/* source relays */
	wire(XA, TURB_Y, XA, TURB_Y + 20, tl);
	relay(XA, TURB_Y + 20, 1, R_TA, 1);
	wire(XA, TURB_Y + 60, XA, BUS_Y0, st.relay[R_TA]);
	wire(XB, TURB_Y, XB, TURB_Y + 20, tl);
	relay(XB, TURB_Y + 20, 1, R_TB, 1);
	wire(XB, TURB_Y + 60, XB, BUS_Y0, st.relay[R_TB]);
	wire(XA, BUS_Y1, XA, BUS_Y1 + 10, st.relay[R_BA]);
	relay(XA, BUS_Y1 + 10, 1, R_BA, 1);
	wire(XA, BUS_Y1 + 50, XA, BATT_Y, bl);
	wire(XB, BUS_Y1, XB, BUS_Y1 + 10, st.relay[R_BB]);
	relay(XB, BUS_Y1 + 10, 1, R_BB, 1);
	wire(XB, BUS_Y1 + 50, XB, BATT_Y, bl);

	/* buses */
	wire(XA, BUS_Y0, XA, BUS_Y1, supply(0) > 0);
	wire(XB, BUS_Y0, XB, BUS_Y1, supply(1) > 0);
	gtext(XA - 64, BUS_Y0 + 4, "BUS A", T_BOLD);
	gtext(XB + 12, BUS_Y0 + 4, "BUS B", T_BOLD);

	/* loads on bus A hop over bus B */
	hopwire(XA, RLX, 340, la && supply(0) > 0);
	relay(RLX, 340, 0, R_GATE, la);
	wire(RLX + 40, 340, LBX, 340, gate_power());
	box(LBX, 310, 1000, 370, "GATE 2 MOTOR", KW_GATE,
	    st.gate ? "GATE SEATED" : (gate_power() ? "READY - NEEDS AUTH" :
	    "NO SUPPLY"), gate_power() && !st.gate);

	hopwire(XA, RLX, 430, la && supply(0) > 0);
	relay(RLX, 430, 0, R_PUMP, la);
	wire(RLX + 40, 430, LBX, 430, st.relay[R_PUMP] && la);
	box(LBX, 400, 1000, 460, "DRAIN PUMPS", KW_PUMP,
	    st.relay[R_PUMP] && la ? "RUNNING" : "STOPPED", 0);

	wire(XB, 520, RLX, 520, lb && supply(1) > 0);
	relay(RLX, 520, 0, R_LAMP, lb);
	wire(RLX + 40, 520, LBX, 520, lamp_power());
	box(LBX, 490, 1000, 550, "CHANNEL LAMP", KW_LAMP,
	    st.lamp ? "LIT, LOCKED" : (lamp_power() ? "POWERED - TUNE IT" :
	    "DARK"), lamp_power());

	wire(XB, 600, RLX, 600, lb && supply(1) > 0);
	relay(RLX, 600, 0, R_HEAT, lb);
	wire(RLX + 40, 600, LBX, 600, st.relay[R_HEAT] && lb);
	box(LBX, 570, 1000, 630, "QUARTERS HEAT", KW_HEAT,
	    st.relay[R_HEAT] && lb ? "RUNNING" : "COLD", 0);

	/* bus summary and messages */
	/* The numbers behind the picture, at the top right. */
	busline(t, 0);
	gtext(620, 200, t, 0);
	busline(t, 1);
	gtext(620, 224, t, 0);
	if (st.trips) {
		t[0] = 0;
		s_cat(t, "TRIPS TONIGHT: ");
		s_num(t, (long)st.trips, 1);
		gtext(620, 248, t, 0);
	}
	if (msg[0])
		gtext(60, 768, msg, T_INV);
}

/* SCAN: let the player operate the relays until Q is pressed or the tide is
 * in. Every switch costs 15 seconds. The whole screen is drawn again, since
 * one relay can change wires everywhere.
 */
void schem_run()
{
	int k;

	msg[0] = 0;
	mode = M_SCHEM;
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
		if (k == 'q' || k == 'Q' || k == 27 || k == '\r')
			return;
		if (k >= '1' && k <= '8') {
			spend(15);
			toggle(k - '1');
			redraw();
			if (st.elapsed + st.penalty >= HW_SECS - START_SECS)
				return;
		}
	}
}

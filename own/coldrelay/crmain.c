/*
 * crmain.c - Cold Relay: player, movement, collision, main loop.
 *
 *   coldrelay          play: w/s walk, a/d turn, , and . sidestep,
 *                      e opens a door or works a lift, - and = make the
 *                      view smaller and larger (faster and slower), space
 *                      or f fires, 1 and 2 pick the rivet driver or the
 *                      arc caster, r restarts after death, q quits
 *   coldrelay t        the same, but the world moves one tick per key
 *                      (the CI harness's repeatable tour)
 *   coldrelay b N      benchmark: N frames turning a full circle, render
 *                      and blit, a '|' mark after every frame
 *   coldrelay r N      the same, render only
 *   coldrelay w N      the same, blit only (dither and write)
 *   coldrelay d N      dither only;  coldrelay k N  write only
 *   coldrelay z N      the frame marks alone (the kernel's share)
 *   a third argument picks the view size, 0 (512x320) to 4 (256x160)
 *   coldrelay h        play in the HD build (coldrelayhd: twice the
 *                      columns, each half as wide), which plain
 *                      coldrelay also hands over to by itself on a
 *                      turbo machine (c900p --turbo 3 or more)
 * The benchmark marks its start, every frame and its end with close()
 * calls on unopened descriptors 90, 91 and 92 (see plsync), which the
 * CI harness timestamps in emulated instructions.
 */
#include "cr.h"

int atoi();
void exit();
void plclr();
void plsync();

int px, py, pz, pa, ps;
extern int plmode;
extern int wdbgon;

#define MOVE    24
#define TURN    32

#ifndef CRHD
#ifndef HOST
/*
 * The HD build (CRHD, installed as coldrelayhd) renders twice the
 * columns, about twice the work a frame, so it is only worth it on a
 * machine with turbo on (c900p --turbo N: N times the instructions per
 * clock tick). Count how often a loop of about 6000 instructions runs
 * in 250 ms of the machine's own time: about 60 at turbo 1, so 150 or
 * more is turbo 3 or faster. (As Undertow does.)
 */
#define HDLOOPS 150
struct tb {
	long    time;
	unsigned short millitm;
	short   tz;
	short   dst;
};
int ftime();
int execv();

static long
nowms()
{
	struct tb t;

	ftime(&t);
	return t.time * 1000L + t.millitm;
}

static int
fastcpu()
{
	long t0, n, t;
	register int i;

	t0 = nowms();
	while (nowms() == t0)
		;
	t0 = nowms();
	n = 0;
	while ((t = nowms() - t0) < 250) {
		for (i = 0; i < 2000; i++)
			;
		n++;
	}
	/* loops a 250 ms, scaled by the time that really passed: a clock
	   that steps coarser than 250 ms cannot make 6 MHz look fast */
	return n * 250 >= (long)HDLOOPS * t;
}

/* exec the HD build: next to this one when it was started by a path
   (argv[0] with a /, plus hd), else in /bin, /usr/bin or /usr/games;
   never a bare name, which execv would look up in the current
   directory. Back here if there is none. */
static void
tryhd(argv)
char *argv[];
{
	static char p[80];
	int n, slash;

	slash = 0;
	for (n = 0; argv[0][n] && n < 77; n++) {
		p[n] = argv[0][n];
		if (p[n] == '/')
			slash = 1;
	}
	if (slash && !argv[0][n]) {
		p[n++] = 'h';
		p[n++] = 'd';
		p[n] = 0;
		execv(p, argv);
	}
	execv("/bin/coldrelayhd", argv);
	execv("/usr/bin/coldrelayhd", argv);
	execv("/usr/games/coldrelayhd", argv);
}
#endif
#endif

static int
canent(n)
int n;
{
	int f;

	if (sfloor[n] - sfloor[ps] > STEPUP)
		return 0;
	f = sfloor[n] > sfloor[ps] ? sfloor[n] : sfloor[ps];
	return sceil[n] - f >= PHEIGHT;
}

/*
 * Move by (dx, dy). Walls of the current sector push the player back
 * out to RADIUS along their normal (the move slides along them);
 * open portals let the player through, and crossing one changes
 * sector. Sectors wind clockwise, so the inside is to the right of
 * each wall's direction.
 */
static void
move(dx, dy)
int dx, dy;
{
	int w, wend, a, ex, ey, l, n, pass, cross;
	long nx, ny, d, t;

	nx = px + dx;
	ny = py + dy;
	cross = -1;
	for (pass = 0; pass < 2; pass++) {
		w = swall0[ps];
		wend = w + snwall[ps];
		for (; w < wend; w++) {
			a = wv1[w];
			ex = vx[wv2[w]] - vx[a];
			ey = vy[wv2[w]] - vy[a];
			l = wlen[w];
			d = ((nx - vx[a]) * ey - (ny - vy[a]) * ex) / l;
			if (d >= RADIUS)
				continue;
			t = ((nx - vx[a]) * ex + (ny - vy[a]) * ey) / l;
			n = wnext[w];
			if (n >= 0 && canent(n)) {
				/* the opening: walk through, but keep clear of
				   its jambs */
				if (t > RADIUS && t < l - RADIUS) {
					if (d < 0)
						cross = n;
					continue;
				}
				if (t < 0 || t > l)
					continue;
			} else if (t < -RADIUS || t > l + RADIUS)
				continue;
			nx += (RADIUS - d) * ey / l;
			ny -= (RADIUS - d) * ex / l;
		}
	}
	px = nx;
	py = ny;
	if (cross >= 0)
		ps = cross;
	pz = sfloor[ps] + EYE;
}

static void
walk(dist, dir)
int dist, dir;
{
	int a;

	a = (pa + dir) & AMASK;
	move((int)(((long)dist * sintab[(a + ANG / 4) & AMASK]) >> 14),
	    (int)(((long)dist * sintab[a]) >> 14));
}

extern int pdead, php, prv, pcl, pwep, hudchg, pmsgt;
extern char *pmsg;
void thinit();
void thfire();
void thtool();
int thtick();
int thkills();
void plhud();

static void
restart()
{
	px = px0;
	py = py0;
	pa = pa0;
	ps = ps0;
	pz = sfloor[ps] + EYE;
	thinit();
}

/* one key's action; nonzero to quit */
static int
act(k)
int k;
{
	if (pdead) {                    /* only restart, resize and quit */
		if (k == 'r')
			restart();
		else if (k == '-' || k == '=')
			goto size;
		return 0;
	}
	switch (k) {
	case ' ':
	case 'f': thfire(); break;
	case '1': thtool(0); break;
	case '2': thtool(1); break;
	case 'w': walk(MOVE, 0); break;
	case 's': walk(-MOVE, 0); break;
	case ',': walk(MOVE, ANG / 4); break;
	case '.': walk(MOVE, -ANG / 4); break;
	case 'a': pa = (pa + TURN) & AMASK; break;
	case 'd': pa = (pa - TURN) & AMASK; break;
	case 'e': wuse(); break;
	case '-':
	case '=':
	size:
		vsize(k == '-' ? vsz + 1 : vsz - 1);
		plclr();
		hudchg = 1;
		break;
	}
	return 0;
}

/* the status strip */
static void
hud()
{
	char b[100];

	char *p;

	p = cpi(cps(b, "HEALTH "), php);
	p = cpi(cps(p, "  RIVETS "), prv);
	p = cpi(cps(p, "  CELLS "), pcl);
	p = cps(cps(p, "  "), pwep ? "ARC CASTER" : "RIVET DRIVER");
	p = cps(cps(p, "  "), pmsg);
	*p = 0;
	plhud(b);
	hudchg = 0;
}

static void
frame()
{
	render();
	plblit();
	if (hudchg)
		hud();
}

main(argc, argv)
int argc;
char *argv[];
{
	int mode, n, i, k, busy;


#ifndef CRHD
#ifndef HOST
	/* on a turbo machine, hand over to the HD build */
	if ((argc < 2 && fastcpu()) || (argc == 2 && argv[1][0] == 'h'))
		tryhd(argv);
#endif
#endif
	mode = argc > 1 ? argv[1][0] : 'p';
	if (mode == 'h')
		mode = 'p';
	n = argc > 2 ? atoi(argv[2]) : 32;
	sinit();
	vsize(argc > 3 ? atoi(argv[3]) : 0);
	if (n < 1)
		n = 1;
	px = px0;
	py = py0;
	pa = pa0;
	ps = ps0;
	pz = sfloor[ps] + EYE;
	thinit();
	if (mode == 'x') {              /* test play, printing every wall */
		wdbgon = 1;
		mode = 't';
	}
	plinit(mode == 'p' || mode == 't');
	plclr();
	if (mode != 'p' && mode != 't') {
		if (mode == 'd')
			plmode = 1;
		if (mode == 'k')
			plmode = 2;
		if (mode == 'd' || mode == 'k')
			mode = 'w';
		render();
		plmark("@go@");
		plsync(0);
		for (i = 0; i < n; i++) {
			if (mode != 'w' && mode != 'z') {
				pa = (pa + ANG / n) & AMASK;
				render();
			}
			if (mode != 'r' && mode != 'z')
				plblit();
			plsync(1);
		}
		plsync(2);
		plmark("@ok@\n");
		if (mode == 'r')
			plblit();
		pldone();
		exit(0);
	}
	frame();
	busy = 0;
	for (;;) {
		/* nothing moving and no key waiting: sleep until a key. The
		   test mode (t) always waits, and the world takes one tick
		   per key, so the same keys always give the same frames */
		if (mode == 't' || (!busy && plpend() <= 0)) {
			k = plkey();
			if (k < 0 || k == 'q')
				break;
			act(k);
			if (mode == 't') {
				wtick();
				thtick();
				frame();
				continue;
			}
		}
		/* then every key that queued up while the last frame was
		   drawn: walking speed does not depend on the frame rate */
		while (plpend() > 0) {
			k = plkey();
			if (k < 0 || k == 'q')
				goto out;
			act(k);
		}
		busy = wtick();
		busy |= thtick();
		frame();
	}
out:
	pldone();
	{
		char b[100], *p;

		p = cpi(cps(b, "coldrelay: x="), px);
		p = cpi(cps(p, " y="), py);
		p = cpi(cps(p, " a="), pa);
		p = cpi(cps(p, " sector="), ps);
		p = cpi(cps(p, " health="), php);
		p = cpi(cps(p, " wrecked="), thkills());
		*p++ = '\n';
		cout(b, p);
	}
	exit(0);
}

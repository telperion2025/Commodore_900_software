/*
 * crmain.c - Cold Relay: player, movement, collision, main loop.
 *
 *   coldrelay          play: w/s walk, a/d turn, , and . sidestep,
 *                      e opens a door or works a lift, - and = make the
 *                      view smaller and larger (faster and slower), q quits
 *   coldrelay b N      benchmark: N frames turning a full circle, render
 *                      and blit, a '|' mark after every frame
 *   coldrelay r N      the same, render only
 *   coldrelay w N      the same, blit only (dither and write)
 *   coldrelay d N      dither only;  coldrelay k N  write only
 *   coldrelay z N      the frame marks alone (the kernel's share)
 *   a third argument picks the view size, 0 (512x320) to 4 (256x160)
 * The benchmark marks its start, every frame and its end with close()
 * calls on unopened descriptors 90, 91 and 92 (see plsync), which the
 * CI harness timestamps in emulated instructions.
 */
#include <stdio.h>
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

/* one key's action; nonzero to quit */
static int
act(k)
int k;
{
	switch (k) {
	case 'w': walk(MOVE, 0); break;
	case 's': walk(-MOVE, 0); break;
	case ',': walk(MOVE, ANG / 4); break;
	case '.': walk(MOVE, -ANG / 4); break;
	case 'a': pa = (pa + TURN) & AMASK; break;
	case 'd': pa = (pa - TURN) & AMASK; break;
	case 'e': wuse(); break;
	case '-': vsize(vsz + 1); plclr(); break;
	case '=': vsize(vsz - 1); plclr(); break;
	}
	return 0;
}

static void
frame()
{
	render();
	plblit();
}

main(argc, argv)
int argc;
char *argv[];
{
	int mode, n, i, k, busy;


	mode = argc > 1 ? argv[1][0] : 'p';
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
	if (mode == 'x') {              /* play, printing every wall */
		wdbgon = 1;
		mode = 'p';
	}
	plinit(mode == 'p');
	plclr();
	if (mode != 'p') {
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
		/* nothing moving and no key waiting: sleep until a key */
		if (!busy && plpend() <= 0) {
			k = plkey();
			if (k < 0 || k == 'q')
				break;
			act(k);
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
		frame();
	}
out:
	pldone();
	printf("coldrelay: x=%d y=%d a=%d sector=%d\n", px, py, pa, ps);
	exit(0);
}

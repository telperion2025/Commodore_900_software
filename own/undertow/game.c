/*
 * game.c - maze raycaster: main loop, input, movement and doors.
 *
 *   ray              play
 *   ray bench N [n]  render N frames turning on the spot (n: no blit)
 *   ray d            dump one frame to fb.out (renderer check)
 *   ray d N          the last of N frames, turning
 *   ray bl N, ray dl the same at low detail
 *
 * Keys (no key-up events on this console, so each character the
 * keyboard sends is one step; holding a key auto-repeats):
 *   w s  forward, back      a d  turn left, right
 *   , .  step left, right   space  fire      e  use (doors, exit)
 *   1 2  weapons            q  quit
 *   z    low/full detail
 */
#ifndef BOOT
#include <stdio.h>
#include <sgtty.h>
#endif
#include "ray.h"
#include "trig.h"

int atoi();
void exit();
long time();
int plopen();
int creat();
int read();
int write();
int close();
int ioctl();
char *levelname();
extern int lowdet;

int health, ammo, keys, weapon, score, level;

/* game time: the world moves in 1/10 s ticks, whatever the frame rate */
#define TICKMS	100
struct tb {
	long	time;
	unsigned short millitm;
	short	tz;
	short	dst;
};
int ftime();

static long nowms()
{
#ifdef BOOT
	long plms();

	return plms();		/* the CIO counter, no kernel (plat.c) */
#else
	struct tb t;

	ftime(&t);
	return t.time * 1000L + t.millitm;
#endif
}

#define PR	72		/* player radius, 8.8 */
#define TURN	24		/* turn per key, of 1024 */

/* doors in motion */
#define MAXDOOR 12
static int ndoor;
static int dcell[MAXDOOR], ddir[MAXDOOR], dtime[MAXDOOR];

int passable(x, y)
int x, y;
{
	register int c;

	c = MAP(x, y);
	if (c == C_EMPTY)
		return 1;
	if (c >= C_DOOR && doorpos[(y << 5) + x] > 200)
		return 1;
	return 0;
}

/* would a body of radius r at (x,y) overlap a solid cell? */
int blocked(x, y, r)
int x, y, r;
{
	return !passable((x - r) >> 8, (y - r) >> 8) ||
		!passable((x + r) >> 8, (y - r) >> 8) ||
		!passable((x - r) >> 8, (y + r) >> 8) ||
		!passable((x + r) >> 8, (y + r) >> 8);
}

static move(dx, dy)
int dx, dy;
{
	if (!blocked(px + dx, py, PR))
		px += dx;
	if (!blocked(px, py + dy, PR))
		py += dy;
}

/* start a door moving: dir 1 opens, -1 closes */
dooract(cell, dir)
int cell, dir;
{
	int i;

	for (i = 0; i < ndoor; i++)
		if (dcell[i] == cell) {
			ddir[i] = dir;
			return;
		}
	if (ndoor < MAXDOOR) {
		dcell[ndoor] = cell;
		ddir[ndoor] = dir;
		dtime[ndoor] = 0;
		ndoor++;
	}
}

static doortick()
{
	int i, c, p;

	for (i = 0; i < ndoor; i++) {
		c = dcell[i];
		p = doorpos[c];
		if (ddir[i] > 0) {
			p += 64;
			if (p >= 255) {
				p = 255;
				ddir[i] = 0;
				dtime[i] = 0;
			}
		} else if (ddir[i] < 0) {
			p -= 64;
			if (p <= 0) {
				/* shut: drop it from the list */
				doorpos[c] = 0;
				dcell[i] = dcell[ndoor - 1];
				ddir[i] = ddir[ndoor - 1];
				dtime[i] = dtime[ndoor - 1];
				ndoor--;
				i--;
				continue;
			}
		} else if (++dtime[i] > 25) {
			/* open long enough: close unless someone is in it */
			if ((py >> 8) * MAPW + (px >> 8) != c && !actorin(c))
				ddir[i] = -1;
		}
		doorpos[c] = p;
	}
}

/* the cell d (8.8) in front of the player */
static int front(d)
int d;
{
	int x, y;

	x = (px + (int)(((long)COS(pang) * d) >> 14)) >> 8;
	y = (py + (int)(((long)SIN(pang) * d) >> 14)) >> 8;
	return (y << 5) + x;
}

/* returns 1 when the level is finished */
static int use()
{
	int c, k;

	c = front(128);
	if (map[c] == C_EMPTY)
		c = front(256);
	k = map[c];
	if (k == C_DOOR) {
		dooract(c, 1);
	} else if (k == C_LOCK) {
		if (keys > 0) {
			keys--;
			map[c] = C_DOOR;
			dooract(c, 1);
			message("UNLOCKED");
		} else
			message("LOCKED - FIND A KEY");
		hudsay();
	} else if (k == C_EXIT)
		return 1;
	return 0;
}

#ifdef BOOT
/* the boot build reads the keyboard itself (plat.c) */
ttyraw()
{
}

ttyrestore()
{
}

int pollkey()
{
	return plkey();
}
#else
/* console in raw-ish mode: every key wakes us, no echo */
static struct sgttyb oldtty;

ttyraw()
{
	struct sgttyb t;

	gtty(0, &oldtty);
	gtty(0, &t);
	t.sg_flags = (t.sg_flags & ~(ECHO | CRMOD)) | CBREAK;
	stty(0, &t);
}

ttyrestore()
{
	stty(0, &oldtty);
}

/* next waiting key, or -1 */
int pollkey()
{
	int n;
	char c;

	n = 0;
	ioctl(0, TIOCQUERY, &n);
	if (n <= 0)
		return -1;
	if (read(0, &c, 1) != 1)
		return -1;
	return c & 0177;
}
#endif

/*
 * Play one level.  Returns 1 if finished, 0 if the player died,
 * -1 on quit.
 */
static int play()
{
	int k, n, moved, r;
	long last, now, acc;

	r = 0;
	last = nowms();
	acc = TICKMS;
	while (r == 0) {
		moved = 0;
		for (n = 0; n < 8 && (k = pollkey()) >= 0; n++) {
			switch (k) {
			case 'w':
				move(COS(pang) >> 8, SIN(pang) >> 8);
				break;
			case 'z':
				setdetail(!lowdet);
				message(lowdet ? "LOW DETAIL" : "FULL DETAIL");
				break;
			case 's':
				move(-(COS(pang) >> 9), -(SIN(pang) >> 9));
				break;
			case 'a':
				pang = (pang - TURN) & ANGMASK;
				break;
			case 'd':
				pang = (pang + TURN) & ANGMASK;
				break;
			case ',':
				move(SIN(pang) >> 9, -(COS(pang) >> 9));
				break;
			case '.':
				move(-(SIN(pang) >> 9), COS(pang) >> 9);
				break;
			case ' ':
				fire();
				break;
			case 'e':
				if (use())
					r = 1;
				break;
			case '1':
				weapon = 0;
				hudsay();
				break;
			case '2':
				if (ammo > 0)
					weapon = 1;
				hudsay();
				break;
			case 'q':
				r = -1;
				break;
			}
			moved = 1;
		}
		now = nowms();
		acc += now - last;
		last = now;
		if (acc > 5 * TICKMS)
			acc = 5 * TICKMS;
		while (acc >= TICKMS) {
			doortick();
			actors();
			acc -= TICKMS;
		}
		pickup();
		if (health <= 0)
			return 0;
		render();
		drawweapon();
		plblit();
		hudtick();
	}
	return r;
}

/* a full-view text card; waits for space (or q: returns 0) */
extern char *titletext[], *deadtext[], *wintext[];
extern char **floortext[];

static int card(t)
char **t;
{
	int y, k;

	while (pollkey() >= 0)
		;
	fbclear();
	/* a title and up to twelve lines; text may run wider than the view
	   (whole screen rows are sent), but never past its last row */
	bigtext(20, t[0]);
	for (y = 56; *++t && y + 8 <= sizeof fb / FBP; y += 12)
		smalltext(y, *t);
	plblitw();
	for (;;) {
		k = pollkey();
		if (k == ' ' || k == 'q') {
			fbclear();	/* the text may lie outside the view */
			return k == ' ';
		}
	}
}

#ifndef BOOT
#ifndef UHD
/*
 * The 384x240 view (built by mkhd, installed as undertowhd) costs about four times
 * the 192x120 one, so it is only worth it on a machine with turbo on
 * (c900p --turbo N): N times the instructions per clock tick.  Count
 * how often a fixed loop of about 6000 instructions runs in 250 ms of
 * the machine's own time (the emulator runs 1.5M instructions a
 * second at turbo 1, so about 60; the clock call is noise next to the
 * loop).  150 or more means turbo 4 or faster.
 */
#define HDLOOPS	150
static int fastcpu()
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

/* exec the hd build: next to this one when it was started by a path
   (argv[0] with a /, plus hd), else in /bin, /usr/bin or /usr/games;
   never a bare name, which execv would look up in the current
   directory */
static tryhd(argv)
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
	execv("/bin/undertowhd", argv);
	execv("/usr/bin/undertowhd", argv);
	execv("/usr/games/undertowhd", argv);
}
#endif

/* the benchmark and the renderer dump use the first level */
static bench(argc, argv)
int argc;
char *argv[];
{
	int n, i, blit;
	long t0, t1;

	n = atoi(argv[2]);
	blit = argc < 4;
	loadlevel(0);
	if (blit)
		plclear();
	t0 = time((long *)0);
	for (i = 0; i < n; i++) {
		pang = (i * 8) & 1023;
		render();
		if (blit)
			plblit();
	}
	t1 = time((long *)0);
	printf("ray bench frames=%d blit=%d secs=%ld\n", n, blit, t1 - t0);
}
#endif

main(argc, argv)
int argc;
char *argv[];
{
	int i, r;

	rinit();
	wpninit();
#ifdef BOOT
	/* no Coherent: from boot to power-off, game after game */
	plopen();
	for (;;)
		session();
#else
	if (plopen() < 0) {
		printf("ray: cannot open /dev/mem\n");
		exit(1);
	}
#ifndef UHD
	/* on a turbo machine, hand over to the 384x240 build */
	if ((argc < 2 && fastcpu()) || (argc == 2 && argv[1][0] == 'h'))
		tryhd(argv);
#endif
	if (argv[1] && argv[1][0] && argv[1][1] == 'l')
		setdetail(1);		/* bl, dl: low detail */
	if (argc >= 3 && argv[1][0] == 'b') {
		bench(argc, argv);
		exit(0);
	}
	if (argc >= 2 && argv[1][0] == 'd') {
		/* dump a frame and the z buffer to fb.out; with N, the last of
		   N frames turning on the spot */
		loadlevel(0);
		r = argc > 2 ? atoi(argv[2]) : 1;
		for (i = 0; i < r; i++) {
			pang = (i * 8) & 1023;
			render();
		}
		i = creat("fb.out", 0644);
		write(i, fb, VH * FBP);
		write(i, zbuf, sizeof zbuf);
		close(i);
		exit(0);
	}
	ttyraw();
	r = session();
	ttyrestore();
	plclear();
	if (r == 1)
		printf("ray: all levels clear, score %d\n", score);
	else if (r == 0)
		printf("ray: killed on level %d, score %d\n", level, score);
	else
		printf("ray: quit on level %d, score %d\n", level, score);
	exit(0);
#endif
}

/* title, the floors, the ending: 1 all clear, 0 killed, 2 quit */
int session()
{
	int r;

	setdetail(1);		/* low detail by default: z toggles */
	plclear();
	if (!card(titletext))
		return 2;
	health = 100;
	ammo = 8;
	keys = 0;
	weapon = 0;
	score = 0;
	r = 1;
	for (level = 0; level < nlevels() && r == 1; level++) {
		if (!card(floortext[level])) {
			r = 2;
			break;
		}
		loadlevel(level);
		keys = 0;
		plclear();
		hudsay();
		message(levelname(level));
		r = play();
	}
	if (r == 1)
		card(wintext);
	else if (r == 0)
		card(deadtext);
	return r;
}

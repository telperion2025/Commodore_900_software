/*
 * curses.c - small VT100 curses for the BSD games on Coherent 0.7.3.
 * Part of libc900.a. K&R C (Coherent cc): int is 16 bits, pointers 32.
 *
 * Cells are chars: the low seven bits are the character, bit 0200 is
 * standout. curscr holds what the terminal shows; wrefresh() compares a
 * window with it and sends cursor addressing plus the changed cells.
 *
 * The C900 console understands only part of the VT100 set (pinned by
 * the in-emulator escape probe): ESC [ r ; c H (1-based), ESC [ n A/B/C/D,
 * ESC [ L and ESC [ M (insert/delete line) and backspace. Clear screen,
 * erase-in-line and attributes (ESC [ 7 m) are not understood, so this
 * curses clears with delete-line, erases by writing spaces, and shows
 * standout text as normal text.
 */
#define	C900_LIB
#include "curses.h"

WINDOW	*stdscr, *curscr;
int	LINES, COLS;

static	struct	sgttyb	tty_orig, tty_cur;
static	int	tty_saved;
static	int	echoit = 1;		/* curses-side echo in wgetch */
static	int	ty = -1, tx = -1;	/* terminal cursor, -1 = unknown */
static	int	tattr;			/* terminal standout state */
static	int	pushback = -1;		/* one char of keypad look-ahead */

static void
outc(c)
	int c;
{
	putc(c, stdout);
}

static void
outs(s)
	register char *s;
{
	while (*s != '\0')
		putc(*s++, stdout);
}

static void
outn(n)
	int n;
{
	if (n >= 10)
		outn(n / 10);
	putc('0' + n % 10, stdout);
}

static void
cup(y, x)
	int y, x;
{
	outs("\033[");
	outn(y + 1);
	putc(';', stdout);
	outn(x + 1);
	putc('H', stdout);
	ty = y;
	tx = x;
}

static void
setattr(a)
	int a;
{
	tattr = a;		/* the C900 console has no attributes */
}

static WINDOW *
mkwin(lines, cols, by, bx)
	int lines, cols, by, bx;
{
	register WINDOW *w;

	w = (WINDOW *)calloc(1, sizeof(WINDOW));
	if (w == (WINDOW *)0)
		return ((WINDOW *)0);
	w->_maxy = lines;
	w->_maxx = cols;
	w->_begy = by;
	w->_begx = bx;
	w->_y = (char **)calloc(lines, sizeof(char *));
	if (w->_y == (char **)0) {
		free((char *)w);
		return ((WINDOW *)0);
	}
	return (w);
}

WINDOW *
newwin(lines, cols, by, bx)
	int lines, cols, by, bx;
{
	register WINDOW *w;
	register int i;

	if (lines == 0)
		lines = LINES - by;
	if (cols == 0)
		cols = COLS - bx;
	if (lines <= 0 || cols <= 0)
		return ((WINDOW *)0);
	if ((w = mkwin(lines, cols, by, bx)) == (WINDOW *)0)
		return (w);
	for (i = 0; i < lines; i++) {
		w->_y[i] = malloc(cols);
		if (w->_y[i] == (char *)0)
			return ((WINDOW *)0);
		memset(w->_y[i], ' ', cols);
	}
	return (w);
}

WINDOW *
subwin(orig, lines, cols, by, bx)
	WINDOW *orig;
	int lines, cols, by, bx;
{
	register WINDOW *w;
	register int i;

	if (lines == 0)
		lines = orig->_begy + orig->_maxy - by;
	if (cols == 0)
		cols = orig->_begx + orig->_maxx - bx;
	if (by < orig->_begy || bx < orig->_begx ||
	    by + lines > orig->_begy + orig->_maxy ||
	    bx + cols > orig->_begx + orig->_maxx)
		return ((WINDOW *)0);
	if ((w = mkwin(lines, cols, by, bx)) == (WINDOW *)0)
		return (w);
	for (i = 0; i < lines; i++)
		w->_y[i] = orig->_y[by - orig->_begy + i] + (bx - orig->_begx);
	w->_sub = 1;
	return (w);
}

int
delwin(w)
	register WINDOW *w;
{
	register int i;

	if (!w->_sub)
		for (i = 0; i < w->_maxy; i++)
			free(w->_y[i]);
	free((char *)w->_y);
	free((char *)w);
	return (OK);
}

static int
envnum(name, dflt)
	char *name;
	int dflt;
{
	char *s;
	int n;

	s = getenv(name);
	if (s == (char *)0 || (n = atoi(s)) <= 0)
		return (dflt);
	return (n);
}

WINDOW *
initscr()
{
	LINES = envnum("LINES", 24);
	COLS = envnum("COLUMNS", 80);
	savetty();
	tty_cur = tty_orig;
	tty_cur.sg_flags &= ~ECHO;
	ioctl(0, TIOCSETN, (char *)&tty_cur);
	echoit = 1;
	curscr = newwin(LINES, COLS, 0, 0);
	stdscr = newwin(LINES, COLS, 0, 0);
	if (curscr == (WINDOW *)0 || stdscr == (WINDOW *)0) {
		fprintf(stderr, "curses: out of memory\n");
		exit(1);
	}
	curscr->_clear = 1;
	tattr = 0;
	return (stdscr);
}

int
endwin()
{
	setattr(0);
	cup(LINES - 1, 0);
	fflush(stdout);
	resetty();
	return (OK);
}

int
wmove(w, y, x)
	register WINDOW *w;
	int y, x;
{
	if (y < 0 || x < 0 || y >= w->_maxy || x >= w->_maxx)
		return (ERR);
	w->_cury = y;
	w->_curx = x;
	return (OK);
}

static void
scrollwin(w)
	register WINDOW *w;
{
	register int i;
	char *top;

	if (w->_sub) {
		for (i = 0; i < w->_maxy - 1; i++)
			memcpy(w->_y[i], w->_y[i + 1], w->_maxx);
		memset(w->_y[w->_maxy - 1], ' ', w->_maxx);
		return;
	}
	top = w->_y[0];
	for (i = 0; i < w->_maxy - 1; i++)
		w->_y[i] = w->_y[i + 1];
	w->_y[w->_maxy - 1] = top;
	memset(top, ' ', w->_maxx);
}

static int
newline(w)
	register WINDOW *w;
{
	w->_curx = 0;
	if (w->_cury + 1 < w->_maxy) {
		w->_cury++;
		return (OK);
	}
	if (!w->_scroll)
		return (ERR);
	scrollwin(w);
	return (OK);
}

int
waddch(w, c)
	register WINDOW *w;
	int c;
{
	register int x;

	c &= 0377;
	switch (c & 0177) {
	case '\n':
		wclrtoeol(w);
		return (newline(w));
	case '\r':
		w->_curx = 0;
		return (OK);
	case '\b':
		if (w->_curx > 0)
			w->_curx--;
		return (OK);
	case '\t':
		x = (w->_curx + 8) & ~7;
		while (w->_curx < x && w->_curx < w->_maxx - 1)
			waddch(w, ' ');
		if (w->_curx < x)
			waddch(w, ' ');
		return (OK);
	}
	if ((c & 0177) < ' ' || (c & 0177) == 0177) {
		waddch(w, '^');
		return (waddch(w, (c & 0177) ^ 0100));
	}
	w->_y[w->_cury][w->_curx] = c | w->_attr;
	if (++w->_curx >= w->_maxx) {
		if (newline(w) == ERR) {
			w->_curx = w->_maxx - 1;
			return (ERR);
		}
	}
	return (OK);
}

int
waddstr(w, s)
	register WINDOW *w;
	register char *s;
{
	while (*s != '\0')
		if (waddch(w, *s++) == ERR)
			return (ERR);
	return (OK);
}

int
waddnstr(w, s, n)
	register WINDOW *w;
	register char *s;
	int n;
{
	while (*s != '\0' && (n < 0 || n-- > 0))
		if (waddch(w, *s++) == ERR)
			return (ERR);
	return (OK);
}

int
werase(w)
	register WINDOW *w;
{
	register int i;

	for (i = 0; i < w->_maxy; i++)
		memset(w->_y[i], ' ', w->_maxx);
	w->_cury = w->_curx = 0;
	return (OK);
}

int
wclear(w)
	register WINDOW *w;
{
	werase(w);
	w->_clear = 1;
	return (OK);
}

int
wclrtoeol(w)
	register WINDOW *w;
{
	memset(w->_y[w->_cury] + w->_curx, ' ', w->_maxx - w->_curx);
	return (OK);
}

int
wclrtobot(w)
	register WINDOW *w;
{
	register int i;

	wclrtoeol(w);
	for (i = w->_cury + 1; i < w->_maxy; i++)
		memset(w->_y[i], ' ', w->_maxx);
	return (OK);
}

int
wdeleteln(w)
	register WINDOW *w;
{
	register int i;

	for (i = w->_cury; i < w->_maxy - 1; i++)
		memcpy(w->_y[i], w->_y[i + 1], w->_maxx);
	memset(w->_y[w->_maxy - 1], ' ', w->_maxx);
	return (OK);
}

int
winsertln(w)
	register WINDOW *w;
{
	register int i;

	for (i = w->_maxy - 1; i > w->_cury; i--)
		memcpy(w->_y[i], w->_y[i - 1], w->_maxx);
	memset(w->_y[w->_cury], ' ', w->_maxx);
	return (OK);
}

int
winch(w)
	register WINDOW *w;
{
	return (w->_y[w->_cury][w->_curx] & 0377);
}

int
wstandout(w)
	WINDOW *w;
{
	w->_attr = 0200;
	return (OK);
}

int
wstandend(w)
	WINDOW *w;
{
	w->_attr = 0;
	return (OK);
}

int
box(w, vert, hor)
	register WINDOW *w;
	int vert, hor;
{
	register int i;
	int last;

	if (vert == 0)
		vert = '|';
	if (hor == 0)
		hor = '-';
	last = w->_maxx - 1;
	for (i = 0; i <= last; i++) {
		w->_y[0][i] = hor;
		w->_y[w->_maxy - 1][i] = hor;
	}
	for (i = 1; i < w->_maxy - 1; i++) {
		w->_y[i][0] = vert;
		w->_y[i][last] = vert;
	}
	return (OK);
}

int
touchwin(w)
	WINDOW *w;
{
	return (OK);		/* refresh compares every cell anyway */
}

/*
 * overlay/overwrite: copy src onto dst where they overlap on the
 * screen; overlay leaves dst alone under blanks of src.
 */
static int	c9_copywin __P((WINDOW *, WINDOW *, int));

static int
c9_copywin(src, dst, blanks)
	WINDOW *src, *dst;
	int blanks;
{
	register int y, x;
	int y0, y1, x0, x1;
	char c;

	y0 = src->_begy > dst->_begy ? src->_begy : dst->_begy;
	x0 = src->_begx > dst->_begx ? src->_begx : dst->_begx;
	y1 = src->_begy + src->_maxy;
	if (dst->_begy + dst->_maxy < y1)
		y1 = dst->_begy + dst->_maxy;
	x1 = src->_begx + src->_maxx;
	if (dst->_begx + dst->_maxx < x1)
		x1 = dst->_begx + dst->_maxx;
	for (y = y0; y < y1; y++)
		for (x = x0; x < x1; x++) {
			c = src->_y[y - src->_begy][x - src->_begx];
			if (blanks || c != ' ')
				dst->_y[y - dst->_begy][x - dst->_begx] = c;
		}
	return (OK);
}

int
overwrite(src, dst)
	WINDOW *src, *dst;
{
	return (c9_copywin(src, dst, 1));
}

int
overlay(src, dst)
	WINDOW *src, *dst;
{
	return (c9_copywin(src, dst, 0));
}

int
clearok(w, b)
	WINDOW *w;
	int b;
{
	w->_clear = b;
	return (OK);
}

int
leaveok(w, b)
	WINDOW *w;
	int b;
{
	w->_leave = b;
	return (OK);
}

int
scrollok(w, b)
	WINDOW *w;
	int b;
{
	w->_scroll = b;
	return (OK);
}

int
keypad(w, b)
	WINDOW *w;
	int b;
{
	w->_keypad = b;
	return (OK);
}

int
idlok(w, b)
	WINDOW *w;
	int b;
{
	return (OK);
}

int
nodelay(w, b)
	WINDOW *w;
	int b;
{
	return (OK);
}

int
curs_set(n)
	int n;
{
	return (OK);
}

int
mvcur(oy, ox, ny, nx)
	int oy, ox, ny, nx;
{
	cup(ny, nx);
	fflush(stdout);
	return (OK);
}

static void
blankscreen()
{
	register int i;

	setattr(0);
	/* no clear-screen sequence: delete every line from the top (the
	   console has more rows than LINES, so delete a few extra) */
	outs("\033[H");
	for (i = 0; i < LINES + 12; i++)
		outs("\033[M");
	ty = tx = 0;
	for (i = 0; i < LINES; i++)
		memset(curscr->_y[i], ' ', COLS);
	curscr->_clear = 0;
}

int
wrefresh(w)
	register WINDOW *w;
{
	register int x;
	register char *wl, *sl;
	int y, sy, sx, n;

	if (w == curscr || curscr->_clear || (w->_clear &&
	    w->_maxy == LINES && w->_maxx == COLS)) {
		/* repaint: the terminal is cleared, then w goes up */
		blankscreen();
		w->_clear = 0;
	} else if (w->_clear) {
		/* a part-screen window: blank its area on the terminal */
		for (y = 0; y < w->_maxy; y++)
			memset(curscr->_y[w->_begy + y] + w->_begx, 0177,
			    w->_maxx);
		w->_clear = 0;
	}
	if (w == curscr)
		w = stdscr;
	for (y = 0; y < w->_maxy; y++) {
		sy = w->_begy + y;
		if (sy >= LINES)
			break;
		wl = w->_y[y];
		sl = curscr->_y[sy] + w->_begx;
		n = w->_maxx;
		if (w->_begx + n > COLS)
			n = COLS - w->_begx;
		for (x = 0; x < n; x++) {
			if (wl[x] == sl[x])
				continue;
			sx = w->_begx + x;
			if (ty != sy || tx != sx)
				cup(sy, sx);
			setattr(wl[x] & 0200);
			outc(wl[x] & 0177);
			sl[x] = wl[x];
			tx++;
			if (tx >= COLS)
				ty = tx = -1;
		}
	}
	setattr(0);
	if (!w->_leave) {
		sy = w->_begy + w->_cury;
		sx = w->_begx + w->_curx;
		if (ty != sy || tx != sx)
			cup(sy, sx);
	}
	fflush(stdout);
	return (OK);
}

/* ------------------------------------------------------------ input */

static int
rawgetc()
{
	char c;

	if (pushback >= 0) {
		c = pushback;
		pushback = -1;
		return (c & 0377);
	}
	if (read(0, &c, 1) != 1)
		return (ERR);
	return (c & 0377);
}

int
wgetch(w)
	register WINDOW *w;
{
	register int c, d;

	if (!w->_leave || w == stdscr)
		wrefresh(w);
	c = rawgetc();
	if (c == 033 && w->_keypad) {
		d = rawgetc();
		if (d == '[' || d == 'O') {
			switch (rawgetc()) {
			case 'A':	return (KEY_UP);
			case 'B':	return (KEY_DOWN);
			case 'C':	return (KEY_RIGHT);
			case 'D':	return (KEY_LEFT);
			case 'H':	return (KEY_HOME);
			}
			return (ERR);
		}
		pushback = d;
	}
	if (c != ERR && echoit && c >= ' ' && c < 0177) {
		waddch(w, c);
		wrefresh(w);
	}
	return (c);
}

int
wgetstr(w, s)
	register WINDOW *w;
	char *s;
{
	register char *p;
	register int c;
	int oecho;

	oecho = echoit;
	echoit = 0;
	p = s;
	for (;;) {
		c = wgetch(w);
		if (c == ERR || c == '\n' || c == '\r')
			break;
		if (c == erasechar() || c == '\b' || c == 0177) {
			if (p > s) {
				p--;
				if (oecho) {
					if (w->_curx > 0)
						w->_curx--;
					waddch(w, ' ');
					w->_curx--;
					wrefresh(w);
				}
			}
			continue;
		}
		if (c == killchar()) {
			while (p > s) {
				p--;
				if (oecho && w->_curx > 0) {
					w->_curx--;
					waddch(w, ' ');
					w->_curx--;
				}
			}
			if (oecho)
				wrefresh(w);
			continue;
		}
		*p++ = c;
		if (oecho) {
			waddch(w, c);
			wrefresh(w);
		}
	}
	*p = '\0';
	echoit = oecho;
	return (c == ERR ? ERR : OK);
}

/* ------------------------------------------------------- tty modes */

static int
setmodes()
{
	return (ioctl(0, TIOCSETN, (char *)&tty_cur));
}

int
savetty()
{
	if (!tty_saved) {
		ioctl(0, TIOCGETP, (char *)&tty_orig);
		tty_saved = 1;
	}
	tty_cur = tty_orig;
	return (OK);
}

int
resetty()
{
	if (tty_saved)
		ioctl(0, TIOCSETN, (char *)&tty_orig);
	return (OK);
}

int
cbreak()
{
	tty_cur.sg_flags |= CBREAK;
	return (setmodes());
}

int
nocbreak()
{
	tty_cur.sg_flags &= ~CBREAK;
	return (setmodes());
}

int
raw()
{
	tty_cur.sg_flags |= RAW;
	return (setmodes());
}

int
noraw()
{
	tty_cur.sg_flags &= ~RAW;
	return (setmodes());
}

int
echo()
{
	echoit = 1;
	return (OK);
}

int
noecho()
{
	echoit = 0;
	return (OK);
}

int
nl()
{
	tty_cur.sg_flags |= CRMOD;
	return (setmodes());
}

int
nonl()
{
	tty_cur.sg_flags &= ~CRMOD;
	return (setmodes());
}

int
baudrate()
{
	return (9600);
}

int
erasechar()
{
	return (tty_orig.sg_erase & 0377);
}

int
killchar()
{
	return (tty_orig.sg_kill & 0377);
}

char *
unctrl(c)
	int c;
{
	static char buf[3];

	c &= 0177;
	if (c >= ' ' && c < 0177) {
		buf[0] = c;
		buf[1] = '\0';
	} else {
		buf[0] = '^';
		buf[1] = c ^ 0100;
		buf[2] = '\0';
	}
	return (buf);
}

int
beep()
{
	outc(07);
	fflush(stdout);
	return (OK);
}

int
flushinp()
{
	pushback = -1;
	return (OK);
}

int
napms(ms)
	int ms;
{
	if (ms >= 500)
		sleep((ms + 500) / 1000);
	return (OK);
}

/* ------------------------------------------------- formatted output */

/*
 * K&R has no varargs: the format and up to 24 argument words (six doubles) are
 * handed to sprintf. Coherent's cc passes every argument on the stack
 * in order, so the words arrive as they were pushed (pinned by the
 * dialect probe).
 */
int
wprintw(w, fmt, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23)
	WINDOW *w;
	char *fmt;
	int a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23;
{
	char buf[512];

	sprintf(buf, fmt, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23);
	return (waddstr(w, buf));
}

int
printw(fmt, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23)
	char *fmt;
	int a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23;
{
	return (wprintw(stdscr, fmt, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23));
}

int
mvprintw(y, x, fmt, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23)
	int y, x;
	char *fmt;
	int a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23;
{
	if (wmove(stdscr, y, x) == ERR)
		return (ERR);
	return (wprintw(stdscr, fmt, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23));
}

int
mvwprintw(w, y, x, fmt, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23)
	WINDOW *w;
	int y, x;
	char *fmt;
	int a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23;
{
	if (wmove(w, y, x) == ERR)
		return (ERR);
	return (wprintw(w, fmt, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20, a21, a22, a23));
}

int
wscanw(w, fmt, a, b, c, d, e, f, g, h)
	WINDOW *w;
	char *fmt;
	int a, b, c, d, e, f, g, h;
{
	char buf[256];

	if (wgetstr(w, buf) == ERR)
		return (ERR);
	return (sscanf(buf, fmt, a, b, c, d, e, f, g, h));
}

int
scanw(fmt, a, b, c, d, e, f, g, h)
	char *fmt;
	int a, b, c, d, e, f, g, h;
{
	return (wscanw(stdscr, fmt, a, b, c, d, e, f, g, h));
}

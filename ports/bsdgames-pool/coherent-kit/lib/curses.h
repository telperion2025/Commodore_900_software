/*
 * curses.h - a small curses for the BSD games on Coherent 0.7.3 (C900).
 *
 * Coherent ships no curses and no termcap library. The C900 console (and
 * TERM=d1 in /etc/profile) is a VT100, so this curses writes VT100/ANSI
 * sequences directly. It covers what the BSD games use: windows and
 * subwindows, the add/move/clear family, printw (K&R: up to eight
 * argument words), standout, input modes through sgtty, and keypad arrow
 * keys. Refresh compares each window against an image of the screen and
 * sends only the differences.
 */
#ifndef CURSES_H
#define CURSES_H

#include <c900.h>
#include <sgtty.h>

#define	ERR	(-1)
#define	OK	0

typedef	char	chtype;

typedef struct _window {
	int	_cury, _curx;		/* cursor, window-relative */
	int	_maxy, _maxx;		/* size in lines and columns */
	int	_begy, _begx;		/* screen position of the top left */
	char	_clear;			/* clear the screen on the next refresh */
	char	_leave;			/* leaveok: cursor may stay anywhere */
	char	_scroll;		/* scrollok */
	char	_sub;			/* lines belong to a parent window */
	char	_attr;			/* 0200 while standout is on */
	char	_keypad;		/* translate arrow-key sequences */
	char	**_y;			/* line pointers */
} WINDOW;

extern	WINDOW	*stdscr, *curscr;
extern	int	LINES, COLS;

/* arrow keys returned by wgetch() after keypad(win, TRUE) */
#define	KEY_DOWN	0402
#define	KEY_UP		0403
#define	KEY_LEFT	0404
#define	KEY_RIGHT	0405
#define	KEY_HOME	0406
#define	KEY_BACKSPACE	0407

#define	A_STANDOUT	0200
#define	A_REVERSE	0200
#define	A_NORMAL	0

WINDOW	*initscr __P((void));
int	endwin __P((void));
WINDOW	*newwin __P((int, int, int, int));
WINDOW	*subwin __P((WINDOW *, int, int, int, int));
int	delwin __P((WINDOW *));
int	wmove __P((WINDOW *, int, int));
int	waddch __P((WINDOW *, int));
int	waddstr __P((WINDOW *, char *));
int	waddnstr __P((WINDOW *, char *, int));
int	wclear __P((WINDOW *));
int	werase __P((WINDOW *));
int	wclrtoeol __P((WINDOW *));
int	wclrtobot __P((WINDOW *));
int	wrefresh __P((WINDOW *));
int	wgetch __P((WINDOW *));
int	wgetstr __P((WINDOW *, char *));
int	winch __P((WINDOW *));
int	wstandout __P((WINDOW *));
int	wstandend __P((WINDOW *));
int	wdeleteln __P((WINDOW *));
int	winsertln __P((WINDOW *));
int	box __P((WINDOW *, int, int));
int	touchwin __P((WINDOW *));
int	overwrite __P((WINDOW *, WINDOW *));
int	overlay __P((WINDOW *, WINDOW *));
int	clearok __P((WINDOW *, int));
int	leaveok __P((WINDOW *, int));
int	scrollok __P((WINDOW *, int));
int	keypad __P((WINDOW *, int));
int	idlok __P((WINDOW *, int));
int	nodelay __P((WINDOW *, int));
int	mvcur __P((int, int, int, int));
int	cbreak __P((void));
int	nocbreak __P((void));
int	raw __P((void));
int	noraw __P((void));
int	echo __P((void));
int	noecho __P((void));
int	nl __P((void));
int	nonl __P((void));
int	savetty __P((void));
int	resetty __P((void));
int	baudrate __P((void));
int	erasechar __P((void));
int	killchar __P((void));
char	*unctrl __P((int));
int	beep __P((void));
int	flushinp __P((void));
int	napms __P((int));
int	curs_set __P((int));

/* K&R: no variable arguments; up to eight argument words pass through */
#ifndef C900_LIB
int	printw __P((char *, ...));
int	wprintw __P((WINDOW *, char *, ...));
int	mvprintw __P((int, int, char *, ...));
int	mvwprintw __P((WINDOW *, int, int, char *, ...));
int	scanw __P((char *, ...));
int	wscanw __P((WINDOW *, char *, ...));
#endif

#define	crmode()		cbreak()
#define	nocrmode()		nocbreak()
#define	getyx(w, y, x)		((y) = (w)->_cury, (x) = (w)->_curx)
#define	getbegyx(w, y, x)	((y) = (w)->_begy, (x) = (w)->_begx)
#define	getmaxyx(w, y, x)	((y) = (w)->_maxy, (x) = (w)->_maxx)
#define	getmaxy(w)		((w)->_maxy)
#define	getmaxx(w)		((w)->_maxx)
#define	getcury(w)		((w)->_cury)
#define	getcurx(w)		((w)->_curx)

#define	addch(c)		waddch(stdscr, c)
#define	addstr(s)		waddstr(stdscr, s)
#define	addnstr(s, n)		waddnstr(stdscr, s, n)
#define	move(y, x)		wmove(stdscr, y, x)
#define	clear()			wclear(stdscr)
#define	erase()			werase(stdscr)
#define	clrtoeol()		wclrtoeol(stdscr)
#define	clrtobot()		wclrtobot(stdscr)
#define	refresh()		wrefresh(stdscr)
#define	getch()			wgetch(stdscr)
#define	getstr(s)		wgetstr(stdscr, s)
#define	inch()			winch(stdscr)
#define	standout()		wstandout(stdscr)
#define	standend()		wstandend(stdscr)
#define	deleteln()		wdeleteln(stdscr)
#define	insertln()		winsertln(stdscr)
#define	attron(a)		wstandout(stdscr)
#define	attroff(a)		wstandend(stdscr)
#define	wattron(w, a)		wstandout(w)
#define	wattroff(w, a)		wstandend(w)
#define	wnoutrefresh(w)		wrefresh(w)
#define	doupdate()		0

#define	mvwaddch(w, y, x, c)	(wmove(w, y, x) == ERR ? ERR : waddch(w, c))
#define	mvwaddstr(w, y, x, s)	(wmove(w, y, x) == ERR ? ERR : waddstr(w, s))
#define	mvwgetch(w, y, x)	(wmove(w, y, x) == ERR ? ERR : wgetch(w))
#define	mvwgetstr(w, y, x, s)	(wmove(w, y, x) == ERR ? ERR : wgetstr(w, s))
#define	mvwinch(w, y, x)	(wmove(w, y, x) == ERR ? ERR : winch(w))
#define	mvaddch(y, x, c)	mvwaddch(stdscr, y, x, c)
#define	mvaddstr(y, x, s)	mvwaddstr(stdscr, y, x, s)
#define	mvgetch(y, x)		mvwgetch(stdscr, y, x)
#define	mvgetstr(y, x, s)	mvwgetstr(stdscr, y, x, s)
#define	mvinch(y, x)		mvwinch(stdscr, y, x)

#endif /* CURSES_H */

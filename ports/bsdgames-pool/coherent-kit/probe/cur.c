/* libc900 curses probe: windows, standout, printw, then leave the screen */
#include <curses.h>
main()
{
	WINDOW *w;

	initscr();
	cbreak();
	noecho();
	clear();
	mvaddstr(1, 2, "CURSES-PROBE");
	move(3, 2);
	standout();
	addstr("STANDOUT");
	standend();
	mvprintw(5, 2, "printw %d %s %ld", 42, "str", 70000L);
	w = newwin(5, 20, 8, 30);
	box(w, '|', '-');
	mvwaddstr(w, 2, 2, "in-a-window");
	refresh();
	wrefresh(w);
	mvaddstr(15, 0, "CURDONE");
	refresh();
	sleep(1);
	endwin();
	return 0;
}

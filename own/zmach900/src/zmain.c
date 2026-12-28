/*
 * zmain.c - zm900, a Z-machine interpreter for Coherent on the C900.
 *
 * usage: zm [-d] [-r rows] [-c cols] [-s seed] story
 *   -d       dumb terminal: plain lines, no status line or windows
 *   -r, -c   screen size (default 25 x 80, or $LINES / $COLUMNS)
 *   -s       fixed random seed (for reproducible test runs)
 *
 * Copyright (c) 2026 Andrew Christison.  MIT licence (see ../LICENSE).
 */
#include "zm.h"
#include <signal.h>

char	*getenv();
long	time();

/* Say how to call the program, and stop. */
static void
usage()
{
	fprintf(stderr, "usage: zm [-d] [-r rows] [-c cols] [-s seed] story\n");
	exit(2);
}

/* The interrupt key: restore the terminal before leaving. */
static int
interrupt(s)
	int s;
{
	ioend();
	exit(1);
	return (0);
}

main(argc, argv)
	int argc;
	char **argv;
{
	char *story, *e;
	long seed;
	int i;

	story = (char *)0;
	seed = 0L;
	/* The environment gives the screen size, unless an option does. Values
	 * that cannot be right are ignored.
	 */
	if ((e = getenv("LINES")) != (char *)0 && atoi(e) > 4)
		scrrows = atoi(e);
	if ((e = getenv("COLUMNS")) != (char *)0 && atoi(e) > 20)
		scrcols = atoi(e);
	for (i = 1; i < argc; i++) {
		if (argv[i][0] == '-' && argv[i][1] == 'd')
			iodumb = 1;
		else if (argv[i][0] == '-' && argv[i][1] == 'r' && i + 1 < argc)
			scrrows = atoi(argv[++i]);
		else if (argv[i][0] == '-' && argv[i][1] == 'c' && i + 1 < argc)
			scrcols = atoi(argv[++i]);
		else if (argv[i][0] == '-' && argv[i][1] == 's' && i + 1 < argc)
			seed = (long)atoi(argv[++i]);
		else if (argv[i][0] == '-')
			usage();
		else
			story = argv[i];
	}
	if (story == (char *)0)
		usage();
	/* Keep the size within what the header can hold and a game can use. */
	if (scrrows < 5)
		scrrows = 5;
	if (scrrows > 60)
		scrrows = 60;
	if (scrcols < 30)
		scrcols = 30;
	if (scrcols > 132)
		scrcols = 132;
	zsrand(seed != 0L ? seed : time((long *)0));  /* the clock, unless -s is given */
	/* The story comes first: ioinit() needs its version. */
	zload(story);
	ioinit();
	signal(SIGINT, interrupt);
	zrun();
	ioend();
	exit(0);
}

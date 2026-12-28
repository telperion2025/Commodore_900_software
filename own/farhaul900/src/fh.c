/*
 * fh.c - Farhaul's thin C layer: the parts that need the C library.
 * Everything else (drawing, the 3D engine, the game) is Z8000 assembly.
 *
 * The keyboard is read without blocking the way lifts does it: a child
 * process does blocking reads on the raw tty and appends each key to a
 * scratch file; the game polls the file's size.
 */
#include <stdio.h>
#include <sgtty.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/timeb.h>

int open();
int creat();
int read();
int write();
int close();
int fork();
int kill();
int wait();
int unlink();
void exit();
char *mktemp();

static int keyfd = -1;  /* the key file, open for reading */
static int kidpid = -1;  /* the child that reads the keyboard */
static long keyseen;  /* keys taken from the file so far */
static struct sgttyb oldtty;  /* terminal settings to put back */
static char kname[] = "/tmp/fhkXXXXXX";

/* The next key, or -1 if none is waiting. The file only ever grows by one
 * byte for each key, so there is something to read when it is longer than
 * the number of keys already taken.
 */
int
key()
{
	struct stat st;
	char c;

	if (keyfd < 0)
		return -1;
	if (fstat(keyfd, &st) < 0 || st.st_size <= keyseen)
		return -1;
	if (read(keyfd, &c, 1) != 1)
		return -1;
	keyseen++;
	return c & 0x7F;
}

/* Milliseconds, the low 16 bits only: enough to measure short times by
 * subtraction. ftime counts in steps of the system clock, 10 ms.
 */
int
msec()
{
	struct timeb t;

	ftime(&t);
	return (int)((t.time * 1000L + t.millitm) & 0xFFFF);
}

/* The commander file: one fixed-size block, written and read whole. */
static char sname[] = "farhaul.sav";

/* Write the n bytes of buf to the save file. 0 if it went well, else -1. */
int
fsave(buf, n)
char *buf;
int n;
{
	int fd, r;

	if ((fd = creat(sname, 0644)) < 0)
		return -1;
	r = write(fd, buf, n);
	close(fd);
	return r == n ? 0 : -1;
}

/* Read the save file into buf. -1 if it is missing or too short. */
int
fload(buf, n)
char *buf;
int n;
{
	int fd, r;

	if ((fd = open(sname, 0)) < 0)
		return -1;
	r = read(fd, buf, n);
	close(fd);
	return r == n ? 0 : -1;
}

/* Make the key file and start the child. The file is unlinked at once: it
 * stays usable through the open descriptors and cannot be left behind.
 */
static
keyinit()
{
	struct sgttyb t;
	int w;
	char c;

	mktemp(kname);
	w = creat(kname, 0600);
	keyfd = open(kname, 0);
	unlink(kname);
	if (w < 0 || keyfd < 0)
		return -1;
	/* Raw mode: each key arrives at once, is not printed, and does not stop
	 * the program.
	 */
	gtty(0, &oldtty);
	gtty(0, &t);
	t.sg_flags |= RAW;
	t.sg_flags &= ~ECHO;
	stty(0, &t);
	kidpid = fork();
	if (kidpid == 0) {  /* the child: runs until it is killed */
		close(keyfd);
		for (;;)
			if (read(0, &c, 1) == 1)
				write(w, &c, 1);
	}
	close(w);
	return 0;
}

/* Stop the child and give the terminal back its settings. */
static
keydone()
{
	if (kidpid > 0) {
		kill(kidpid, 9);
		wait((int *)0);
	}
	stty(0, &oldtty);
}

/* Options: -b N [scene] runs N frames with fixed controls, for timing. The
 * others start the game in a special place, for testing one part of it.
 */
main(argc, argv)
int argc;
char **argv;
{
	int bench = 0, scene = 0;

	if (argc > 2 && argv[1][0] == '-' && argv[1][1] == 'b')
		bench = atoi(argv[2]);
	if (bench && argc > 3)
		scene = atoi(argv[3]);
	if (argc > 1 && argv[1][0] == '-' && argv[1][1] == 'd')
		scene = 9;	/* start lined up with a station: docking test */
	if (argc > 1 && argv[1][0] == '-' && argv[1][1] == 'c')
		scene = 8;	/* start with a pirate ahead: combat test */
	if (argc > 1 && argv[1][0] == '-' && argv[1][1] == 'r')
		scene = 6;	/* a rich, fully fitted commander: shop test */
	if (argc > 1 && argv[1][0] == '-' && argv[1][1] == 't')
		scene = 7;	/* start with a trader ahead: target practice */
	if (!bench && keyinit() < 0) {
		printf("farhaul: cannot make the key file in /tmp\n");
		exit(1);
	}
	game(bench, scene);
	if (!bench)
		keydone();
	exit(0);
}

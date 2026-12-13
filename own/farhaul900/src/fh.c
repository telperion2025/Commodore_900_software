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

static int keyfd = -1;
static int kidpid = -1;
static long keyseen;
static struct sgttyb oldtty;
static char kname[] = "/tmp/fhkXXXXXX";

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

int
msec()
{
	struct timeb t;

	ftime(&t);
	return (int)((t.time * 1000L + t.millitm) & 0xFFFF);
}

/* The commander file: one fixed-size block, written and read whole. */
static char sname[] = "farhaul.sav";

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
	gtty(0, &oldtty);
	gtty(0, &t);
	t.sg_flags |= RAW;
	t.sg_flags &= ~ECHO;
	stty(0, &t);
	kidpid = fork();
	if (kidpid == 0) {
		close(keyfd);
		for (;;)
			if (read(0, &c, 1) == 1)
				write(w, &c, 1);
	}
	close(w);
	return 0;
}

static
keydone()
{
	if (kidpid > 0) {
		kill(kidpid, 9);
		wait((int *)0);
	}
	stty(0, &oldtty);
}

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

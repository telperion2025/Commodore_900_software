/*
 * tmo SECONDS COMMAND [ARG ...] - run COMMAND, kill it after SECONDS.
 * Coherent has no timeout(1); mkall wraps the game smoke runs in this
 * so one game that loops at end of input cannot hang the whole build.
 * Exit status: the command's, or 124 when it was killed.
 */
#include <stdio.h>
#include <signal.h>
#include "c900.h"

int	child;
int	timedout;

int
onalarm(sig)
	int sig;
{
	timedout = 1;
	if (child > 0)
		kill(child, SIGKILL);
}

int
main(argc, argv)
	int argc;
	char **argv;
{
	int st, w;

	if (argc < 3) {
		fprintf(stderr, "usage: tmo seconds command [arg ...]\n");
		exit(2);
	}
	child = fork();
	if (child == 0) {
		execvp(argv[2], argv + 2);
		fprintf(stderr, "tmo: cannot run %s\n", argv[2]);
		exit(127);
	}
	if (child < 0) {
		fprintf(stderr, "tmo: cannot fork\n");
		exit(2);
	}
	signal(SIGALRM, onalarm);
	alarm((unsigned) atoi(argv[1]));
	st = 0;
	for (;;) {
		w = wait(&st);
		if (w == child)
			break;
		if (w == -1 && !timedout)
			break;		/* no child left */
		/* w == -1 after the alarm: the kill is on its way, wait again */
		if (w == -1 && timedout) {
			while ((w = wait(&st)) != child && w != -1)
				;
			break;
		}
	}
	alarm(0);
	if (timedout) {
		printf("tmo: %s killed after %s seconds\n", argv[2], argv[1]);
		exit(124);
	}
	exit((st >> 8) & 0377);
}

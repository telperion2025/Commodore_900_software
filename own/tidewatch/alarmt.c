/* alarmt.c - probe: does signal(SIGALRM)+alarm() interrupt a tty read
 * cleanly on Coherent 0.7.3?  alarmt [s]  (s = static handler) */
#include <stdio.h>
#include <signal.h>
int alarm();
int read();
void exit();
int got;  /* how often the handler ran */
/* The two handlers do the same. One is static, because the first version of
 * the game had a static handler and that was a suspect.
 */
int onal()
{
	signal(SIGALRM, onal);
	got++;
	return 0;
}
static int sonal()
{
	signal(SIGALRM, sonal);
	got++;
	return 0;
}
main(argc, argv)
int argc;
char **argv;
{
	char c;
	int n, i, st;

	st = argc > 1;  /* any argument: use the static one */
	for (i = 0; i < 3; i++) {
		if (st)
			signal(SIGALRM, sonal);
		else
			signal(SIGALRM, onal);
		/* Wait for a key for at most a second. If all is well and nothing is
		 * typed, the read ends with n = -1 and got goes up by one each time.
		 */
		alarm(1);
		n = read(0, &c, 1);
		alarm(0);
		printf("alarmt%c %d n=%d got=%d\n", st ? 's' : 'x', i, n, got);
	}
	exit(0);
}

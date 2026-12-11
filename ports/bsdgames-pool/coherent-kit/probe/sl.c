/* sleep / alarm / signal probe */
#include <stdio.h>
#include <signal.h>
int fired;
int onalrm() { fired++; return 0; }
main(argc, argv)
	int argc;
	char **argv;
{
	printf("sl: start %s\n", argc > 1 ? argv[1] : "-");
	fflush(stdout);
	if (argc > 1 && argv[1][0] == 's') {
		sleep(1);
		printf("sl: after sleep\n");
	}
	if (argc > 1 && argv[1][0] == 'a') {
		signal(SIGALRM, onalrm);
		alarm(1);
		pause();
		printf("sl: after pause, fired=%d\n", fired);
	}
	if (argc > 1 && argv[1][0] == 'e') {
		printf("sl: calling exit\n");
		fflush(stdout);
		exit(3);
	}
	printf("sl: end\n");
	return 0;
}

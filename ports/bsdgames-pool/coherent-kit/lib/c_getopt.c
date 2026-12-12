/*
 * c_getopt.c - from compat.c, split one group of routines to a file so that
 * a game links only the routines it calls (text is 64K a program).
 */
#define	C900_LIB
#include "c900.h"
#include <timeb.h>

/* getopt(3), from the classic public-domain AT&T version */
char	*optarg;
int	optind = 1;
int	opterr = 1;
int	optopt;

int
getopt(argc, argv, opts)
	int argc;
	char **argv;
	char *opts;
{
	static int sp = 1;
	register int c;
	register char *cp;

	if (sp == 1) {
		if (optind >= argc || argv[optind][0] != '-' ||
		    argv[optind][1] == '\0')
			return (-1);
		if (strcmp(argv[optind], "--") == 0) {
			optind++;
			return (-1);
		}
	}
	optopt = c = argv[optind][sp];
	if (c == ':' || (cp = strchr(opts, c)) == (char *)0) {
		if (opterr)
			fprintf(stderr, "%s: illegal option -- %c\n",
			    argv[0], c);
		if (argv[optind][++sp] == '\0') {
			optind++;
			sp = 1;
		}
		return ('?');
	}
	if (*++cp == ':') {
		if (argv[optind][sp + 1] != '\0')
			optarg = &argv[optind++][sp + 1];
		else if (++optind >= argc) {
			if (opterr)
				fprintf(stderr,
				    "%s: option requires an argument -- %c\n",
				    argv[0], c);
			sp = 1;
			return ('?');
		} else
			optarg = argv[optind++];
		sp = 1;
	} else {
		if (argv[optind][++sp] == '\0') {
			sp = 1;
			optind++;
		}
		optarg = (char *)0;
	}
	return (c);
}

/*
 * c900.h - BSD games compatibility layer for Coherent 0.7.3 on the C900.
 *
 * Coherent's libc predates ANSI C: there is no string.h, stdlib.h or
 * unistd.h, and several BSD routines (strchr, memcpy, getopt, random,
 * err, ...) are missing. This header declares what the BSD games need;
 * the missing routines live in libc900.a (compat.c), built and installed
 * by this directory's Makefile.
 *
 * Coherent cc is K&R C: no prototypes. Declarations use the 4.4BSD __P()
 * macro, so a host ANSI compiler (the kr-check gate) still sees full
 * prototypes and can warn about calls whose arguments K&R would pass
 * differently (int vs long, 0 vs a pointer): on the Z8001 int is 16 bits
 * while long and pointers are 32.
 */
#ifndef C900_H
#define C900_H

#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>	/* size_t and time_t are long on Coherent */

/* C900_KR: the host gate's view of the code exactly as Coherent cc sees it */
#ifdef __STDC__
#ifndef C900_KR
#define	__P(x)	x
#else
#define	__P(x)	()
#endif
#else
#define	__P(x)	()
#define	const
#define	volatile
#define	signed
#endif

/* ctype: Coherent's tolower/toupper flip the case bit unconditionally */
#undef	tolower
#undef	toupper
#define	tolower(c)	(isupper(c) ? ((c) | 040) : (c))
#define	toupper(c)	(islower(c) ? ((c) & ~040) : (c))
#ifndef isxdigit
#define	isxdigit(c)	(isdigit(c) || ((c) >= 'a' && (c) <= 'f') || \
			    ((c) >= 'A' && (c) <= 'F'))
#endif
#ifndef isgraph
#define	isgraph(c)	(isprint(c) && (c) != ' ')
#endif

#define	EXIT_SUCCESS	0
#define	EXIT_FAILURE	1
#define	RAND_MAX	32767

#define	STDIN_FILENO	0
#define	STDOUT_FILENO	1
#define	STDERR_FILENO	2
#ifndef	CTRL
#define	CTRL(c)		((c) & 037)
#endif
typedef	long	off_t;
typedef	int	pid_t;
typedef	int	sig_atomic_t;
typedef	int	uid_t;
typedef	int	gid_t;
#define	vfork	fork		/* Coherent: fork only */
#define	_exit	exit		/* not in Coherent's <sys/types.h> */

#ifndef	SEEK_SET
#define	SEEK_SET	0
#define	SEEK_CUR	1
#define	SEEK_END	2
#endif
#define	O_RDONLY	0
#define	O_WRONLY	1
#define	O_RDWR		2
#define	F_OK		0
#define	X_OK		1
#define	W_OK		2
#define	R_OK		4

#define	MAXPATHLEN	128
#define	PATH_MAX	128
#define	MAXNAMLEN	14
#define	CHAR_BIT	8
#define	INT_MAX		32767
#define	INT_MIN		(-32767-1)
#define	LONG_MAX	2147483647L
#define	SHRT_MAX	32767
#define	UCHAR_MAX	255

typedef	int	bool;
typedef	unsigned char	u_char;
typedef	unsigned short	u_short;
typedef	unsigned int	u_int;
typedef	unsigned long	u_long;
#define	true	1
#define	false	0
#define	TRUE	1
#define	FALSE	0

/* Coherent libc (declared here because Coherent has no header for them) */
char	*index __P((char *, int));
char	*rindex __P((char *, int));
int	strcmp __P((char *, char *));
int	strncmp __P((char *, char *, int));
char	*strcpy __P((char *, char *));
char	*strncpy __P((char *, char *, int));
char	*strcat __P((char *, char *));
char	*strncat __P((char *, char *, int));
int	strlen __P((char *));
int	atoi __P((char *));
long	atol __P((char *));
double	atof __P((char *));
char	*getenv __P((char *));
void	exit __P((int));
void	_exit __P((int));
int	abs __P((int));
int	rand __P((void));
void	srand __P((int));
void	free __P((char *));
void	qsort __P((char *, int, int, int (*)()));
long	time __P((long *));
char	*ctime __P((long *));
int	getpid __P((void));
int	getuid __P((void));
int	geteuid __P((void));
int	getgid __P((void));
int	setuid __P((int));
int	setgid __P((int));
char	*getlogin __P((void));
int	open __P((char *, int));
int	creat __P((char *, int));
int	close __P((int));
int	read __P((int, char *, int));
int	write __P((int, char *, int));
long	lseek __P((int, long, int));
int	unlink __P((char *));
int	access __P((char *, int));
int	chmod __P((char *, int));
int	dup __P((int));
int	dup2 __P((int, int));
int	pipe __P((int *));
int	fork __P((void));
int	wait __P((int *));
int	execl __P((char *, char *, ...));
int	execlp __P((char *, char *, ...));
int	execv __P((char *, char **));
int	execvp __P((char *, char **));
int	kill __P((int, int));
int	isatty __P((int));
char	*ttyname __P((int));
int	ioctl __P((int, int, char *));
int	sleep __P((unsigned));
unsigned alarm __P((unsigned));
int	pause __P((void));
int	system __P((char *));
int	chdir __P((char *));
char	*mktemp __P((char *));
int	umask __P((int));
int	sync __P((void));
long	ftell __P((FILE *));
int	fseek __P((FILE *, long, int));
int	fclose __P((FILE *));
int	fflush __P((FILE *));
int	fread __P((char *, int, int, FILE *));
int	fwrite __P((char *, int, int, FILE *));
int	ungetc __P((int, FILE *));
int	fgetc __P((FILE *));
int	fputc __P((int, FILE *));
int	printf __P((char *, ...));
int	fprintf __P((FILE *, char *, ...));
char	*sprintf __P((char *, char *, ...));
int	scanf __P((char *, ...));
int	fscanf __P((FILE *, char *, ...));
int	sscanf __P((char *, char *, ...));
void	perror __P((char *));
void	rewind __P((FILE *));
char	*crypt __P((char *, char *));
char	*getpass __P((char *));
int	pclose __P((FILE *));
char	*malloc __P((unsigned));
char	*calloc __P((unsigned, unsigned));
char	*realloc __P((char *, unsigned));

/* libc900 (compat.c) */
char	*strchr __P((char *, int));
char	*strrchr __P((char *, int));
char	*strdup __P((char *));
char	*strstr __P((char *, char *));
char	*strpbrk __P((char *, char *));
int	strspn __P((char *, char *));
int	strcspn __P((char *, char *));
char	*strsep __P((char **, char *));
char	*strtok __P((char *, char *));
int	strcasecmp __P((char *, char *));
int	strncasecmp __P((char *, char *, int));
int	strlcpy __P((char *, char *, int));
char	*strerror __P((int));
long	strtol __P((char *, char **, int));
char	*memcpy __P((char *, char *, int));
char	*memmove __P((char *, char *, int));
char	*memset __P((char *, int, int));
int	memcmp __P((char *, char *, int));
char	*memchr __P((char *, int, int));
void	bcopy __P((char *, char *, int));
void	bzero __P((char *, int));
long	random __P((void));
void	srandom __P((unsigned));
void	srandomdev __P((void));
int	getopt __P((int, char **, char *));
extern	char	*optarg;
extern	int	optind, opterr, optopt;
char	*getprogname __P((void));
void	setprogname __P((char *));
int	gethostname __P((char *, int));
int	usleep __P((long));
int	ftime();
/* termcap stand-ins in libc900 (they report no entry) */
extern	short	ospeed;
int	tgetent(), tgetnum(), tgetflag(), tputs();
char	*tgetstr(), *tgoto();
int	stat();
void	setpwent();		/* <sys/stat.h> declares only the struct */
int	fstat();
int	setjmp();	/* <setjmp.h> declares only jmp_buf */
void	longjmp();
char	*fgetln __P((FILE *, int *));

/*
 * err(3) family. K&R has no variable arguments: up to six arguments
 * after the format are passed through (missing ones are harmless).
 */
#ifndef C900_LIB
void	err __P((int, char *, ...));
void	errx __P((int, char *, ...));
void	warn __P((char *, ...));
void	warnx __P((char *, ...));
int	snprintf __P((char *, int, char *, ...));
#endif

extern	int	errno;

#endif /* C900_H */

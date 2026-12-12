/*
 * c900.c - what Umoria's unix.c provides, for Coherent 0.7.3 on the
 * C900: the player's name, ~ in file names, and open() with the
 * O_CREAT/O_EXCL/O_TRUNC flags Coherent's open() lacks.
 * GPL-3.0-or-later, like Umoria.
 */
#include <stdio.h>

#include "config.h"
#include "constant.h"
#include "types.h"
#include "externs.h"

#undef open
#undef fopen

char *getenv();

void user_name(buf)
char *buf;
{
	char *p;

	p = getenv("USER");
	if (p == NULL || p[0] == 0)
		p = getenv("LOGNAME");
	if (p == NULL || p[0] == 0)
		p = "player";
	strcpy(buf, p);
}

/* ~/x becomes $HOME/x; ~user is not supported */
int tilde(file, exp)
char *file, *exp;
{
	char *h;

	*exp = '\0';
	if (file == NULL)
		return (0);
	if (*file == '~') {
		file++;
		if (*file != '/' && *file != '\0')
			return (0);
		h = getenv("HOME");
		if (h == NULL)
			return (0);
		strcpy(exp, h);
	}
	strcat(exp, file);
	return (1);
}

FILE *tfopen(file, mode)
char *file;
char *mode;
{
	char buf[128];

	if (tilde(file, buf))
		return (fopen(buf, mode));
	return (NULL);
}

int topen(file, flags, mode)
char *file;
int flags, mode;
{
	char buf[128];
	int fd;

	if (!tilde(file, buf))
		return (-1);
	if (flags & O_CREAT) {
		fd = open(buf, 0);
		if (fd >= 0) {
			close(fd);
			if (flags & O_EXCL)
				return (-1);
			if (!(flags & O_TRUNC))
				return (open(buf, flags & 3));
		}
		fd = creat(buf, mode);
		if (fd < 0 || (flags & 3) == 1)
			return (fd);
		close(fd);
	}
	return (open(buf, flags & 3));
}

int system_cmd(p)
char *p;
{
	return (-1);
}

/* BSD routines Coherent's libc lacks */
char *strchr(s, c)
register char *s;
int c;
{
	for (; *s; s++)
		if (*s == c)
			return (s);
	return (c == 0 ? s : NULL);
}

char *strrchr(s, c)
register char *s;
int c;
{
	char *r;

	r = NULL;
	for (; *s; s++)
		if (*s == c)
			r = s;
	return (c == 0 ? s : r);
}

/* n is unsigned: Umoria clears the 52 KB cave with it */
void bzero(p, n)
register char *p;
register unsigned n;
{
	while (n != 0) {
		*p++ = 0;
		n--;
	}
}

/* one player at a time on this machine: locking always succeeds */
int flock(fd, op)
int fd, op;
{
	return (0);
}

int sigsetmask(m)
int m;
{
	return (0);
}

/* a long read through a pointer: see mkport.py's lgetfix() */
long lget(p)
long *p;
{
	return (*p);
}

/*-
 * Copyright (c) 1983, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * @(#)room.c	8.1 (Berkeley) 5/31/93
 * $FreeBSD: src/games/battlestar/room.c,v 1.7.2.2 2001/03/05 11:45:36 kris Exp $
 * $DragonFly: src/games/battlestar/room.c,v 1.3 2006/08/08 16:47:20 pavalos Exp $
 */

#include "externs.h"
#include "pathnames.h"

/*
 * Coherent port: the room descriptions (66K of text) live in _PATH_ROOMS,
 * NUL-terminated, at the offset the room table holds; the data segment
 * of a Coherent program is 64K.
 */
static FILE *roomfp;

static long
roomnum(pp)
	char **pp;
{
	char *p;
	long n;

	p = *pp;
	while (*p == ' ')
		p++;
	n = 0;
	while (*p >= '0' && *p <= '9')
		n = n * 10 + (*p++ - '0');
	*pp = p;
	return (n);
}

static void
roomline(r, pp)
	struct room *r;
	char **pp;
{
	int j;

	for (j = 0; j < 8; j++)
		r->link[j] = (int) roomnum(pp);
	r->desc = roomnum(pp);
}

/*
 * Coherent port: read the day and night room tables from _PATH_ROOMTAB,
 * one room a line: 8 day links, day description offset, 8 night links,
 * night description offset, then the name (the same by day and night).
 */
void
loadrooms()
{
	FILE *fp;
	char line[160];
	char *p, *name;
	int i, n;

	dayfile = (struct room *) calloc(NUMOFROOMS + 1, sizeof (struct room));
	nightfile = (struct room *) calloc(NUMOFROOMS + 1, sizeof (struct room));
	if (dayfile == NULL || nightfile == NULL) {
		fputs("battlestar: no memory for the rooms\n", stderr);
		exit(1);
	}
	if ((fp = fopen(_PATH_ROOMTAB, "r")) == NULL) {
		perror(_PATH_ROOMTAB);
		exit(1);
	}
	for (i = 0; i <= NUMOFROOMS; i++) {
		if (fgets(line, sizeof line, fp) == NULL) {
			fprintf(stderr, "%s: short\n", _PATH_ROOMTAB);
			exit(1);
		}
		p = line;
		roomline(&dayfile[i], &p);
		roomline(&nightfile[i], &p);
		if (*p == ' ')
			p++;
		n = strlen(p);
		if (n > 0 && p[n - 1] == '\n')
			p[--n] = '\0';
		name = NULL;
		if (n > 0) {
			if ((name = malloc((unsigned) n + 1)) == NULL) {
				fputs("battlestar: no memory for the rooms\n", stderr);
				exit(1);
			}
			strcpy(name, p);
		}
		dayfile[i].name = nightfile[i].name = name;
	}
	fclose(fp);
}

void
writedes()
{
	int compass;
	int c;

	printf("\n\t%s\n", location[position].name);
	if (beenthere[position] < 3 && location[position].desc != 0L) {
		compass = NORTH;
		if (roomfp == NULL && (roomfp = fopen(_PATH_ROOMS, "r")) == NULL) {
			perror(_PATH_ROOMS);
			return;
		}
		fseek(roomfp, location[position].desc, 0);
		while ((c = getc(roomfp)) != 0 && c != EOF)
			if (c != '-' && c != '*' && c != '+') {
				putchar((int)c);
			} else {
				if (c != '*')
					printf("%s", truedirec(compass, c));
				compass++;
			}
	}
}

void
printobjs()
{
	unsigned int *p;
	int n;

	p = location[position].objects;
	printf("\n");
	for (n = 0; n < NUMOFOBJECTS; n++)
		if (testbit(p, n) && objdes[n])
			puts(objdes[n]);
}

void
whichway(here)
	struct room here;
{
	switch (direction) {
	case NORTH:
		left = here.west;
		right = here.east;
		ahead = here.north;
		back = here.south;
		break;

	case SOUTH:
		left = here.east;
		right = here.west;
		ahead = here.south;
		back = here.north;
		break;

	case EAST:
		left = here.north;
		right = here.south;
		ahead = here.east;
		back = here.west;
		break;

	case WEST:
		left = here.south;
		right = here.north;
		ahead = here.west;
		back = here.east;
		break;
	}
}

const char *
truedirec(way, option)
	int way;
	unsigned int option;
{
	switch (way) {
	case NORTH:
		switch (direction) {
		case NORTH:
			return ("ahead");
		case SOUTH:
			return (option == '+' ? "behind you" : "back");
		case EAST:
			return ("left");
		case WEST:
			return ("right");
		}

	case SOUTH:
		switch (direction) {
		case NORTH:
			return (option == '+' ? "behind you" : "back");
		case SOUTH:
			return ("ahead");
		case EAST:
			return ("right");
		case WEST:
			return ("left");
		}

	case EAST:
		switch (direction) {
		case NORTH:
			return ("right");
		case SOUTH:
			return ("left");
		case EAST:
			return ("ahead");
		case WEST:
			return (option == '+' ? "behind you" : "back");
		}

	case WEST:
		switch (direction) {
		case NORTH:
			return ("left");
		case SOUTH:
			return ("right");
		case EAST:
			return (option == '+' ? "behind you" : "back");
		case WEST:
			return ("ahead");
		}

	default:
		printf("Error: room %d.  More than four directions wanted.",
		    position);
		return ("!!");
	}
}

void
newway(thisway)
	int thisway;
{
	switch (direction) {
	case NORTH:
		switch (thisway) {
		case LEFT:
			direction = WEST;
			break;
		case RIGHT:
			direction = EAST;
			break;
		case BACK:
			direction = SOUTH;
			break;
		}
		break;
	case SOUTH:
		switch (thisway) {
		case LEFT:
			direction = EAST;
			break;
		case RIGHT:
			direction = WEST;
			break;
		case BACK:
			direction = NORTH;
			break;
		}
		break;
	case EAST:
		switch (thisway) {
		case LEFT:
			direction = NORTH;
			break;
		case RIGHT:
			direction = SOUTH;
			break;
		case BACK:
			direction = WEST;
			break;
		}
		break;
	case WEST:
		switch (thisway) {
		case LEFT:
			direction = SOUTH;
			break;
		case RIGHT:
			direction = NORTH;
			break;
		case BACK:
			direction = EAST;
			break;
		}
		break;
	}
}

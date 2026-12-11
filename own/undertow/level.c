/*
 * level.c - the maps.  32x32 cells; rows may be short (the rest is
 * wall).  Legend:
 *   # % & = ! $   walls (textures 0-5)      X  the way out
 *   D  door       L  locked door (needs a key)
 *   > v < ^  player start, facing east/south/west/north
 *   r  hound      t  bell sentinel          w  warden
 *   h  tonic      a  lamp oil               k  key        g  relic
 */
#include "ray.h"

#include "levels.inc"	/* made by art/levels.py */

char *levelname(n)
int n;
{
	return lvname[n];
}

int nlevels()
{
	return sizeof lvtab / sizeof lvtab[0];
}

loadlevel(n)
int n;
{
	char **lv, *row;
	int x, y, c, k, end;

	lv = lvtab[n];
	nact = 0;
	for (y = 0; y < MAPH * MAPW; y++) {
		map[y] = C_WALL;
		doorpos[y] = 0;
	}
	end = 0;
	for (y = 0; y < MAPH; y++) {
		row = end ? 0 : lv[y];
		if (row == 0)
			end = 1;
		for (x = 0; x < MAPW; x++) {
			c = row && *row ? *row++ : '#';
			k = C_EMPTY;
			switch (c) {
			case '#': k = 1; break;
			case '%': k = 2; break;
			case '&': k = 3; break;
			case '=': k = 4; break;
			case '!': k = 5; break;
			case '$': k = 6; break;
			case 'X': k = C_EXIT; break;
			case 'D': k = C_DOOR; break;
			case 'L': k = C_LOCK; break;
			case '>': pang = 0; goto start;
			case 'v': pang = 256; goto start;
			case '<': pang = 512; goto start;
			case '^': pang = 768;
			start:
				px = (x << 8) + 128;
				py = (y << 8) + 128;
				break;
			case 'r': addactor(K_RUSH, (x << 8) + 128, (y << 8) + 128); break;
			case 't': addactor(K_TURRET, (x << 8) + 128, (y << 8) + 128); break;
			case 'w': addactor(K_WARDEN, (x << 8) + 128, (y << 8) + 128); break;
			case 'h': addactor(K_HEALTH, (x << 8) + 128, (y << 8) + 128); break;
			case 'a': addactor(K_AMMO, (x << 8) + 128, (y << 8) + 128); break;
			case 'k': addactor(K_KEY, (x << 8) + 128, (y << 8) + 128); break;
			case 'g': addactor(K_GEM, (x << 8) + 128, (y << 8) + 128); break;
			}
			/* the outer ring is always solid */
			if (x == 0 || y == 0 || x == MAPW - 1 || y == MAPH - 1)
				if (k == C_EMPTY)
					k = 1;
			MAP(x, y) = k;
		}
	}
}

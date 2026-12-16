/*
 * ray.h - shared definitions for the maze raycaster.
 *
 * K&R C for Coherent cc on the Z8000: int is 16 bits, no prototypes,
 * no const, no string.h.  Every product that can pass 32767 is done
 * in long.  Positions are 8.8 fixed point (256 = one map cell),
 * directions are 1.14 (16384 = 1.0), angles are 0..1023.
 */

/* view geometry, in screen pixels; one ray per 4-pixel nibble */
/* view size: art/setview.py rewrites these and the asm headers */
#define VWB	24		/* view width in bytes */
#define VW	(VWB * 8)	/* view width in pixels */
#define NRAY	(VWB * 2)	/* rays: two per byte */
#define VH	120		/* view height in rows */
#define VMID	(VH / 2)
#define HSCALE	(74240L * VWB / 48)	/* wall rows at distance 1, *256 */

/* where the view sits on the 1024x800 screen */
#define SCR_X	((128 - VWB) / 2)	/* byte column of the view */
#define SCR_Y	120			/* first row of the view */

/* story cards: CARDH rows of fb, centred on the view (art/setview.py) */
#define CARDH	200

#define MAPW	32
#define MAPH	32

/* map cells: 1..6 walls (texture cell-1), then the specials */
#define C_EMPTY	0
#define C_WALL	1
#define C_EXIT	7	/* the way out: use it to finish the level */
#define C_DOOR	8	/* sliding door, state in doorpos[] */
#define C_LOCK	9	/* door that needs a key */
#define T_EXIT	6	/* textures of the specials */
#define T_DOOR	7
#define T_LOCK	5

#define NTEX	8
#define MAXRUN	20
#define MAXSPR	32

/* the frame: FBP bytes a row, the view at bytes FBX .. FBX+VWB-1 of
   rows 0 .. VH-1.  Small views keep whole 128-byte screen rows (story
   cards run wider than the view); a view of 48x200 or more holds the
   cards itself, so fb is the view alone and the data segment keeps
   room to spare (art/setview.py) */
#define SCRP	128		/* screen bytes a row */
#define FBP	128
#define FBX	SCR_X
extern unsigned char fb[CARDH > VH ? CARDH : VH][FBP];
extern unsigned char map[MAPH * MAPW];
#define MAP(x, y)	map[((y) << 5) + (x)]
extern unsigned char doorpos[MAPH * MAPW];	/* 0 shut .. 255 open */
extern int zbuf[NRAY];			/* perpendicular distance per ray, 8.8 */

extern int px, py, pang;		/* player: 8.8 cell coords, angle */

/* sprites to draw this frame */
extern int nspr;
extern int sprx[MAXSPR], spry[MAXSPR], sprimg[MAXSPR];

/* actors: enemies and pickups */
#define K_RUSH		0	/* fast, hits up close */
#define K_TURRET	1	/* fixed, shoots */
#define K_WARDEN	2	/* slow, tough, shoots */
#define K_HEALTH	3	/* first pickup kind */
#define K_AMMO		4
#define K_KEY		5
#define K_GEM		6
#define NKIND		7
#define MAXACT	48
extern int nact;
extern int ax[MAXACT], ay[MAXACT], akind[MAXACT], ast[MAXACT];
extern int ahp[MAXACT], atm[MAXACT];

/* the player */
extern int health, ammo, keys, weapon, score, level;

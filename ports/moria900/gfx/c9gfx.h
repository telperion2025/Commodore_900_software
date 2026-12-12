/*
 * c9gfx.h - tile and text screen for Umoria on the C900 hi-res display.
 *
 * The 1024x800 monochrome bitmap sits at physical 0x3E0000, 128 bytes
 * per scanline, most significant bit leftmost, 1 = lit. We reach it
 * through /dev/mem. Layout:
 *   map      24 x 19 tiles of 16x16 art drawn at 2x (768 x 608 pixels)
 *   panel    30 text columns at x = 784, 30 rows of 20 pixels
 *   messages 128 text columns under the map, 9 rows of 20 pixels
 *   page     instead of the map, an 80 x 24 text page (menus, stores,
 *            the character sheet), rows 24 pixels apart
 * Everything is kept in shadow arrays and written in 32-line bands, one
 * lseek and one 4 KB write per changed band.
 *
 * K&R C for Coherent cc. Copyright (C) 2026; GPL-3.0-or-later, like
 * the Umoria sources it is built with.
 */
#define GX_MAPW		24
#define GX_MAPH		19
#define GX_PCOLS	30
#define GX_PROWS	30
#define GX_MCOLS	128
#define GX_MROWS	9
#define GX_PGCOLS	80
#define GX_PGROWS	24
#define GX_INVERSE	0x80	/* or into a text char for inverse video */

int gx_open();		/* (tilefile, fontfile) -> 0 or -1 */
void gx_close();
void gx_tile();		/* (x, y, tile) map cell */
void gx_panel();	/* (row, col, str) panel text */
void gx_msg();		/* (row, col, str) message area text */
void gx_clrpanel();
void gx_clrmsg();
void gx_flush();	/* write every changed band to the screen */
void gx_redraw();	/* mark the whole screen changed */
void gx_page();		/* (on) 1: show the text page in place of the map */
void gx_ptext();	/* (row, col, str) page text */

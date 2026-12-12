/*
 * vdidemo.c - first light for the gem900 VDI: draws a GEM-style
 * desktop (grey desktop, menu bar, a window with title, info line,
 * scroll bars and text, line styles, a copied block) on the C900
 * hi-res screen and exits silently.  Build on Coherent: cc vdidemo.c
 * Host reference: cc -DHOSTFB -o vdidemo vdidemo.c && ./vdidemo out.pbm
 * (the in-emulator gate compares the C900 screen with that file)
 */
#include "vdi.c"

void exit();

int frame(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
	v_finterior = FIS_SOLID;
	v_fcolor = 0;
	v_fperim = 1;
	v_bar(x1, y1, x2, y2);
	return 0;
}

int window(x, y, w, h, title, info)
int x, y, w, h;
char *title, *info;
{
	int x2, y2, tw, pts[4];

	x2 = x + w - 1;
	y2 = y + h - 1;
	v_mode = MD_REPLACE;
	frame(x, y, x2, y2);			/* work area */
	/* title bar: closer, striped mover, fuller */
	frame(x, y, x2, y + 19);
	frame(x, y, x + 19, y + 19);
	v_lcolor = 1; v_lstyle = 0xFFFF;
	pts[0] = x + 5; pts[1] = y + 5; pts[2] = x + 14; pts[3] = y + 14;
	v_pline(2, pts);
	pts[0] = x + 14; pts[1] = y + 5; pts[2] = x + 5; pts[3] = y + 14;
	v_pline(2, pts);
	frame(x2 - 19, y, x2, y + 19);
	frame(x2 - 15, y + 4, x2 - 4, y + 15);
	v_finterior = FIS_PATTERN; v_fcolor = 1; v_fperim = 0;
	vsf_style(3);
	vr_recfl(x + 21, y + 2, x2 - 21, y + 17);
	tw = 0;
	while (title[tw]) tw++;
	tw = tw * 8 + 16;
	v_finterior = FIS_SOLID; v_fcolor = 0; v_fperim = 0;
	vr_recfl(x + (w - tw) / 2, y + 2, x + (w + tw) / 2, y + 17);
	v_tcolor = 1;
	v_gtext(x + (w - tw) / 2 + 8, y + 2, title);
	/* info line */
	frame(x, y + 19, x2, y + 39);
	v_gtext(x + 6, y + 21, info);
	/* vertical scroll bar with a slider */
	frame(x2 - 19, y + 39, x2, y2 - 19);
	v_finterior = FIS_PATTERN; v_fcolor = 1; v_fperim = 0;
	vsf_style(4);
	vr_recfl(x2 - 18, y + 60, x2 - 1, y2 - 40);
	frame(x2 - 19, y + 39, x2, y + 59);
	frame(x2 - 19, y2 - 39, x2, y2 - 19);
	frame(x2 - 18, y + 90, x2 - 1, y + 150);
	/* horizontal scroll bar */
	frame(x, y2 - 19, x2 - 19, y2);
	frame(x2 - 19, y2 - 19, x2, y2);
	return 0;
}

int main(argc, argv)
int argc;
char *argv[];
{
	int i, pts[8];
	static char *lines[] = {
		"GEM on Coherent 0.7.3",
		"Commodore 900, 1024 x 800 hi-res",
		"",
		"VDI primitives: v_bar  v_pline  v_gtext",
		"vr_recfl  vro_cpyfm  vsf_style  vswr_mode",
		0
	};

	v_clrwk();
	/* desktop: GEM's 50% grey */
	v_mode = MD_REPLACE;
	v_finterior = FIS_PATTERN; v_fcolor = 1; v_fperim = 0;
	vsf_style(4);
	vr_recfl(0, 20, V_W - 1, V_H - 1);
	/* menu bar */
	v_finterior = FIS_SOLID; v_fcolor = 0; v_fperim = 0;
	vr_recfl(0, 0, V_W - 1, 19);
	v_lcolor = 1; v_lstyle = 0xFFFF;
	pts[0] = 0; pts[1] = 19; pts[2] = V_W - 1; pts[3] = 19;
	v_pline(2, pts);
	v_tcolor = 1;
	v_gtext(16, 2, " Desk  File  View  Options");
	/* inverted (selected) menu title, as the AES draws it */
	v_mode = MD_XOR;
	v_finterior = FIS_SOLID; v_fcolor = 1;
	vr_recfl(64, 1, 111, 18);
	v_mode = MD_REPLACE;

	window(120, 80, 560, 360, " C900 ", "6 items, 1,184,624 bytes");
	for (i = 0; lines[i]; i++)
		v_gtext(140, 140 + i * 20, lines[i]);
	/* line styles: solid, dashed, dotted, a fan of diagonals */
	v_lcolor = 1;
	v_lstyle = 0xFFFF;
	pts[0] = 140; pts[1] = 260; pts[2] = 640; pts[3] = 260;
	v_pline(2, pts);
	v_lstyle = 0xFF00;
	pts[1] = pts[3] = 270;
	v_pline(2, pts);
	v_lstyle = 0xAAAA;
	pts[1] = pts[3] = 280;
	v_pline(2, pts);
	v_lstyle = 0xFFFF;
	for (i = 0; i < 9; i++) {
		pts[0] = 140; pts[1] = 400;
		pts[2] = 140 + i * 30; pts[3] = 300;
		v_pline(2, pts);
	}
	/* a second window, clipped to the screen edge */
	window(560, 380, 440, 300, " Coherent ", "/usr/games");
	vs_clip(1, 562, 422, 978, 657);
	v_tcolor = 1;
	v_gtext(580, 440, "moo     fortune     rubik     wump");
	v_gtext(580, 470, "clipped text runs off the window edge here ->");
	vs_clip(0, 0, 0, 0, 0);
	/* vro_cpyfm: copy the menu bar's first title into the desktop */
	vro_cpyfm(16, 0, 40, 720, 200, 20);
	vro_cpyfm(16, 0, 300, 721, 200, 20);	/* unaligned path */

#ifdef HOSTFB
	vdi_dump(argc > 1 ? argv[1] : "vdidemo.pbm");
#endif
	/* no output on Coherent: a console line would scroll the bitmap,
	   and the in-emulator gate compares it with the host rendering */
	exit(0);
	return 0;
}

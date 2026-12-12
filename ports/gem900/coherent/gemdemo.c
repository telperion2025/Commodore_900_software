/*
 * gemdemo.c - the vdidemo scene again, but drawn by a GEM client through
 * the standard VDI bindings (libvdi.c) and the VDI server (vdisrv.c).
 * It must produce exactly the same screen as vdidemo, which is the gate.
 * Then it shows the mouse cursor and follows the serial mouse until the
 * right button is pressed.
 *
 * Coherent:  cc vdisrv.c; mv l.out /bin/vdisrv; cc gemdemo.c
 * Host:      cc -DHOSTFB -DINPROC -o gemdemo gemdemo.c && ./gemdemo out.pbm
 */
#include "libvdi.c"

int h;

int frame(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
	int p[4];

	vsf_interior(h, 1);
	vsf_color(h, 0);
	vsf_perimeter(h, 1);
	p[0] = x1; p[1] = y1; p[2] = x2; p[3] = y2;
	v_bar(h, p);
	return 0;
}

int fill(style, color, x1, y1, x2, y2)
int style, color, x1, y1, x2, y2;
{
	int p[4];

	if (style) {
		vsf_interior(h, 2);
		vsf_style(h, style);
	} else
		vsf_interior(h, 1);
	vsf_color(h, color);
	p[0] = x1; p[1] = y1; p[2] = x2; p[3] = y2;
	vr_recfl(h, p);
	return 0;
}

int line(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
	int p[4];

	p[0] = x1; p[1] = y1; p[2] = x2; p[3] = y2;
	v_pline(h, 2, p);
	return 0;
}

int window(x, y, w, hh, title, info)
int x, y, w, hh;
char *title, *info;
{
	int x2, y2, tw;

	x2 = x + w - 1;
	y2 = y + hh - 1;
	vswr_mode(h, 1);
	frame(x, y, x2, y2);
	frame(x, y, x2, y + 19);
	frame(x, y, x + 19, y + 19);
	vsl_color(h, 1);
	vsl_type(h, 1);
	line(x + 5, y + 5, x + 14, y + 14);
	line(x + 14, y + 5, x + 5, y + 14);
	frame(x2 - 19, y, x2, y + 19);
	frame(x2 - 15, y + 4, x2 - 4, y + 15);
	fill(3, 1, x + 21, y + 2, x2 - 21, y + 17);
	for (tw = 0; title[tw]; tw++)
		;
	tw = tw * 8 + 16;
	fill(0, 0, x + (w - tw) / 2, y + 2, x + (w + tw) / 2, y + 17);
	vst_color(h, 1);
	v_gtext(h, x + (w - tw) / 2 + 8, y + 2, title);
	frame(x, y + 19, x2, y + 39);
	v_gtext(h, x + 6, y + 21, info);
	frame(x2 - 19, y + 39, x2, y2 - 19);
	fill(4, 1, x2 - 18, y + 60, x2 - 1, y2 - 40);
	frame(x2 - 19, y + 39, x2, y + 59);
	frame(x2 - 19, y2 - 39, x2, y2 - 19);
	frame(x2 - 18, y + 90, x2 - 1, y + 150);
	frame(x, y2 - 19, x2 - 19, y2);
	frame(x2 - 19, y2 - 19, x2, y2);
	return 0;
}

int main(argc, argv)
int argc;
char *argv[];
{
	int i, wi[11], wo[57], hh, vv, p[8];
#ifndef HOSTFB
	int b, mx, my;
#endif
	static char *lines[] = {
		"GEM on Coherent 0.7.3",
		"Commodore 900, 1024 x 800 hi-res",
		"",
		"VDI primitives: v_bar  v_pline  v_gtext",
		"vr_recfl  vro_cpyfm  vsf_style  vswr_mode",
		0
	};

	for (i = 0; i < 10; i++)
		wi[i] = 1;
	wi[10] = 2;		/* raster coordinates */
	v_opnwk(wi, &h, wo);
	if (h == 0)
		return 1;
	vst_alignment(h, 0, 5, &hh, &vv);	/* top alignment, as the AES */
	vsf_perimeter(h, 0);
	fill(4, 1, 0, 20, wo[0], wo[1]);
	fill(0, 0, 0, 0, wo[0], 19);
	vsl_color(h, 1);
	vsl_type(h, 1);
	line(0, 19, wo[0], 19);
	vst_color(h, 1);
	v_gtext(h, 16, 2, " Desk  File  View  Options");
	vswr_mode(h, 3);
	vsf_perimeter(h, 0);
	fill(0, 1, 64, 1, 111, 18);
	vswr_mode(h, 1);

	window(120, 80, 560, 360, " C900 ", "6 items, 1,184,624 bytes");
	for (i = 0; lines[i]; i++)
		v_gtext(h, 140, 140 + i * 20, lines[i]);
	vsl_color(h, 1);
	vsl_type(h, 1);
	line(140, 260, 640, 260);
	vsl_type(h, 5);
	line(140, 270, 640, 270);
	vsl_type(h, 7);
	line(140, 280, 640, 280);
	vsl_type(h, 1);
	for (i = 0; i < 9; i++)
		line(140, 400, 140 + i * 30, 300);
	window(560, 380, 440, 300, " Coherent ", "/usr/games");
	p[0] = 562; p[1] = 422; p[2] = 978; p[3] = 657;
	vs_clip(h, 1, p);
	vst_color(h, 1);
	v_gtext(h, 580, 440, "moo     fortune     rubik     wump");
	v_gtext(h, 580, 470, "clipped text runs off the window edge here ->");
	vs_clip(h, 0, p);
	p[0] = 16; p[1] = 0; p[2] = 215; p[3] = 19;
	p[4] = 40; p[5] = 720; p[6] = 239; p[7] = 739;
	vro_cpyfm(h, 3, p, (char *)0, (char *)0);
	p[4] = 300; p[5] = 721; p[6] = 499; p[7] = 740;
	vro_cpyfm(h, 3, p, (char *)0, (char *)0);

#ifdef HOSTFB
	vdi_dump(argc > 1 ? argv[1] : "gemdemo.pbm");
	return 0;
#else
	/* follow the mouse until the right button goes down */
	v_show_c(h, 0);
	do
		vq_mouse(h, &b, &mx, &my);
	while ((b & 1) == 0);
	v_hide_c(h);
	v_clswk(h);
	return 0;
#endif
}

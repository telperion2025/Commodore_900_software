/*
 * vdisrv.c - the gem900 VDI server: one process owns the C900 hi-res
 * screen and the serial mouse, and executes GEM VDI calls sent to it.
 *
 * Why a server: Coherent gives a process 64 KB of code, too little for
 * GEM's AES, Desktop and VDI together, so the VDI runs on its own, like
 * an X server. Clients (the AES, applications) link libvdi.c, whose GEM
 * bindings ship each call down a pipe.
 *
 * Wire format (16-bit words, the GEM parameter block flattened):
 *   request: contrl[0..6], ptsin[2*contrl[1]], intin[contrl[3]]
 *   reply:   contrl[2], contrl[4], ptsout[2*contrl[2]], intout[contrl[4]]
 * A request with contrl[0] == VMOUSE (-1) comes from the mouse reader
 * child, which shares the request pipe (small writes to a pipe are
 * atomic), so one blocking read serves both: Coherent has no select().
 * Mouse messages get no reply.
 *
 * Usage (normally started by libvdi's v_opnwk):
 *   vdisrv REQ_READ_FD REPLY_WRITE_FD REQ_WRITE_FD [MOUSETTY]
 * (the request pipe's write end is passed so the mouse child can use it)
 *
 * Built with -DINPROC (host checks), vdi_dispatch() is called directly
 * by libvdi.c and no process or pipe is involved.
 */
#include "vdi.c"

#define VMOUSE	(-1)
#define MAXPTS	256
#define MAXINT	256

/* GEM VDI opcodes handled here */
#define OP_OPNWK	1
#define OP_CLSWK	2
#define OP_CLRWK	3
#define OP_PLINE	6
#define OP_GTEXT	8
#define OP_GDP		11	/* sub 1 = v_bar */
#define OP_STHEIGHT	12
#define OP_SLTYPE	15
#define OP_SLWIDTH	16
#define OP_SLCOLOR	17
#define OP_STCOLOR	22
#define OP_SFINTERIOR	23
#define OP_SFSTYLE	24
#define OP_SFCOLOR	25
#define OP_SWRMODE	32
#define OP_STALIGN	39
#define OP_SFPERIM	104
#define OP_SLUDSTY	113
#define OP_ROCPYFM	109
#define OP_RRECFL	114
#define OP_SHOWC	122
#define OP_HIDEC	123
#define OP_QMOUSE	124
#define OP_SCLIP	129

/* mouse state, fed by the reader child */
int m_x = V_W / 2, m_y = V_H / 2, m_b = 0;
int m_hide = 1;		/* GEM starts with the cursor hidden (count 1) */
int m_drawn = 0, m_dx, m_dy;
int t_valign = 0;	/* vst_alignment vertical: 0 baseline, 5 top */
int v_ltype = 1;	/* vsl_type */
int v_udsty = 0xAAAA;	/* vsl_udsty; alternate pixels until one is set */

static int arrow[16] = {
	0x8000, 0xC000, 0xE000, 0xF000, 0xF800, 0xFC00, 0xFE00, 0xFF00,
	0xFF80, 0xFC00, 0xEC00, 0xC600, 0x8600, 0x0300, 0x0300, 0x0000
};

/* XOR the arrow; drawing it twice removes it */
int xcursor(x, y)
int x, y;
{
	int r, col, sh;
	long bits;
	char *p;

	col = x >> 3;
	sh = x & 7;
	for (r = 0; r < 16 && y + r < V_H; r++) {
		bits = ((long)arrow[r] & 0xFFFFL) << (8 - sh);
		p = FBROW(y + r) + col;
		p[0] ^= (bits >> 16) & 0xFF;
		if (col + 1 < V_PITCH)
			p[1] ^= (bits >> 8) & 0xFF;
		if (col + 2 < V_PITCH)
			p[2] ^= bits & 0xFF;
	}
	return 0;
}

int cur_off()
{
	if (m_drawn) {
		xcursor(m_dx, m_dy);
		m_drawn = 0;
	}
	return 0;
}

int cur_on()
{
	if (!m_drawn && m_hide == 0) {
		m_dx = m_x; m_dy = m_y;
		xcursor(m_dx, m_dy);
		m_drawn = 1;
	}
	return 0;
}

/*
 * Execute one VDI call. contrl[2]/contrl[4] are set to the reply
 * counts. Returns 0, or 1 for v_clswk (the server should exit).
 */
int vdi_dispatch(contrl, ptsin, intin, ptsout, intout)
int *contrl, *ptsin, *intin, *ptsout, *intout;
{
	int i, n, ret, sm;
	char text[MAXINT + 1];

	contrl[2] = 0;
	contrl[4] = 0;
	ret = 0;
	if (contrl[0] == VMOUSE) {
		/* intin: dx, dy, buttons */
		m_x += intin[0];
		m_y += intin[1];
		if (m_x < 0) m_x = 0;
		if (m_x > V_W - 1) m_x = V_W - 1;
		if (m_y < 0) m_y = 0;
		if (m_y > V_H - 1) m_y = V_H - 1;
		m_b = intin[2];
		if (m_drawn && (m_x != m_dx || m_y != m_dy)) {
			cur_off();
			cur_on();
		}
		return 0;
	}
	/* never draw over the cursor: lift it for any drawing call */
	sm = m_drawn;
	if (contrl[0] != OP_QMOUSE && contrl[0] != OP_SHOWC)
		cur_off();
	switch (contrl[0]) {
	case OP_OPNWK:
		v_mode = MD_REPLACE;
		v_lcolor = 1; v_lstyle = 0xFFFF;
		v_fcolor = 1; v_finterior = FIS_HOLLOW; v_fperim = 1;
		v_tcolor = 1; t_valign = 0;
		d_clip(0, 0, 0, 0, 0);
		d_clrwk();
		m_hide = 1;
		sm = 0;
		for (i = 0; i < 57; i++)
			intout[i] = 0;
		intout[0] = V_W - 1;	/* max x */
		intout[1] = V_H - 1;	/* max y */
		intout[2] = 0;		/* exact pixel scaling */
		intout[3] = 372;	/* pixel width, microns (approx.) */
		intout[4] = 372;	/* pixel height, microns (approx.) */
		intout[5] = 1;		/* character heights */
		intout[6] = 7;		/* line types */
		intout[7] = 1;		/* line widths */
		intout[8] = 1;		/* marker types */
		intout[9] = 1;		/* marker sizes */
		intout[10] = 1;		/* fonts */
		intout[11] = 8;		/* patterns */
		intout[12] = 0;		/* hatch styles */
		intout[13] = 2;		/* colours */
		intout[35] = 0;		/* no colour */
		intout[39] = 2;		/* palette */
		contrl[4] = 45;
		for (i = 0; i < 12; i++)
			ptsout[i] = 0;
		ptsout[0] = 0; ptsout[1] = 16;	/* char width/height (cell) */
		ptsout[2] = 8; ptsout[3] = 16;
		ptsout[4] = 1; ptsout[5] = 0;	/* line widths */
		ptsout[6] = 1; ptsout[7] = 0;
		contrl[2] = 6;
		contrl[6] = 1;		/* workstation handle */
		break;
	case OP_CLSWK:
		ret = 1;
		break;
	case OP_CLRWK:
		d_clrwk();
		sm = 0;
		break;
	case OP_PLINE:
		d_pline(contrl[1], ptsin);
		break;
	case OP_GTEXT:
		n = contrl[3] > MAXINT ? MAXINT : contrl[3];
		for (i = 0; i < n; i++)
			text[i] = intin[i];
		text[n] = 0;
		d_gtext(ptsin[0], t_valign == 5 ? ptsin[1] : ptsin[1] - 12, text);
		break;
	case OP_GDP:
		if (contrl[5] == 1)
			d_bar(ptsin[0], ptsin[1], ptsin[2], ptsin[3]);
		break;
	case OP_STHEIGHT:
		ptsout[0] = 8; ptsout[1] = 13; ptsout[2] = 8; ptsout[3] = 16;
		/* [1] is top to baseline + 1: the AES adds it - 1 to a top y */
		contrl[2] = 2;
		break;
	case OP_SLTYPE:
		switch (intin[0]) {
		case 2: v_lstyle = 0xFFF0; break;	/* long dash */
		case 3: v_lstyle = 0xC0C0; break;	/* dot */
		case 4: v_lstyle = 0xFF18; break;	/* dash-dot */
		case 5: v_lstyle = 0xFF00; break;	/* dash */
		case 6: v_lstyle = 0xF198; break;	/* dash-dot-dot */
		case 7: v_lstyle = v_udsty; break;	/* user defined */
		default: v_lstyle = 0xFFFF; intin[0] = 1; break;
		}
		v_ltype = intin[0];
		intout[0] = intin[0];
		contrl[4] = 1;
		break;
	case OP_SLUDSTY:
		v_udsty = intin[0];
		if (v_ltype == 7)
			v_lstyle = v_udsty;
		break;
	case OP_SLWIDTH:
		ptsout[0] = 1; ptsout[1] = 0;
		contrl[2] = 1;
		break;
	case OP_SLCOLOR:
		v_lcolor = intin[0] ? 1 : 0;
		intout[0] = v_lcolor; contrl[4] = 1;
		break;
	case OP_STCOLOR:
		v_tcolor = intin[0] ? 1 : 0;
		intout[0] = v_tcolor; contrl[4] = 1;
		break;
	case OP_SFINTERIOR:
		v_finterior = intin[0] < 0 || intin[0] > 2 ? FIS_PATTERN : intin[0];
		intout[0] = v_finterior; contrl[4] = 1;
		break;
	case OP_SFSTYLE:
		d_fstyle(intin[0]);
		intout[0] = intin[0]; contrl[4] = 1;
		break;
	case OP_SFCOLOR:
		v_fcolor = intin[0] ? 1 : 0;
		intout[0] = v_fcolor; contrl[4] = 1;
		break;
	case OP_SWRMODE:
		v_mode = intin[0] < 1 || intin[0] > 4 ? MD_REPLACE : intin[0];
		intout[0] = v_mode; contrl[4] = 1;
		break;
	case OP_STALIGN:
		t_valign = intin[1] == 5 ? 5 : 0;
		intout[0] = 0; intout[1] = t_valign; contrl[4] = 2;
		break;
	case OP_SFPERIM:
		v_fperim = intin[0] ? 1 : 0;
		intout[0] = v_fperim; contrl[4] = 1;
		break;
	case OP_ROCPYFM:
		/* screen to screen only: the MFDBs cannot cross the pipe.
		   ptsin = source x1,y1,x2,y2, destination x1,y1,x2,y2 */
		d_cpyfm(ptsin[0], ptsin[1], ptsin[4], ptsin[5],
			ptsin[2] - ptsin[0] + 1, ptsin[3] - ptsin[1] + 1);
		break;
	case OP_RRECFL:
		d_recfl(ptsin[0], ptsin[1], ptsin[2], ptsin[3]);
		break;
	case OP_SHOWC:
		if (contrl[3] > 0 && intin[0] == 0)
			m_hide = 0;
		else if (m_hide > 0)
			m_hide--;
		sm = 1;
		break;
	case OP_HIDEC:
		m_hide++;
		sm = 0;
		break;
	case OP_QMOUSE:
		intout[0] = m_b;
		ptsout[0] = m_x;
		ptsout[1] = m_y;
		contrl[4] = 1;
		contrl[2] = 1;
		break;
	case OP_SCLIP:
		d_clip(intin[0], ptsin[0], ptsin[1], ptsin[2], ptsin[3]);
		break;
	default:
		break;		/* unknown calls are ignored, as GEM does */
	}
	if (sm && ret == 0)
		cur_on();
	return ret;
}

#ifndef INPROC

#include <sgtty.h>

int read();
int write();
int open();
int fork();
int kill();
void exit();
int atoi();

/* read exactly n bytes (pipes may split large writes) */
int readn(fd, p, n)
int fd, n;
char *p;
{
	int k, got;

	for (got = 0; got < n; got += k) {
		k = read(fd, p + got, n - got);
		if (k <= 0)
			return -1;
	}
	return 0;
}

int sx(c)
int c;
{
	c &= 0xFF;
	return (c & 0x80) ? c - 256 : c;
}

/*
 * The mouse reader: Mouse Systems 5-byte packets from the serial tty,
 * turned into VMOUSE requests on the server's own request pipe.
 */
int mousechild(tty, reqfd)
int tty, reqfd;
{
	char c, pk[5];
	int i, msg[10];
	struct sgttyb sg;

	gtty(tty, &sg);
	sg.sg_ispeed = sg.sg_ospeed = B1200;
	sg.sg_flags = RAW;
	stty(tty, &sg);
	for (i = 0; i < 10; i++)
		msg[i] = 0;
	msg[0] = VMOUSE;
	msg[3] = 3;
	for (;;) {
		if (read(tty, &c, 1) != 1)
			exit(1);
		if (((c & 0xFF) & 0xF8) != 0x80)
			continue;
		pk[0] = c;
		for (i = 1; i < 5; i++)
			if (read(tty, &pk[i], 1) != 1)
				exit(1);
		msg[7] = sx(pk[1]) + sx(pk[3]);
		msg[8] = -(sx(pk[2]) + sx(pk[4]));
		msg[9] = (~pk[0]) & 7;
		write(reqfd, (char *)msg, 10 * sizeof(int));
	}
}

int contrl[12], ptsin[2 * MAXPTS], intin[MAXINT];
int ptsout[2 * MAXPTS], intout[MAXINT];

int main(argc, argv)
int argc;
char *argv[];
{
	int reqfd, repfd, reqw, tty, done, n, kid;

	if (argc < 4)
		exit(2);
	reqfd = atoi(argv[1]);
	repfd = atoi(argv[2]);
	reqw = atoi(argv[3]);
	kid = 0;
	if (argc > 4) {
		tty = open(argv[4], 2);
		if (tty >= 0 && (kid = fork()) == 0)
			mousechild(tty, reqw);
	}
	for (done = 0; !done; ) {
		if (readn(reqfd, (char *)contrl, 7 * sizeof(int)) < 0)
			break;
		if (contrl[1] < 0 || contrl[1] > MAXPTS || contrl[3] < 0
		    || contrl[3] > MAXINT)
			break;		/* lost framing: give up */
		if (readn(reqfd, (char *)ptsin, 2 * contrl[1] * sizeof(int)) < 0)
			break;
		if (readn(reqfd, (char *)intin, contrl[3] * sizeof(int)) < 0)
			break;
		done = vdi_dispatch(contrl, ptsin, intin, ptsout, intout);
		if (contrl[0] == VMOUSE)
			continue;
		n = 2 * contrl[2] * sizeof(int);
		write(repfd, (char *)&contrl[2], sizeof(int));
		write(repfd, (char *)&contrl[4], sizeof(int));
		if (n)
			write(repfd, (char *)ptsout, n);
		if (contrl[4])
			write(repfd, (char *)intout, contrl[4] * sizeof(int));
	}
	if (kid > 0)
		kill(kid, 9);	/* the mouse reader would block on the tty forever */
	exit(0);
	return 0;
}
#endif

/*
 * libvdi.c - GEM VDI bindings for gem900 clients (the AES, applications).
 *
 * The usual GEM C binding names and arguments (v_opnwk, v_bar, v_gtext,
 * vsf_interior, vq_mouse, ...), each packing a GEM parameter block and
 * shipping it to the VDI server (vdisrv.c) down a pipe. v_opnwk starts
 * the server: pipe, fork, exec /bin/vdisrv.
 *
 * Built with -DINPROC the calls go straight to vdi_dispatch() in the
 * same process (host checks with -DHOSTFB; vdisrv.c is #included).
 */

#define VDISRV	"/bin/vdisrv"
#define VMOUSE_TTY "/dev/tty52"

int contrl[12];
int intin[256], ptsin[512], intout[256], ptsout[512];

#ifdef INPROC
#include "vdisrv.c"

int vdi()
{
	return vdi_dispatch(contrl, ptsin, intin, ptsout, intout);
}

int vdi_start()
{
	return 0;
}
#else

#ifdef __GNUC__
/* host dialect gate only: gcc's builtin execl clashes with an old-style
   declaration; Coherent has no unistd.h, so its cc takes the #else */
#include <unistd.h>
#include <stdlib.h>
#else
int pipe();
int fork();
int execl();
int read();
int write();
int close();
void exit();
#endif

int vreq = -1, vrep = -1;

int itoa10(n, s)
int n;
char *s;
{
	char t[8];
	int i, k;

	i = 0;
	do {
		t[i++] = '0' + n % 10;
		n /= 10;
	} while (n > 0);
	for (k = 0; k < i; k++)
		s[k] = t[i - 1 - k];
	s[i] = 0;
	return 0;
}

int vdi_start()
{
	int rq[2], rp[2];
	char a1[8], a2[8], a3[8];

	if (pipe(rq) < 0 || pipe(rp) < 0)
		return -1;
	if (fork() == 0) {
		close(rp[0]);
		itoa10(rq[0], a1);
		itoa10(rp[1], a2);
		itoa10(rq[1], a3);
		execl(VDISRV, "vdisrv", a1, a2, a3, VMOUSE_TTY, (char *)0);
		exit(127);
	}
	close(rq[0]);
	close(rp[1]);
	vreq = rq[1];
	vrep = rp[0];
	return 0;
}

int vreadn(p, n)
char *p;
int n;
{
	int k, got;

	for (got = 0; got < n; got += k) {
		k = read(vrep, p + got, n - got);
		if (k <= 0)
			return -1;
	}
	return 0;
}

int vbuf[7 + 512 + 256];

/*
 * One round trip: the request goes down in ONE write, so the mouse
 * reader's messages on the same pipe can never land in the middle of
 * it; then the reply counts and arrays come back.
 */
int vdi()
{
	int np, ni, i, k;

	k = 0;
	for (i = 0; i < 7; i++)
		vbuf[k++] = contrl[i];
	for (i = 0; i < 2 * contrl[1]; i++)
		vbuf[k++] = ptsin[i];
	for (i = 0; i < contrl[3]; i++)
		vbuf[k++] = intin[i];
	write(vreq, (char *)vbuf, k * sizeof(int));
	if (contrl[0] == 2)	/* v_clswk: the server exits, no reply */
		return 0;
	if (vreadn((char *)&np, sizeof(int)) < 0
	    || vreadn((char *)&ni, sizeof(int)) < 0)
		return -1;
	contrl[2] = np;
	contrl[4] = ni;
	if (np)
		vreadn((char *)ptsout, 2 * np * sizeof(int));
	if (ni)
		vreadn((char *)intout, ni * sizeof(int));
	return 0;
}
#endif

/* set up contrl for a call */
int vcall(op, npts, nint, sub, h)
int op, npts, nint, sub, h;
{
	contrl[0] = op;
	contrl[1] = npts;
	contrl[2] = 0;
	contrl[3] = nint;
	contrl[4] = 0;
	contrl[5] = sub;
	contrl[6] = h;
	return vdi();
}

int v_opnwk(work_in, handle, work_out)
int *work_in, *handle, *work_out;
{
	int i;

	if (vdi_start() < 0)
		return (*handle = 0);
	for (i = 0; i < 11; i++)
		intin[i] = work_in[i];
	vcall(1, 0, 11, 0, 0);
	for (i = 0; i < 45; i++)
		work_out[i] = intout[i];
	for (i = 0; i < 12; i++)
		work_out[45 + i] = ptsout[i];
	*handle = 1;
	return 1;
}

int v_clswk(h)
int h;
{
	return vcall(2, 0, 0, 0, h);
}

int v_clrwk(h)
int h;
{
	return vcall(3, 0, 0, 0, h);
}

int v_pline(h, n, pxy)
int h, n, *pxy;
{
	int i;

	for (i = 0; i < 2 * n; i++)
		ptsin[i] = pxy[i];
	return vcall(6, n, 0, 0, h);
}

int v_gtext(h, x, y, s)
int h, x, y;
char *s;
{
	int n;

	for (n = 0; s[n] && n < 256; n++)
		intin[n] = s[n] & 0xFF;
	ptsin[0] = x;
	ptsin[1] = y;
	return vcall(8, 1, n, 0, h);
}

int v_bar(h, pxy)
int h, *pxy;
{
	int i;

	for (i = 0; i < 4; i++)
		ptsin[i] = pxy[i];
	return vcall(11, 2, 0, 1, h);
}

int vr_recfl(h, pxy)
int h, *pxy;
{
	int i;

	for (i = 0; i < 4; i++)
		ptsin[i] = pxy[i];
	return vcall(114, 2, 0, 0, h);
}

int vset1(op, h, v)
int op, h, v;
{
	intin[0] = v;
	vcall(op, 0, 1, 0, h);
	return intout[0];
}

int vsl_type(h, v) int h, v; { return vset1(15, h, v); }
int vsl_color(h, v) int h, v; { return vset1(17, h, v); }
int vst_color(h, v) int h, v; { return vset1(22, h, v); }
int vsf_interior(h, v) int h, v; { return vset1(23, h, v); }
int vsf_style(h, v) int h, v; { return vset1(24, h, v); }
int vsf_color(h, v) int h, v; { return vset1(25, h, v); }
int vswr_mode(h, v) int h, v; { return vset1(32, h, v); }
int vsf_perimeter(h, v) int h, v; { return vset1(104, h, v); }

int vst_alignment(h, hor, ver, hout, vout)
int h, hor, ver, *hout, *vout;
{
	intin[0] = hor;
	intin[1] = ver;
	vcall(39, 0, 2, 0, h);
	*hout = intout[0];
	*vout = intout[1];
	return 0;
}

int vs_clip(h, on, pxy)
int h, on, *pxy;
{
	int i;

	intin[0] = on;
	for (i = 0; i < 4; i++)
		ptsin[i] = on ? pxy[i] : 0;
	return vcall(129, 2, 1, 0, h);
}

/* screen to screen only (both MFDBs must describe the screen) */
int vro_cpyfm(h, mode, pxy, src, dst)
int h, mode, *pxy;
char *src, *dst;
{
	int i;

	intin[0] = mode;
	for (i = 0; i < 8; i++)
		ptsin[i] = pxy[i];
	return vcall(109, 4, 1, 0, h);
}

int v_show_c(h, reset)
int h, reset;
{
	intin[0] = reset;
	return vcall(122, 0, 1, 0, h);
}

int v_hide_c(h)
int h;
{
	return vcall(123, 0, 0, 0, h);
}

int vq_mouse(h, status, x, y)
int h, *status, *x, *y;
{
	vcall(124, 0, 0, 0, h);
	*status = intout[0];
	*x = ptsout[0];
	*y = ptsout[1];
	return 0;
}

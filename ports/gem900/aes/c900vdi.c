/*
 * c900vdi.c - the VDI inside the AES process on the C900.
 *
 * The AES draws through gsx2() with the GEM arrays (c900gsx.c), which
 * lands in c9_vdi() here. The drawing primitives are the ones the VDI
 * server uses (vdisrv.c and vdi.c, included with INPROC so no process
 * or pipe is involved); this file adds what only an in-process VDI can
 * do, because it shares memory with the AES:
 *   - raster copies to and from memory forms (vro_cpyfm, vrt_cpyfm,
 *     vrn_trnfm), which the AES uses to save the screen under menus;
 *   - the button, motion and timer vectors (vex_butv, vex_motv,
 *     vex_timv), called from c9_poll();
 *   - the mouse form (vsc_form), keyboard input (vsm_string) and the
 *     shift state (vq_key_s);
 *   - a virtual workstation (v_opnvwk) for the Desktop, linked into the
 *     same process: each handle keeps its own drawing attributes, and
 *     they are swapped in when a call names a different handle.
 * c9_poll() reads the Genius-style serial mouse and the console without
 * blocking: Coherent's TIOCQUERY says how many characters are waiting.
 * Time comes from ftime(); one tick is C9_TICKMS milliseconds.
 *
 * Memory forms hold GEM's own sense (1 = black); the C900 screen stores
 * black as 0, so a copy between the two inverts.
 *
 * K&R C for Coherent cc. Part of the GEM port to the C900. GPL-2.0.
 */

#define INPROC 1
#include "vdisrv.c"
#include <sgtty.h>
#include <timeb.h>

int open(), read(), close(), ioctl();

#define C9_TICKMS	50		/* 20 ticks a second */
#define C9_MOUSE	"/dev/tty52"
#define NKEYS		32

/* MFDB words: addr (2 words), w, h, wdwidth, stand, nplanes */
#define FD_W		2
#define FD_H		3
#define FD_WDW		4
#define FD_STAND	5

int *v_fd1 = 0, *v_fd2 = 0;	/* source and destination MFDBs */
int (*v_butv)() = 0, (*v_motv)() = 0, (*v_timv)() = 0;

int c9_mfd = -1;		/* mouse tty */
int c9_kfd = -1;		/* keyboard (the console, fd 0) */
struct sgttyb c9_ksave;
char c9_pk[5];
int c9_npk = 0;
int c9_keys[NKEYS];
int c9_kh = 0, c9_kt = 0;
long c9_last = 0;		/* ms of the last tick delivered */
int c9_ticks = 0;		/* ticks owed to the timer vector */

/* ------------------------------------------------------- workstations */

#define C9_NWK		3	/* handle 1: the AES's; 2: the Desktop's */

struct c9wk {
	int mode, lcolor, lstyle, fcolor, finterior, fperim, tcolor;
	int cx1, cy1, cx2, cy2, valign, ltype, udsty;
	int fpat[16];
};

struct c9wk c9_wk[C9_NWK];
int c9_cur = 1;			/* whose attributes are in the VDI now */
int c9_wout[45], c9_pout[12];	/* v_opnwk's reply, for v_opnvwk */
char c9_fname[] = "System";	/* vqt_name */

int c9_wksave(w)
struct c9wk *w;
{
	int i;

	w->mode = v_mode; w->lcolor = v_lcolor; w->lstyle = v_lstyle;
	w->fcolor = v_fcolor; w->finterior = v_finterior;
	w->fperim = v_fperim; w->tcolor = v_tcolor;
	w->cx1 = v_cx1; w->cy1 = v_cy1; w->cx2 = v_cx2; w->cy2 = v_cy2;
	w->valign = t_valign; w->ltype = v_ltype; w->udsty = v_udsty;
	for (i = 0; i < 16; i++)
		w->fpat[i] = v_fpat[i];
	return 0;
}

int c9_wkload(w)
struct c9wk *w;
{
	int i;

	v_mode = w->mode; v_lcolor = w->lcolor; v_lstyle = w->lstyle;
	v_fcolor = w->fcolor; v_finterior = w->finterior;
	v_fperim = w->fperim; v_tcolor = w->tcolor;
	v_cx1 = w->cx1; v_cy1 = w->cy1; v_cx2 = w->cx2; v_cy2 = w->cy2;
	t_valign = w->valign; v_ltype = w->ltype; v_udsty = w->udsty;
	for (i = 0; i < 16; i++)
		v_fpat[i] = w->fpat[i];
	return 0;
}

/* make handle h's attributes the VDI's */
int c9_wksel(h)
int h;
{
	if (h < 1 || h >= C9_NWK || h == c9_cur)
		return 0;
	c9_wksave(&c9_wk[c9_cur]);
	c9_wkload(&c9_wk[h]);
	c9_cur = h;
	return 0;
}

/* v_opnvwk: a second set of attributes, with v_opnwk's defaults */
int c9_opnvwk(contrl, ptsout, intout)
int *contrl, *ptsout, *intout;
{
	int i;

	c9_wksave(&c9_wk[c9_cur]);
	c9_cur = 2;
	v_mode = MD_REPLACE;
	v_lcolor = 1; v_lstyle = 0xFFFF;
	v_fcolor = 1; v_finterior = FIS_HOLLOW; v_fperim = 1;
	v_tcolor = 1; t_valign = 0;
	v_ltype = 1; v_udsty = 0xAAAA;
	d_clip(0, 0, 0, 0, 0);
	for (i = 0; i < 45; i++)
		intout[i] = c9_wout[i];
	for (i = 0; i < 12; i++)
		ptsout[i] = c9_pout[i];
	contrl[6] = 2;
	contrl[2] = 6;
	contrl[4] = 45;
	return 0;
}

typedef union {
	char *p;
	int w[2];
	int (*f)();
} C9PTR;

/* ------------------------------------------------------------ forms */

char *c9_fdaddr(fd)
int *fd;
{
	C9PTR u;

	u.w[0] = fd[0];
	u.w[1] = fd[1];
	return u.p;
}

/* 1 if fd is the screen: no MFDB, or its address is 0 */
int c9_isscr(fd)
int *fd;
{
	return fd == 0 || (fd[0] == 0 && fd[1] == 0);
}

/* ink (1 = black) at x,y of a form */
int c9_get(fd, x, y)
int *fd, x, y;
{
	char *p;

	if (c9_isscr(fd)) {
		/* raster copies to the screen keep to the clip rectangle,
		 * as GEM's VDI does: the AES draws icons with them and
		 * leaves the clipping to the VDI */
		if (x < v_cx1 || y < v_cy1 || x > v_cx2 || y > v_cy2)
			return 0;
		p = FBROW(y) + (x >> 3);
		return (*p & (0x80 >> (x & 7))) ? 0 : 1;
	}
	if (x < 0 || y < 0 || x >= fd[FD_WDW] * 16 || y >= fd[FD_H])
		return 0;
	p = c9_fdaddr(fd) + (long)y * (fd[FD_WDW] * 2) + (x >> 3);
	return (*p & (0x80 >> (x & 7))) ? 1 : 0;
}

int c9_put(fd, x, y, ink)
int *fd, x, y, ink;
{
	char *p;
	int m;

	m = 0x80 >> (x & 7);
	if (c9_isscr(fd)) {
		/* raster copies to the screen keep to the clip rectangle,
		 * as GEM's VDI does: the AES draws icons with them and
		 * leaves the clipping to the VDI */
		if (x < v_cx1 || y < v_cy1 || x > v_cx2 || y > v_cy2)
			return 0;
		p = FBROW(y) + (x >> 3);
		ink = !ink;
	} else {
		if (x < 0 || y < 0 || x >= fd[FD_WDW] * 16 || y >= fd[FD_H])
			return 0;
		p = c9_fdaddr(fd) + (long)y * (fd[FD_WDW] * 2) + (x >> 3);
	}
	if (ink)
		*p |= m;
	else
		*p &= ~m;
	return 0;
}

/* address of byte column bx of row y, and whether it is the screen */
char *c9_row(fd, bx, y)
int *fd, bx, y;
{
	if (c9_isscr(fd))
		return FBROW(y) + bx;
	return c9_fdaddr(fd) + (long)y * (fd[FD_WDW] * 2) + bx;
}

/*
 * vro_cpyfm: pts = source x1,y1,x2,y2 then destination x1,y1.
 * Logic op: the new pixel is bit ((S ? 0 : 2) + (D ? 0 : 1)) of mode.
 */
int c9_cpyfm(mode, pts, src, dst)
int mode, *pts, *src, *dst;
{
	int sx, sy, dx, dy, w, h, x, y, s, d, inv;
	char *ps, *pd;

	sx = pts[0]; sy = pts[1];
	w = pts[2] - pts[0] + 1;
	h = pts[3] - pts[1] + 1;
	dx = pts[4]; dy = pts[5];
	if (w <= 0 || h <= 0)
		return 0;
	if (c9_isscr(src) && c9_isscr(dst)) {
		if (mode == 3)
			return d_cpyfm(sx, sy, dx, dy, w, h);
	}
	/* fast path: replace, all byte-aligned */
	if (mode == 3 && ((sx | dx | w) & 7) == 0) {
		inv = c9_isscr(src) != c9_isscr(dst);
		w >>= 3;
		for (y = 0; y < h; y++) {
			if (c9_isscr(src) && (sy + y < 0 || sy + y >= V_H))
				continue;
			if (c9_isscr(dst) && (dy + y < 0 || dy + y >= V_H))
				continue;
			ps = c9_row(src, sx >> 3, sy + y);
			pd = c9_row(dst, dx >> 3, dy + y);
			if (inv)
				for (x = 0; x < w; x++)
					pd[x] = ~ps[x];
			else
				for (x = 0; x < w; x++)
					pd[x] = ps[x];
		}
		return 0;
	}
	for (y = 0; y < h; y++)
		for (x = 0; x < w; x++) {
			s = c9_get(src, sx + x, sy + y);
			d = c9_get(dst, dx + x, dy + y);
			c9_put(dst, dx + x, dy + y,
				(mode >> ((s ? 0 : 2) + (d ? 0 : 1))) & 1);
		}
	return 0;
}

/* vrt_cpyfm: a one-plane source drawn in colours fg/bg */
int c9_rtcpyfm(mode, pts, src, dst, fg, bg)
int mode, *pts, *src, *dst, fg, bg;
{
	int sx, sy, dx, dy, w, h, x, y, s;

	sx = pts[0]; sy = pts[1];
	w = pts[2] - pts[0] + 1;
	h = pts[3] - pts[1] + 1;
	dx = pts[4]; dy = pts[5];
	fg = fg ? 1 : 0;
	bg = bg ? 1 : 0;
	for (y = 0; y < h; y++)
		for (x = 0; x < w; x++) {
			s = c9_get(src, sx + x, sy + y);
			switch (mode) {
			case 1:		/* replace */
				c9_put(dst, dx + x, dy + y, s ? fg : bg);
				break;
			case 2:		/* transparent */
				if (s)
					c9_put(dst, dx + x, dy + y, fg);
				break;
			case 3:		/* xor */
				if (s)
					c9_put(dst, dx + x, dy + y,
					    !c9_get(dst, dx + x, dy + y));
				break;
			case 4:		/* reverse transparent */
				if (!s)
					c9_put(dst, dx + x, dy + y, fg);
				break;
			}
		}
	return 0;
}

/* vrn_trnfm: standard and device form are the same for one plane */
int c9_trnfm(src, dst)
int *src, *dst;
{
	int *ps, *pd;
	long n;

	ps = (int *)c9_fdaddr(src);
	pd = (int *)c9_fdaddr(dst);
	n = (long)src[FD_WDW] * src[FD_H];
	if (ps != pd)
		while (n-- > 0)
			*pd++ = *ps++;
	dst[FD_STAND] = !src[FD_STAND];
	return 0;
}

/* ------------------------------------------------------------ input */

int c9_sx(c)
int c;
{
	c &= 0xFF;
	return (c & 0x80) ? c - 256 : c;
}

int c9_key(k)
int k;
{
	int n;

	n = (c9_kt + 1) % NKEYS;
	if (n != c9_kh) {
		c9_keys[c9_kt] = k;
		c9_kt = n;
	}
	return 0;
}

long c9_now()
{
	struct timeb t;

	ftime(&t);
	return t.time * 1000L + t.millitm;
}

/* one mouse movement or button change: cursor, then the AES vectors */
int c9_mouse(dx, dy, b)
int dx, dy, b;
{
	int c[12], i[4], ob;

	ob = m_b;
	c[0] = VMOUSE;
	c[1] = 0;
	c[3] = 3;
	i[0] = dx;
	i[1] = dy;
	i[2] = b;
	vdi_dispatch(c, i, i, i, i);
	if ((dx || dy) && v_motv)
		(*v_motv)(m_x, m_y);
	if (b != ob && v_butv)
		(*v_butv)(b);
	return 0;
}

/* Mouse Systems buttons: header bits clear when down (L 4, M 2, R 1);
   GEM wants left = 1, right = 2 */
int c9_gembut(h)
int h;
{
	int b;

	h = ~h & 7;
	b = 0;
	if (h & 4)
		b |= 1;
	if (h & 1)
		b |= 2;
	return b;
}

int c9_poll()
{
	int n;
	char c;
	long now;

	if (c9_mfd >= 0) {
		n = 0;
		ioctl(c9_mfd, TIOCQUERY, &n);
		while (n-- > 0 && read(c9_mfd, &c, 1) == 1) {
			/* a header starts a packet; the movement bytes can
			   look like one (-128..-121), so only when one is due */
			if (c9_npk == 0 && ((c & 0xFF) & 0xF8) != 0x80)
				continue;
			c9_pk[c9_npk++] = c;
			if (c9_npk == 5) {
				c9_npk = 0;
				c9_mouse(c9_sx(c9_pk[1]) + c9_sx(c9_pk[3]),
				    -(c9_sx(c9_pk[2]) + c9_sx(c9_pk[4])),
				    c9_gembut(c9_pk[0]));
			}
		}
	}
	if (c9_kfd >= 0) {
		n = 0;
		ioctl(c9_kfd, TIOCQUERY, &n);
		while (n-- > 0 && read(c9_kfd, &c, 1) == 1)
			c9_key(c & 0xFF);
	}
	now = c9_now();
	if (c9_last == 0)
		c9_last = now;
	while (now - c9_last >= C9_TICKMS) {
		c9_last += C9_TICKMS;
		c9_ticks++;
	}
	if (v_timv)
		while (c9_ticks > 0) {
			c9_ticks--;
			(*v_timv)();
		}
	else
		c9_ticks = 0;
	return 0;
}

int c9_inopen()
{
	struct sgttyb sg;

	c9_mfd = open(C9_MOUSE, 2);
	if (c9_mfd >= 0) {
		gtty(c9_mfd, &sg);
		sg.sg_ispeed = sg.sg_ospeed = B1200;
		sg.sg_flags = RAW;
		stty(c9_mfd, &sg);
	}
	c9_kfd = 0;
	gtty(c9_kfd, &c9_ksave);
	gtty(c9_kfd, &sg);
	sg.sg_flags = RAW;
	stty(c9_kfd, &sg);
	c9_last = 0;
	return 0;
}

int c9_inclose()
{
	if (c9_kfd >= 0)
		stty(c9_kfd, &c9_ksave);
	c9_kfd = -1;
	if (c9_mfd >= 0)
		close(c9_mfd);
	c9_mfd = -1;
	return 0;
}

/* -------------------------------------------------------- dispatch */

/* swap a vector: the new one comes in contrl[7..8], the old one goes
   back in contrl[9..10] */
int c9_vec(contrl, pv)
int *contrl;
int (**pv)();
{
	C9PTR u;

	u.f = *pv;
	contrl[9] = u.w[0];
	contrl[10] = u.w[1];
	u.w[0] = contrl[7];
	u.w[1] = contrl[8];
	*pv = u.f;
	return 0;
}

#ifdef C9DBG
/* C9DBG: a trace of VDI calls, on while c9_trn >= 0 */
int c9_trn = -1;
int c9_tr[64][7];
#endif

/* the last eight VDI calls, for the fault report (c900main.c) */
int c9_vring[8][3];
int c9_vnext = 0;

/* [C900] the drag trace: the last 64 calls with the mode and clip they
 * ran with, written out by c9_vdump() when the Desktop drops a drag */
int c9_dring[64][9];
int c9_dnext = 0;
char c9_dbuf[64];

int c9_dhex(v, at)
int v, at;
{
	int i, d;

	for (i = 12; i >= 0; i -= 4) {
		d = (v >> i) & 0x0F;
		c9_dbuf[at++] = d < 10 ? d + '0' : d - 10 + 'A';
	}
	c9_dbuf[at++] = ' ';
	return at;
}

int c9_vdump()
{
	int i, j, k, n;

	write(2, "\nVDI drag trace\n", 17);
	for (i = 0; i < 64; i++) {
		k = (c9_dnext + i) & 63;
		n = 0;
		for (j = 0; j < 9; j++)
			n = c9_dhex(c9_dring[k][j], n);
		c9_dbuf[n++] = '\n';
		write(2, c9_dbuf, n);
	}
	return 0;
}

int c9_vdi(contrl, ptsin, intin, ptsout, intout)
int *contrl, *ptsin, *intin, *ptsout, *intout;
{
	int i, sm, *s, *d;

	c9_vring[c9_vnext][0] = contrl[0] | (contrl[6] << 12);
	c9_vring[c9_vnext][1] = ptsin[0];
	c9_vring[c9_vnext][2] = ptsin[1];
	c9_vnext = (c9_vnext + 1) & 7;

#ifdef C9DBG
	if (c9_trn >= 0 && c9_trn < 64) {
		c9_tr[c9_trn][0] = contrl[0] | (contrl[6] << 12);
		c9_tr[c9_trn][1] = contrl[0] == 8 ? contrl[3] : intin[0];
		c9_tr[c9_trn][2] = ptsin[0];
		c9_tr[c9_trn][3] = ptsin[1];
		c9_tr[c9_trn][4] = ptsin[2];
		c9_tr[c9_trn][5] = ptsin[3];
		c9_tr[c9_trn][6] = contrl[0] == 109 ? ptsin[5] : contrl[1];
		c9_trn++;
	}
#endif

	if (contrl[0] != 1 && contrl[0] != 100)
		c9_wksel(contrl[6]);
	c9_dring[c9_dnext][0] = contrl[0] | (contrl[6] << 12);
	c9_dring[c9_dnext][1] = ptsin[0];
	c9_dring[c9_dnext][2] = ptsin[1];
	c9_dring[c9_dnext][3] = intin[0];
	c9_dring[c9_dnext][4] = v_mode | (c9_cur << 8) | (m_hide << 12);
	c9_dring[c9_dnext][5] = v_cx1;
	c9_dring[c9_dnext][6] = v_cy1;
	c9_dring[c9_dnext][7] = v_cx2;
	c9_dring[c9_dnext][8] = v_cy2;
	c9_dnext = (c9_dnext + 1) & 63;
	switch (contrl[0]) {
	case 1:			/* v_opnwk: open the input too */
		vdi_dispatch(contrl, ptsin, intin, ptsout, intout);
		for (i = 0; i < 45; i++)
			c9_wout[i] = intout[i];
		for (i = 0; i < 12; i++)
			c9_pout[i] = ptsout[i];
		c9_cur = 1;
		c9_inopen();
		return 0;
	case 100:		/* v_opnvwk */
		return c9_opnvwk(contrl, ptsout, intout);
	case 101:		/* v_clsvwk */
		contrl[2] = contrl[4] = 0;
		return 0;
	case 38:		/* vqt_attributes */
		intout[0] = 1;		/* font */
		intout[1] = v_tcolor;
		intout[2] = 0;		/* angle */
		intout[3] = 0;		/* horizontal alignment */
		intout[4] = t_valign;
		intout[5] = v_mode;
		ptsout[0] = 8; ptsout[1] = 13;	/* character w, h */
		ptsout[2] = 8; ptsout[3] = 16;	/* cell w, h */
		contrl[2] = 2;
		contrl[4] = 6;
		return 0;
	case 130:		/* vqt_name: the one system font */
		for (i = 0; i < 33; i++)
			intout[i] = 0;
		intout[0] = 1;
		for (i = 0; c9_fname[i]; i++)
			intout[1 + i] = c9_fname[i];
		contrl[2] = 0;
		contrl[4] = 33;
		return 0;
	case 2:			/* v_clswk */
		c9_inclose();
		cur_off();
		d_clrwk();		/* leave a clean screen for the shell */
		break;
	case 5:			/* escapes: enter/exit graphics mode */
		contrl[2] = contrl[4] = 0;
		return 0;
	case 31:		/* vsm_string: one key, if any */
		c9_poll();
		contrl[2] = 0;
		contrl[4] = 0;
		if (c9_kh != c9_kt) {
			intout[0] = c9_keys[c9_kh];
			c9_kh = (c9_kh + 1) % NKEYS;
			contrl[4] = 1;
		}
		return 0;
	case 33:		/* vsin_mode */
		intout[0] = intin[1];
		contrl[2] = 0;
		contrl[4] = 1;
		return 0;
	case 102:		/* vq_extnd */
		vdi_dispatch(contrl, ptsin, intin, ptsout, intout);
		for (i = 0; i < 45; i++)
			intout[i] = 0;
		intout[0] = 4;		/* screen type: shared alpha/graphics */
		intout[4] = 1;		/* planes */
		intout[5] = 0;		/* no lookup table */
		contrl[4] = 45;
		return 0;
	case 109:		/* vro_cpyfm */
	case 110:		/* vrn_trnfm */
	case 121:		/* vrt_cpyfm */
		contrl[2] = contrl[4] = 0;
		s = (int *)c9_fdaddr(&contrl[7]);
		d = (int *)c9_fdaddr(&contrl[9]);
		sm = m_drawn;
		cur_off();
		if (contrl[0] == 109)
			c9_cpyfm(intin[0], ptsin, s, d);
		else if (contrl[0] == 121)
			c9_rtcpyfm(intin[0], ptsin, s, d, intin[1], intin[2]);
		else
			c9_trnfm(s, d);
		if (sm)
			cur_on();
		return 0;
	case 111:		/* vsc_form: the XOR cursor becomes the form's data */
		cur_off();
		for (i = 0; i < 16; i++)
			arrow[i] = intin[21 + i];
		cur_on();
		contrl[2] = contrl[4] = 0;
		return 0;
	case 118:		/* vex_timv */
		c9_vec(contrl, &v_timv);
		intout[0] = C9_TICKMS;
		contrl[2] = 0;
		contrl[4] = 1;
		return 0;
	case 124:		/* vq_mouse */
		c9_poll();
		break;
	case 125:		/* vex_butv */
		c9_vec(contrl, &v_butv);
		contrl[2] = contrl[4] = 0;
		return 0;
	case 126:		/* vex_motv */
		c9_vec(contrl, &v_motv);
		contrl[2] = contrl[4] = 0;
		return 0;
	case 127:		/* vex_curv: the VDI draws the cursor itself */
		contrl[9] = contrl[7];
		contrl[10] = contrl[8];
		contrl[2] = contrl[4] = 0;
		return 0;
	case 128:		/* vq_key_s */
		intout[0] = 0;
		contrl[2] = 0;
		contrl[4] = 1;
		return 0;
	}
	return vdi_dispatch(contrl, ptsin, intin, ptsout, intout);
}

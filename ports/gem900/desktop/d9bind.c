/*
 * d9bind.c - [C900] the Desktop's AES and VDI bindings.
 *
 * On the PC the Desktop is linked with the Pacific C GEM library, which
 * fills the GEM parameter arrays and does int 0EFh. Here the Desktop is
 * linked into the AES process, so an AES call is super() with the
 * parameter block, as from c9demo.c, and a VDI call is c9_vdi() with
 * the five arrays, as the AES's own gsx2() does. The Desktop's VDI
 * workstation is handle 2 (v_opnvwk); c9_vdi keeps its attributes apart
 * from the AES's.
 *
 * Only the calls the Desktop makes are here (see the list in
 * PORTING.md); each one fills the arrays as the GEM/3 bindings do.
 *
 * Part of the GEM Desktop port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#include "ppddesk.h"

EXTERN VOID	super();
EXTERN WORD	c9_vdi();

/* ------------------------------------------------------------ AES */

GLOBAL WORD	global[G_SIZE];		/* dk_global: the Desktop's own */

MLOCAL WORD	a_control[5];
MLOCAL WORD	a_intin[16];
MLOCAL WORD	a_intout[7];
MLOCAL LPVOID	a_addrin[3];
MLOCAL LPVOID	a_addrout[1];
MLOCAL LPVOID	a_pb[6];

	MLOCAL WORD
aescall(op, nin, nout, nain, naout)
	WORD		op, nin, nout, nain, naout;
{
	a_control[0] = op;
	a_control[1] = nin;
	a_control[2] = nout;
	a_control[3] = nain;
	a_control[4] = naout;
	a_pb[0] = (LPVOID)a_control;
	a_pb[1] = (LPVOID)global;
	a_pb[2] = (LPVOID)a_intin;
	a_pb[3] = (LPVOID)a_intout;
	a_pb[4] = (LPVOID)a_addrin;
	a_pb[5] = (LPVOID)a_addrout;
	super(a_pb);
	return(a_intout[0]);
}

/* the AES reads a long from addr_in: pass it as a pointer's bits */
	MLOCAL LPVOID
lptr(l)
	LONG		l;
{
	return( (LPVOID)ltop(l) );
}

	WORD
appl_init(lpx)
	LPXBUF		lpx;
{
	a_addrin[0] = (LPVOID)lpx;
	return( aescall(10, 0, 1, 1, 0) );
}

	WORD
appl_exit()
{
	return( aescall(19, 0, 1, 0, 0) );
}

	WORD
appl_bvset(bvdisk, bvhard)
	UWORD		bvdisk, bvhard;
{
	a_intin[0] = bvdisk;
	a_intin[1] = bvhard;
	return( aescall(16, 2, 1, 0, 0) );
}

	WORD
appl_xbvset(bvdisk, bvhard)
	ULONG		bvdisk, bvhard;
{
	a_intin[0] = 1;			/* set */
	a_addrin[0] = lptr(bvdisk);
	a_addrin[1] = lptr(bvhard);
	return( aescall(18, 1, 5, 2, 0) );
}

	WORD
evnt_button(clicks, mask, state, pmx, pmy, pmb, pks)
	WORD		clicks;
	UWORD		mask, state;
	WORD		*pmx, *pmy, *pmb, *pks;
{
	a_intin[0] = clicks;
	a_intin[1] = mask;
	a_intin[2] = state;
	aescall(21, 3, 5, 0, 0);
	*pmx = a_intout[1];
	*pmy = a_intout[2];
	*pmb = a_intout[3];
	*pks = a_intout[4];
	return(a_intout[0]);
}

	WORD
evnt_timer(locnt, hicnt)
	UWORD		locnt, hicnt;
{
	a_intin[0] = locnt;
	a_intin[1] = hicnt;
	return( aescall(24, 2, 1, 0, 0) );
}

	WORD
evnt_multi(flags, bclk, bmsk, bst, m1flags, m1x, m1y, m1w, m1h,
	   m2flags, m2x, m2y, m2w, m2h, mepbuff, tlc, thc,
	   pmx, pmy, pmb, pks, pkr, pbr)
	UWORD		flags, bclk, bmsk, bst;
	UWORD		m1flags, m1x, m1y, m1w, m1h;
	UWORD		m2flags, m2x, m2y, m2w, m2h;
	LPVOID		mepbuff;
	UWORD		tlc, thc;
	UWORD		*pmx, *pmy, *pmb, *pks, *pkr, *pbr;
{
	a_intin[0] = flags;
	a_intin[1] = bclk;
	a_intin[2] = bmsk;
	a_intin[3] = bst;
	a_intin[4] = m1flags;
	a_intin[5] = m1x;
	a_intin[6] = m1y;
	a_intin[7] = m1w;
	a_intin[8] = m1h;
	a_intin[9] = m2flags;
	a_intin[10] = m2x;
	a_intin[11] = m2y;
	a_intin[12] = m2w;
	a_intin[13] = m2h;
	a_intin[14] = tlc;
	a_intin[15] = thc;
	a_addrin[0] = mepbuff;
	aescall(25, 16, 7, 1, 0);
	*pmx = a_intout[1];
	*pmy = a_intout[2];
	*pmb = a_intout[3];
	*pks = a_intout[4];
	*pkr = a_intout[5];
	*pbr = a_intout[6];
	return(a_intout[0]);
}

	WORD
evnt_dclick(rate, setit)
	WORD		rate, setit;
{
	a_intin[0] = rate;
	a_intin[1] = setit;
	return( aescall(26, 2, 1, 0, 0) );
}

	WORD
menu_bar(tree, showit)
	LPTREE		tree;
	WORD		showit;
{
	a_intin[0] = showit;
	a_addrin[0] = (LPVOID)tree;
	return( aescall(30, 1, 1, 1, 0) );
}

	MLOCAL WORD
menu2(op, tree, item, flag)
	WORD		op;
	LPTREE		tree;
	WORD		item, flag;
{
	a_intin[0] = item;
	a_intin[1] = flag;
	a_addrin[0] = (LPVOID)tree;
	return( aescall(op, 2, 1, 1, 0) );
}

	WORD
menu_icheck(tree, itemnum, checkit)
	LPTREE		tree;
	WORD		itemnum, checkit;
{
	return( menu2(31, tree, itemnum, checkit) );
}

	WORD
menu_ienable(tree, itemnum, enableit)
	LPTREE		tree;
	WORD		itemnum, enableit;
{
	return( menu2(32, tree, itemnum, enableit) );
}

	WORD
menu_tnormal(tree, titlenum, normalit)
	LPTREE		tree;
	WORD		titlenum, normalit;
{
	return( menu2(33, tree, titlenum, normalit) );
}

	WORD
menu_text(tree, inum, ptext)
	LPTREE		tree;
	WORD		inum;
	LPBYTE		ptext;
{
	a_intin[0] = inum;
	a_addrin[0] = (LPVOID)tree;
	a_addrin[1] = (LPVOID)ptext;
	return( aescall(34, 1, 1, 2, 0) );
}

	WORD
menu_click(click, setit)
	WORD		click, setit;
{
	a_intin[0] = click;
	a_intin[1] = setit;
	return( aescall(37, 2, 1, 0, 0) );
}

	WORD
objc_add(tree, parent, child)
	LPTREE		tree;
	WORD		parent, child;
{
	a_intin[0] = parent;
	a_intin[1] = child;
	a_addrin[0] = (LPVOID)tree;
	return( aescall(40, 2, 1, 1, 0) );
}

	WORD
objc_draw(tree, drawob, depth, xc, yc, wc, hc)
	LPTREE		tree;
	WORD		drawob, depth, xc, yc, wc, hc;
{
	a_intin[0] = drawob;
	a_intin[1] = depth;
	a_intin[2] = xc;
	a_intin[3] = yc;
	a_intin[4] = wc;
	a_intin[5] = hc;
	a_addrin[0] = (LPVOID)tree;
	return( aescall(42, 6, 1, 1, 0) );
}

	WORD
objc_find(tree, startob, depth, mx, my)
	LPTREE		tree;
	WORD		startob, depth, mx, my;
{
	a_intin[0] = startob;
	a_intin[1] = depth;
	a_intin[2] = mx;
	a_intin[3] = my;
	a_addrin[0] = (LPVOID)tree;
	return( aescall(43, 4, 1, 1, 0) );
}

	WORD
objc_offset(tree, obj, poffx, poffy)
	LPTREE		tree;
	WORD		obj;
	WORD		*poffx, *poffy;
{
	a_intin[0] = obj;
	a_addrin[0] = (LPVOID)tree;
	aescall(44, 1, 3, 1, 0);
	*poffx = a_intout[1];
	*poffy = a_intout[2];
	return(a_intout[0]);
}

	WORD
objc_order(tree, mov_obj, newpos)
	LPTREE		tree;
	WORD		mov_obj, newpos;
{
	a_intin[0] = mov_obj;
	a_intin[1] = newpos;
	a_addrin[0] = (LPVOID)tree;
	return( aescall(45, 2, 1, 1, 0) );
}

	WORD
objc_change(tree, drawob, depth, xc, yc, wc, hc, newstate, redraw)
	LPTREE		tree;
	WORD		drawob, depth, xc, yc, wc, hc, newstate, redraw;
{
	a_intin[0] = drawob;
	a_intin[1] = depth;
	a_intin[2] = xc;
	a_intin[3] = yc;
	a_intin[4] = wc;
	a_intin[5] = hc;
	a_intin[6] = newstate;
	a_intin[7] = redraw;
	a_addrin[0] = (LPVOID)tree;
	return( aescall(47, 8, 1, 1, 0) );
}

	WORD
form_do(form, start)
	LPVOID		form;
	WORD		start;
{
	a_intin[0] = start;
	a_addrin[0] = form;
	return( aescall(50, 1, 1, 1, 0) );
}

	WORD
form_dial(dtype, ix, iy, iw, ih, x, y, w, h)
	WORD		dtype, ix, iy, iw, ih, x, y, w, h;
{
	a_intin[0] = dtype;
	a_intin[1] = ix;
	a_intin[2] = iy;
	a_intin[3] = iw;
	a_intin[4] = ih;
	a_intin[5] = x;
	a_intin[6] = y;
	a_intin[7] = w;
	a_intin[8] = h;
	return( aescall(51, 9, 1, 0, 0) );
}

	WORD
form_alert(defbut, astring)
	WORD		defbut;
	LPBYTE		astring;
{
	a_intin[0] = defbut;
	a_addrin[0] = (LPVOID)astring;
	return( aescall(52, 1, 1, 1, 0) );
}

	WORD
form_error(errnum)
	WORD		errnum;
{
	a_intin[0] = errnum;
	return( aescall(53, 1, 1, 0, 0) );
}

	WORD
form_center(tree, pcx, pcy, pcw, pch)
	LPTREE		tree;
	WORD		*pcx, *pcy, *pcw, *pch;
{
	a_addrin[0] = (LPVOID)tree;
	aescall(54, 0, 5, 1, 0);
	*pcx = a_intout[1];
	*pcy = a_intout[2];
	*pcw = a_intout[3];
	*pch = a_intout[4];
	return(a_intout[0]);
}

	WORD
graf_rubbox(xorigin, yorigin, wmin, hmin, pwend, phend)
	WORD		xorigin, yorigin, wmin, hmin;
	WORD		*pwend, *phend;
{
	a_intin[0] = xorigin;
	a_intin[1] = yorigin;
	a_intin[2] = wmin;
	a_intin[3] = hmin;
	aescall(70, 4, 3, 0, 0);
	*pwend = a_intout[1];
	*phend = a_intout[2];
	return(a_intout[0]);
}

	WORD
graf_mbox(w, h, srcx, srcy, dstx, dsty)
	WORD		w, h, srcx, srcy, dstx, dsty;
{
	a_intin[0] = w;
	a_intin[1] = h;
	a_intin[2] = srcx;
	a_intin[3] = srcy;
	a_intin[4] = dstx;
	a_intin[5] = dsty;
	return( aescall(72, 6, 1, 0, 0) );
}

	MLOCAL WORD
grafbox(op, a, b, c, d, e, f, g, h)
	WORD		op, a, b, c, d, e, f, g, h;
{
	a_intin[0] = a;
	a_intin[1] = b;
	a_intin[2] = c;
	a_intin[3] = d;
	a_intin[4] = e;
	a_intin[5] = f;
	a_intin[6] = g;
	a_intin[7] = h;
	return( aescall(op, 8, 1, 0, 0) );
}

	WORD
graf_growbox(a, b, c, d, e, f, g, h)
	WORD		a, b, c, d, e, f, g, h;
{
	return( grafbox(73, a, b, c, d, e, f, g, h) );
}

	WORD
graf_shrinkbox(a, b, c, d, e, f, g, h)
	WORD		a, b, c, d, e, f, g, h;
{
	return( grafbox(74, a, b, c, d, e, f, g, h) );
}

	WORD
graf_slidebox(tree, parent, obj, isvert)
	LPTREE		tree;
	WORD		parent, obj, isvert;
{
	a_intin[0] = parent;
	a_intin[1] = obj;
	a_intin[2] = isvert;
	a_addrin[0] = (LPVOID)tree;
	return( aescall(76, 3, 1, 1, 0) );
}

	WORD
graf_handle(pwchar, phchar, pwbox, phbox)
	WORD		*pwchar, *phchar, *pwbox, *phbox;
{
	aescall(77, 0, 5, 0, 0);
	*pwchar = a_intout[1];
	*phchar = a_intout[2];
	*pwbox = a_intout[3];
	*phbox = a_intout[4];
	return(a_intout[0]);
}

	WORD
graf_mouse(m_number, m_addr)
	WORD		m_number;
	LPUWORD		m_addr;
{
	a_intin[0] = m_number;
	a_addrin[0] = (LPVOID)m_addr;
	return( aescall(78, 1, 1, 1, 0) );
}

	VOID
graf_mkstate(pmx, pmy, pmstate, pkstate)
	WORD		*pmx, *pmy, *pmstate, *pkstate;
{
	aescall(79, 0, 5, 0, 0);
	*pmx = a_intout[1];
	*pmy = a_intout[2];
	*pmstate = a_intout[3];
	*pkstate = a_intout[4];
}

	WORD
rsrc_load(rsname)
	LPBYTE		rsname;
{
	a_addrin[0] = (LPVOID)rsname;
	return( aescall(110, 0, 1, 1, 0) );
}

	WORD
rsrc_gaddr(rstype, rsid, paddr)
	WORD		rstype, rsid;
	LPVOID		*paddr;
{
	a_intin[0] = rstype;
	a_intin[1] = rsid;
	aescall(112, 2, 1, 0, 1);
	*paddr = a_addrout[0];
	return(a_intout[0]);
}

	WORD
shel_write(doex, isgr, iscr, pcmd, ptail)
	WORD		doex, isgr, iscr;
	LPVOID		pcmd, ptail;
{
	a_intin[0] = doex;
	a_intin[1] = isgr;
	a_intin[2] = iscr;
	a_addrin[0] = pcmd;
	a_addrin[1] = ptail;
	return( aescall(121, 3, 1, 2, 0) );
}

	MLOCAL WORD
shelbuf(op, pbuffer, len)
	WORD		op;
	LPBYTE		pbuffer;
	WORD		len;
{
	a_intin[0] = len;
	a_addrin[0] = (LPVOID)pbuffer;
	return( aescall(op, 1, 1, 1, 0) );
}

	WORD
shel_get(pbuffer, len)
	LPBYTE		pbuffer;
	WORD		len;
{
	return( shelbuf(122, pbuffer, len) );
}

	WORD
shel_put(pbuffer, len)
	LPBYTE		pbuffer;
	WORD		len;
{
	return( shelbuf(123, pbuffer, len) );
}

	WORD
shel_find(ppath)
	LPVOID		ppath;
{
	a_addrin[0] = ppath;
	return( aescall(124, 0, 1, 1, 0) );
}

	WORD
shel_envrn(ppath, psrch)
	LPVOID		ppath, psrch;
{
	a_addrin[0] = ppath;
	a_addrin[1] = psrch;
	return( aescall(125, 0, 1, 2, 0) );
}

	WORD
wind_create(kind, wx, wy, ww, wh)
	UWORD		kind;
	WORD		wx, wy, ww, wh;
{
	a_intin[0] = kind;
	a_intin[1] = wx;
	a_intin[2] = wy;
	a_intin[3] = ww;
	a_intin[4] = wh;
	return( aescall(100, 5, 1, 0, 0) );
}

	WORD
wind_open(handle, wx, wy, ww, wh)
	WORD		handle, wx, wy, ww, wh;
{
	a_intin[0] = handle;
	a_intin[1] = wx;
	a_intin[2] = wy;
	a_intin[3] = ww;
	a_intin[4] = wh;
	return( aescall(101, 5, 1, 0, 0) );
}

	WORD
wind_close(handle)
	WORD		handle;
{
	a_intin[0] = handle;
	return( aescall(102, 1, 1, 0, 0) );
}

	WORD
wind_delete(handle)
	WORD		handle;
{
	a_intin[0] = handle;
	return( aescall(103, 1, 1, 0, 0) );
}

	WORD
wind_get(w_handle, w_field, pw1, pw2, pw3, pw4)
	WORD		w_handle, w_field;
	WORD		*pw1, *pw2, *pw3, *pw4;
{
	a_intin[0] = w_handle;
	a_intin[1] = w_field;
	aescall(104, 2, 5, 0, 0);
	*pw1 = a_intout[1];
	*pw2 = a_intout[2];
	*pw3 = a_intout[3];
	*pw4 = a_intout[4];
	return(a_intout[0]);
}

	WORD
wind_set(w_handle, w_field, w2, w3, w4, w5)
	WORD		w_handle, w_field, w2, w3, w4, w5;
{
	a_intin[0] = w_handle;
	a_intin[1] = w_field;
	a_intin[2] = w2;
	a_intin[3] = w3;
	a_intin[4] = w4;
	a_intin[5] = w5;
	return( aescall(105, 6, 1, 0, 0) );
}

	WORD
wind_find(mx, my)
	WORD		mx, my;
{
	a_intin[0] = mx;
	a_intin[1] = my;
	return( aescall(106, 2, 1, 0, 0) );
}

	WORD
wind_update(beg_update)
	WORD		beg_update;
{
	a_intin[0] = beg_update;
	return( aescall(107, 1, 1, 0, 0) );
}

	WORD
wind_calc(wctype, kind, x, y, w, h, px, py, pw, ph)
	WORD		wctype;
	UWORD		kind;
	WORD		x, y, w, h;
	WORD		*px, *py, *pw, *ph;
{
	a_intin[0] = wctype;
	a_intin[1] = kind;
	a_intin[2] = x;
	a_intin[3] = y;
	a_intin[4] = w;
	a_intin[5] = h;
	aescall(108, 6, 5, 0, 0);
	*px = a_intout[1];
	*py = a_intout[2];
	*pw = a_intout[3];
	*ph = a_intout[4];
	return(a_intout[0]);
}

/* ------------------------------------------------------------ VDI */

MLOCAL WORD	v_contrl[12];
MLOCAL WORD	v_intin[128];
MLOCAL WORD	v_ptsin[128];
MLOCAL WORD	v_intout[64];
MLOCAL WORD	v_ptsout[16];

typedef union { LPVOID p; WORD w[2]; } D9PTR;

	MLOCAL WORD
vdicall(op, handle, nptsin, nintin, sub)
	WORD		op, handle, nptsin, nintin, sub;
{
	v_contrl[0] = op;
	v_contrl[1] = nptsin;
	v_contrl[3] = nintin;
	v_contrl[5] = sub;
	v_contrl[6] = handle;
	c9_vdi(v_contrl, v_ptsin, v_intin, v_ptsout, v_intout);
	return(v_intout[0]);
}

/* an MFDB address into contrl[at], contrl[at + 1] */
	MLOCAL VOID
vptr(at, p)
	WORD		at;
	LPVOID		p;
{
	D9PTR		u;

	u.p = p;
	v_contrl[at] = u.w[0];
	v_contrl[at + 1] = u.w[1];
}

	WORD
v_opnvwk(work_in, handle, work_out)
	WORD		work_in[];
	WORD		*handle;
	WORD		work_out[];
{
	WORD		i;

	for (i = 0; i < 11; i++)
	  v_intin[i] = work_in[i];
	vdicall(100, *handle, 0, 11, 0);
	*handle = v_contrl[6];
	for (i = 0; i < 45; i++)
	  work_out[i] = v_intout[i];
	for (i = 0; i < 12; i++)
	  work_out[45 + i] = v_ptsout[i];
	return(*handle);
}

	WORD
v_clsvwk(handle)
	WORD		handle;
{
	return( vdicall(101, handle, 0, 0, 0) );
}

	WORD
v_pline(handle, count, xy)
	WORD		handle, count;
	WORD		xy[];
{
	WORD		i;

	for (i = 0; i < 2 * count; i++)
	  v_ptsin[i] = xy[i];
	return( vdicall(6, handle, count, 0, 0) );
}

	WORD
v_gtext(handle, x, y, string)
	WORD		handle, x, y;
	BYTE		*string;
{
	WORD		i;

	for (i = 0; i < 127 && string[i]; i++)
	  v_intin[i] = string[i] & 0xFF;
	v_ptsin[0] = x;
	v_ptsin[1] = y;
	return( vdicall(8, handle, 1, i, 0) );
}

	WORD
v_sound(handle, frequency, duration)
	WORD		handle, frequency, duration;
{
	v_intin[0] = frequency;
	v_intin[1] = duration;
	return( vdicall(5, handle, 0, 2, 61) );
}

	WORD
vs_mute(handle, action)
	WORD		handle, action;
{
	v_intin[0] = action;
	v_intout[0] = 1;		/* muted: the C900 has no sound here */
	return( vdicall(5, handle, 0, 1, 62) );
}

	MLOCAL WORD
vset(op, handle, val)
	WORD		op, handle, val;
{
	v_intin[0] = val;
	return( vdicall(op, handle, 0, 1, 0) );
}

	WORD
vsl_type(handle, style)
	WORD		handle, style;
{
	return( vset(15, handle, style) );
}

	WORD
vsl_width(handle, width)
	WORD		handle, width;
{
	v_ptsin[0] = width;
	v_ptsin[1] = 0;
	vdicall(16, handle, 1, 0, 0);
	return(v_ptsout[0]);
}

	WORD
vsl_color(handle, index)
	WORD		handle, index;
{
	return( vset(17, handle, index) );
}

	WORD
vsl_udsty(handle, pattern)
	WORD		handle, pattern;
{
	return( vset(113, handle, pattern) );
}

	WORD
vst_height(handle, height, pchr_width, pchr_height, pcell_width, pcell_height)
	WORD		handle, height;
	WORD		*pchr_width, *pchr_height, *pcell_width, *pcell_height;
{
	v_ptsin[0] = 0;
	v_ptsin[1] = height;
	vdicall(12, handle, 1, 0, 0);
	*pchr_width = v_ptsout[0];
	*pchr_height = v_ptsout[1];
	*pcell_width = v_ptsout[2];
	*pcell_height = v_ptsout[3];
	return(0);
}

	WORD
vst_color(handle, index)
	WORD		handle, index;
{
	return( vset(22, handle, index) );
}

	WORD
vst_alignment(handle, hor_in, vert_in, hor_out, vert_out)
	WORD		handle, hor_in, vert_in;
	WORD		*hor_out, *vert_out;
{
	v_intin[0] = hor_in;
	v_intin[1] = vert_in;
	vdicall(39, handle, 0, 2, 0);
	*hor_out = v_intout[0];
	*vert_out = v_intout[1];
	return(0);
}

	WORD
vsf_interior(handle, style)
	WORD		handle, style;
{
	return( vset(23, handle, style) );
}

	WORD
vsf_style(handle, index)
	WORD		handle, index;
{
	return( vset(24, handle, index) );
}

	WORD
vsf_color(handle, index)
	WORD		handle, index;
{
	return( vset(25, handle, index) );
}

	WORD
vswr_mode(handle, mode)
	WORD		handle, mode;
{
	return( vset(32, handle, mode) );
}

	WORD
vs_clip(handle, clip_flag, xy)
	WORD		handle, clip_flag;
	WORD		xy[];
{
	WORD		i;

	for (i = 0; i < 4; i++)
	  v_ptsin[i] = clip_flag ? xy[i] : 0;
	v_intin[0] = clip_flag;
	return( vdicall(129, handle, 2, 1, 0) );
}

	WORD
vr_recfl(handle, xy)
	WORD		handle;
	WORD		*xy;
{
	WORD		i;

	for (i = 0; i < 4; i++)
	  v_ptsin[i] = xy[i];
	return( vdicall(114, handle, 2, 0, 0) );
}

	WORD
vro_cpyfm(handle, wr_mode, xy, srcMFDB, desMFDB)
	WORD		handle, wr_mode;
	WORD		xy[];
	LPMFDB		srcMFDB, desMFDB;
{
	WORD		i;

	v_intin[0] = wr_mode;
	for (i = 0; i < 8; i++)
	  v_ptsin[i] = xy[i];
	vptr(7, (LPVOID)srcMFDB);
	vptr(9, (LPVOID)desMFDB);
	return( vdicall(109, handle, 4, 1, 0) );
}

	WORD
vrt_cpyfm(handle, wr_mode, xy, srcMFDB, desMFDB, index)
	WORD		handle, wr_mode;
	WORD		xy[];
	LPMFDB		srcMFDB, desMFDB;
	WORD		index[];
{
	WORD		i;

	v_intin[0] = wr_mode;
	v_intin[1] = index[0];
	v_intin[2] = index[1];
	for (i = 0; i < 8; i++)
	  v_ptsin[i] = xy[i];
	vptr(7, (LPVOID)srcMFDB);
	vptr(9, (LPVOID)desMFDB);
	return( vdicall(121, handle, 4, 3, 0) );
}

	WORD
vr_trnfm(handle, srcMFDB, desMFDB)
	WORD		handle;
	LPMFDB		srcMFDB, desMFDB;
{
	vptr(7, (LPVOID)srcMFDB);
	vptr(9, (LPVOID)desMFDB);
	return( vdicall(110, handle, 0, 0, 0) );
}

	BOOLEAN
vqt_attributes(handle, attributes)
	WORD		handle;
	WORD		attributes[];
{
	WORD		i;

	vdicall(38, handle, 0, 0, 0);
	for (i = 0; i < 6; i++)
	  attributes[i] = v_intout[i];
	for (i = 0; i < 4; i++)
	  attributes[6 + i] = v_ptsout[i];
	return(TRUE);
}

	WORD
vqt_name(handle, element_num, name)
	WORD		handle, element_num;
	BYTE		name[];
{
	WORD		i;

	v_intin[0] = element_num;
	vdicall(130, handle, 0, 1, 0);
	for (i = 0; i < 32; i++)
	  name[i] = v_intout[1 + i];
	name[32] = 0;
	return(v_intout[0]);
}

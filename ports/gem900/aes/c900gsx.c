/*
 * c900gsx.c - the AES's side of the VDI and its "interrupt" code on the
 * C900, in place of FreeGEM's GSX2.AS and the hardware parts of
 * GEMDOSIF.AS.
 *
 * gsx2() hands the GEM arrays to the in-process VDI (c900vdi.c). The
 * i_* routines redirect those arrays and pass MFDB and vector pointers
 * in contrl[7..10], as the original binding does.
 *
 * On a PC the tick, button and mouse-motion handlers run at interrupt
 * time. Here c9_poll() (in the VDI) calls them when the AES polls for
 * input or goes idle, which on a cooperative system is the same thing:
 * they only queue work for the dispatcher with forkq().
 *
 * Part of the GEM AES port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#include "aes.h"

EXTERN WORD	contrl[];
EXTERN WORD	ptsin[];
EXTERN WORD	intout[];
EXTERN WORD	ptsout[];
EXTERN WORD	c9_vdi();
EXTERN WORD	c9_poll();
EXTERN WORD	gl_play;
EXTERN WORD	gl_bdely;
EXTERN VOID	m_forkq();

typedef union {
	BYTE	*p;
	WORD	w[2];
} C9WORDS;

GLOBAL WORD	totpds;			/* MULTIAPP's, but used by SINGLAPP */
GLOBAL LONG	NUM_TICK;
GLOBAL LONG	CMP_TICK;
GLOBAL LPVOID	tikaddr;
GLOBAL LPVOID	tiksav;
GLOBAL LPVOID	drwaddr;

MLOCAL WORD	*c9_pi, *c9_ii, *c9_po, *c9_io;	/* 0: the AES's own arrays */

	VOID
gsx2()
{
	c9_vdi(contrl, c9_pi ? c9_pi : ptsin, c9_ii ? c9_ii : intin,
		c9_po ? c9_po : ptsout, c9_io ? c9_io : intout);
}

	VOID
i_ptsin(p)
	WORD		*p;
{
	c9_pi = (p == ptsin) ? (WORD *)0 : p;
}

	VOID
i_intin(p)
	WORD		*p;
{
	c9_ii = (p == intin) ? (WORD *)0 : p;
}

	VOID
i_ptsout(p)
	WORD		*p;
{
	c9_po = (p == ptsout) ? (WORD *)0 : p;
}

	VOID
i_intout(p)
	WORD		*p;
{
	c9_io = (p == intout) ? (WORD *)0 : p;
}

	MLOCAL VOID
c9_setptr(at, p)
	WORD		*at;
	BYTE		*p;
{
	C9WORDS		u;

	u.p = p;
	at[0] = u.w[0];
	at[1] = u.w[1];
}

	VOID
i_ptr(p)
	BYTE		*p;
{
	c9_setptr(&contrl[7], p);
}

	VOID
i_ptr2(p)
	BYTE		*p;
{
	c9_setptr(&contrl[9], p);
}

/* a code address (offset, segment): the segment is part of the pointer */
	VOID
i_lptr1(p, seg)
	BYTE		*p;
	WORD		seg;
{
	c9_setptr(&contrl[7], p);
}

	VOID
i_lptr1l(p)
	BYTE		*p;
{
	c9_setptr(&contrl[7], p);
}

	VOID
m_lptr2(pp)
	BYTE		**pp;
{
	C9WORDS		u;

	u.w[0] = contrl[9];
	u.w[1] = contrl[10];
	*pp = u.p;
}

/* ------------------------------------------------- the "interrupts" */

	WORD
far_bcha(b)
	WORD		b;
{
	if (!gl_play)
	  b_click(b);
	return(0);
}

	WORD
far_mcha(x, y)
	WORD		x, y;
{
	if (!gl_play)
	  m_forkq(mchange, x, y);
	return(0);
}

/* one timer tick: count down an ev_timer wait, run the button delay */
	WORD
tikcod()
{
	if (CMP_TICK) {
	  NUM_TICK++;
	  CMP_TICK--;
	  if (CMP_TICK == 0)
	    forkq(tchange, LLOWD(NUM_TICK), LHIWD(NUM_TICK));
	}
	if (gl_bdely)
	  b_delay(1);
	return(0);
}

/* the VDI draws the cursor itself, so there is nothing to draw here */
	WORD
drawrat(x, y)
	WORD		x, y;
{
	return(FALSE);
}

	VOID
justretf()
{
}

	WORD
ini_idle()
{
	tikaddr = (LPVOID)tikcod;
	drwaddr = (LPVOID)justretf;
	return(0);
}

/* nothing to run: wait for input (polling; Coherent has no select) */
	VOID
idle()
{
	c9_poll();
}

/* ------------------------------------------- DOS and EMS leftovers */

	VOID
takecpm()
{
}

	VOID
givecpm()
{
}

	VOID
takeerr()
{
}

	VOID
giveerr()
{
}

	VOID
retake()
{
}

	VOID
supret(n)
	WORD		n;
{
}

/* no expanded memory */
	BYTE
EMS_Init(pvers, pseg, pppgs, plpgs)
	WORD		*pvers, *pseg, *pppgs, *plpgs;
{
	return(0);
}

	WORD
EMS_Alloc(npgs)
	WORD		npgs;
{
	return(0);
}

	BYTE
EMS_Map(h, lp, pp)
	WORD		h, lp, pp;
{
	return(0);
}

	VOID
EMS_Free(h)
	WORD		h;
{
}

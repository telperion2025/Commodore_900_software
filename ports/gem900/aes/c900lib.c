/*
 * c900lib.c - the AES helpers that FreeGEM keeps in 8086 assembler
 * (OPTIMOPT.AS, LARGE.AS and the arithmetic of GSX2.AS), written in C
 * for Coherent cc on the C900. Every pointer is already a full
 * segmented address on the Z8001, so the "long pointer" routines are
 * plain copies.
 *
 * Part of the GEM AES port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#include "aes.h"

/* ---------------------------------------------------------- OPTIMOPT */

	VOID
r_get(pxywh, px, py, pw, ph)
	WORD		*pxywh;
	WORD		*px, *py, *pw, *ph;
{
	*px = pxywh[0];
	*py = pxywh[1];
	*pw = pxywh[2];
	*ph = pxywh[3];
}

	VOID
r_set(pxywh, x, y, w, h)
	WORD		*pxywh;
	WORD		x, y, w, h;
{
	pxywh[0] = x;
	pxywh[1] = y;
	pxywh[2] = w;
	pxywh[3] = h;
}

	WORD
rc_equal(p1, p2)
	WORD		*p1, *p2;
{
	WORD		i;

	for (i = 0; i < 4; i++)
	  if (p1[i] != p2[i])
	    return(FALSE);
	return(TRUE);
}

	VOID
rc_copy(psxywh, pdxywh)
	WORD		*psxywh;
	WORD		*pdxywh;
{
	pdxywh[0] = psxywh[0];
	pdxywh[1] = psxywh[1];
	pdxywh[2] = psxywh[2];
	pdxywh[3] = psxywh[3];
}

	UWORD
inside(x, y, pt)
	WORD		x, y;
	GRECT		*pt;
{
	return( x >= pt->g_x && y >= pt->g_y &&
		x < pt->g_x + pt->g_w && y < pt->g_y + pt->g_h );
}

	WORD
min(a, b)
	WORD		a, b;
{
	return( (a < b) ? a : b );
}

	WORD
max(a, b)
	WORD		a, b;
{
	return( (a > b) ? a : b );
}

	BYTE
toupper(ch)
	BYTE		ch;
{
	if (ch >= 'a' && ch <= 'z')
	  return(ch - 'a' + 'A');
	return(ch);
}

/* scan for the byte b or the end of the string */
	BYTE
*scasb(p, b)
	BYTE		*p;
	BYTE		b;
{
	while (*p && *p != b)
	  p++;
	return(p);
}

	VOID
movs(num, ps, pd)
	WORD		num;
	BYTE		*ps, *pd;
{
	while (num-- > 0)
	  *pd++ = *ps++;
}

	VOID
bfill(num, bval, addr)
	WORD		num;
	BYTE		bval;
	BYTE		*addr;
{
	while (num-- > 0)
	  *addr++ = bval;
}

	WORD
strlen(p1)
	BYTE		*p1;
{
	WORD		n;

	n = 0;
	while (*p1++)
	  n++;
	return(n);
}

/* GEM's strcmp: TRUE when the strings are equal */
	WORD
strcmp(p1, p2)
	BYTE		*p1, *p2;
{
	while (*p1 == *p2) {
	  if (*p1 == 0)
	    return(TRUE);
	  p1++;
	  p2++;
	}
	return(FALSE);
}

/* <0 if s<t, 0 if s==t, >0 if s>t */
	WORD
strchk(s, t)
	BYTE		s[], t[];
{
	WORD		i;

	for (i = 0; s[i] == t[i]; i++)
	  if (s[i] == 0)
	    return(0);
	return( (s[i] & 0xFF) - (t[i] & 0xFF) );
}

/* copy ps to pd; returns the address just past the copied NUL */
	BYTE
*strcpy(ps, pd)
	BYTE		*ps, *pd;
{
	while ((*pd++ = *ps++) != 0)
	  ;
	return(pd);
}

/* ------------------------------------------------------------- LARGE */

	LONG
HW(x)
	WORD		x;
{
	return( ((LONG)(UWORD)x) << 16 );
}

	UWORD
LHIWD(x)
	LONG		x;
{
	return( (UWORD)(x >> 16) );
}

	WORD
LSTRLEN(p)
	BYTE		*p;
{
	WORD		n;

	n = 0;
	while (*p++)
	  n++;
	return(n);
}

/* segment bases: meaningless here, and only used for DOS calls */
	LONG
LLDS()
{
	return(0L);
}

	LONG
LLCS()
{
	return(0L);
}

	LONG
LLSS()
{
	return(0L);
}

	WORD
LWCOPY(pd, ps, numwds)
	WORD		*pd, *ps;
	WORD		numwds;
{
	while (numwds-- > 0)
	  *pd++ = *ps++;
	return(0);
}

	BYTE
LBCOPY(pd, ps, numbytes)
	BYTE		*pd, *ps;
	WORD		numbytes;
{
	while (numbytes-- > 0)
	  *pd++ = *ps++;
	return(0);
}

/* bytes to words up to the NUL; returns the number moved */
	WORD
LBWMOV(pd, ps)
	WORD		*pd;
	BYTE		*ps;
{
	WORD		n;

	n = 0;
	while (*ps) {
	  *pd++ = *ps++ & 0xFF;
	  n++;
	}
	return(n);
}

/* copy up to and including the NUL; returns the length */
	WORD
LSTCPY(pd, ps)
	BYTE		*pd, *ps;
{
	WORD		n;

	n = 0;
	while ((*pd++ = *ps++) != 0)
	  n++;
	return(n);
}

/* -------------------------------------------------------------- GSX2 */

/* ( ( ( m1 * 2 * m2 ) / d1 ) + 1 ) / 2, rounding away from zero */
	WORD
mul_div(m1, m2, d1)
	WORD		m1;
	UWORD		m2;
	WORD		d1;
{
	LONG		t;

	t = ((LONG)m1 * (LONG)(m2 * 2)) / d1;
	if (t >= 0)
	  return( (WORD)((t + 1) / 2) );
	return( (WORD)(-((-t + 1) / 2)) );
}

	UWORD
umul_div(m1, m2, d1)
	UWORD		m1, m2, d1;
{
	LONG		t;

	t = ((LONG)m1 * (LONG)(m2 * 2)) / (LONG)d1;
	return( (UWORD)((t + 1) / 2) );
}

/* interrupts: the AES runs as one Coherent process, so these are no-ops */
	VOID
cli()
{
}

	VOID
sti()
{
}

	VOID
hcli()
{
}

	VOID
hsti()
{
}

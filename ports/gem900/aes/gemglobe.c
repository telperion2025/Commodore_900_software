/*	GEMGLOBE.C 	4/23/84 - 06/23/85	Lee Lorenzen		*/
/*	merge High C vers. w. 2.2 		8/21/87		mdf	*/ 

/*
*       Copyright 1999, Caldera Thin Clients, Inc.                      
*       This software is licenced under the GNU Public License.         
*       Please see LICENSE.TXT for further information.                 
*                                                                       
*                  Historical Copyright                                 
*	-------------------------------------------------------------
*	GEM Application Environment Services		  Version 2.3
*	Serial No.  XXXX-0000-654321		  All Rights Reserved
*	Copyright (C) 1987			Digital Research Inc.
*	-------------------------------------------------------------
*/

#include "aes.h"

#if MC68K

GLOBAL THEGLO		D;


	UWORD		/* [C900] matches aesproto.h; callers use the result */
far_call(fcode, fdata)
	WORD		(*fcode)();
	LONG		fdata;
{
	return (*fcode)(fdata);
}

/* [C900] Coherent cc cannot cast between pointers and longs inside
 * larger expressions (cc1 "no match", "genadr: hi/lo of address"),
 * so do the conversion through a union in one place. */
typedef union { LONG l; BYTE *p; } PTOL;

	LONG
ptol(p)
	BYTE		*p;
{
	PTOL u;
	u.p = p;
	return u.l;
}

	BYTE *
ltop(l)
	LONG		l;
{
	PTOL u;
	u.l = l;
	return u.p;
}
#endif



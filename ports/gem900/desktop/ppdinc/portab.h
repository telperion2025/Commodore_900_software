#define mc68k 0
#ifndef __PACIFIC__
#define C900CC 1	/* [C900] Coherent 0.7.3 cc on the Z8001 */
#endif
/****************************************************************************
*
*	  C P / M   C   R U N   T I M E   L I B   H E A D E R   F I L E
*	  -------------------------------------------------------------
*	Copyright 1982 by Digital Research Inc.  All rights reserved.
*
*	This is an include file for assisting the user to write portable
*	programs for C.
*
*       JCE 4-Jan-1998 modified for Pacific C
*
****************************************************************************/
#ifdef C900CC
#define UCHARA 0	/* [C900] UBYTE is unsigned char */
#else
#define UCHARA 1				/* if char is unsigned     */
#endif
/*
 *	Standard type definitions
 */
#define	BYTE	char				/* Signed byte		   */
#define BOOLEAN	int				/* 2 valued (true/false)   */
#define	WORD	int  				/* Signed word (16 bits)   */
#define	UWORD	unsigned int			/* unsigned word	   */

#define	LONG	long				/* signed long (32 bits)   */
#define	ULONG	long				/* Unsigned long	   */

#define	REG	register			/* register variable	   */
#define	LOCAL	auto				/* Local var on 68000	   */
#define	EXTERN	extern				/* External variable	   */
#define	MLOCAL	static				/* Local to module	   */
#define	GLOBAL	/**/				/* Global variable	   */
#define	VOID	void				/* Void function return	   */

#if UCHARA
#define UBYTE	char				/* Unsigned byte 	   */
#else
#define	UBYTE	unsigned char			/* Unsigned byte	   */
#endif

/****************************************************************************/
/*	Miscellaneous Definitions:					    */
/****************************************************************************/
#define	FAILURE	(-1)			/*	Function failure return val */
#define SUCCESS	(0)			/*	Function success return val */
#define	YES	1			/*	"TRUE"			    */
#define	NO	0			/*	"FALSE"			    */
#define	FOREVER	for(;;)			/*	Infinite loop declaration   */
#ifdef C900CC
/* [C900] a pointer's size: K&R calls pass NULL as an argument, and an
 * int 0 is 2 bytes where a pointer is 4 */
#define	NULL	((char *)0)
#else
#ifndef NULL
#define	NULL	0			/*	Null pointer value	    */
#endif
#endif
#define NULLPTR (char *) 0		/*				    */
#define	EOF	(-1)			/*	EOF Value		    */
#define	TRUE	(1)			/*	Function TRUE  value	    */
#define	FALSE	(0)			/*	Function FALSE value	    */

/* For the GEM 3.1 developer's kit */

#ifdef C900CC
#define _(x) ()	/* [C900] K&R: no prototypes */
#define FAR	/* one flat 32-bit pointer kind */
#define NEAR
#define far
#define near
#else
#define _(x) x	/* Prototypes are prototypes */
#define FAR far
#define NEAR near
#endif
#define MKFP MK_FP
#define FPSEG FP_SEG
#define FPOFF FP_OFF

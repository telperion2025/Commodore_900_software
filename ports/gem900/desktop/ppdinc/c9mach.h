/*	C9MACH.H	[C900] machine.h for the Commodore 900	*/
/*
 * Coherent 0.7.3 cc on the Z8001: big-endian, 16-bit int, one kind of
 * 32-bit (segmented) pointer. This takes the place of LMACHINE.H; the
 * names are the same so the Desktop sources need no changes for it.
 * The LSTRLEN/LWCOPY/LBCOPY/LBWMOV/LSTCPY and MUL_DIV helpers are the
 * AES's own (aes/c900lib.c): the Desktop is linked into the AES process.
 *
 * Part of the GEM Desktop port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#define	PCDOS	0	/* IBM PC DOS */
#define	CPM	0	/* CP/M version 2.2 */
#define C900	1	/* Commodore 900, Coherent 0.7.3 */

#define HILO 1		/* how bytes are stored: big-endian */

#define I8086	1	/* only app_rdicon's WORD fixup/poffset use it */
#define	MC68K	0	/* keep the PC format-a-disk code paths */
#define ALCYON	0	/* Alcyon C Compiler */

#define ALPHA	1	/* if character screen	*/

#define LINKED	0	/* if desktop linked with GEM	*/
#define UNLINKED 1

EXTERN WORD	LSTRLEN();
EXTERN WORD	LWCOPY();
EXTERN BYTE	LBCOPY();
EXTERN WORD	LBWMOV();

#define LW(x) ( (LONG)((UWORD)(x)) )
#define HW(x) ((LONG)((UWORD)(x)) << 16)
#define LLOWD(x) ((UWORD)(x))
#define LHIWD(x) ((UWORD)(((LONG) x) >> 16))
#define LLOBT(x) ((BYTE)(x & 0x00ff))
#define LHIBT(x) ((BYTE)( (x >> 8) & 0x00ff))

EXTERN LPVOID LLDS();
EXTERN LPVOID LLCS();

/* a pointer and a long are the same size; the AES's ptol/ltop convert */
EXTERN LONG	ptol();
EXTERN BYTE	*ltop();

#define ADDR (LPVOID)

#define LBGET(x) ( (UBYTE) *((LPBYTE)(x)) )
#define LBSET(x, y)  ( *((LPBYTE)(x)) = y)
#define LWGET(x) ( (WORD) *((LPWORD)(x)) )
#define LWSET(x, y)  ( *((LPWORD)(x)) = y)
#define LLGET(x) ( *((LPLONG)(x)))
#define LLSET(x, y) ( *((LPLONG)(x)) = y)
#define LVGET(x) ( *((LPLPTR)(x)))
#define LVSET(x, y) ( *((LPLPTR)(x)) = y)

/* bytes of a long, 0 = least significant, given a byte pointer to it */
#define LBYTE0(x) ( *((x)+3) )
#define LBYTE1(x) ( *((x)+2) )
#define LBYTE2(x) ( *((x)+1) )
#define LBYTE3(x) (*(x))

/* far pointer parts: the high and low words of the 32-bit pointer */
#define FP_SEG(x)	((UWORD)(ptol((BYTE *)(x)) >> 16))
#define FP_OFF(x)	((UWORD)ptol((BYTE *)(x)))
#define MK_FP(s, o)	(ltop(((LONG)(UWORD)(s) << 16) | (LONG)(UWORD)(o)))

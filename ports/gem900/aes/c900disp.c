/*
 * c900disp.c - the AES process switch for the C900, in C.
 *
 * FreeGEM switches between its internal processes (the application and
 * the screen manager) in 8086 assembler (GEMASM.AS): savestat() saves
 * the registers into the process's UDA and switchto() loads another's.
 * Every switch is cooperative here (the AES runs as one Coherent
 * process, with no interrupt handlers), so setjmp and longjmp do the
 * same job: dsptch() saves the running process with setjmp and runs
 * the scheduler, disp(), which ends in switchto(), a longjmp into the
 * chosen process. A process that has never run is started on a stack
 * of its own by pointing a jmp_buf's stack pointer at it.
 *
 * Coherent only lets the stack pointer live in the stack segment (a
 * stack in static data or in the heap kills the process: sjprobe.c), so
 * the stacks are not the UDA's u_super but slices of a pool carved from
 * the main stack: c9_runaes() reserves it in its own frame and calls
 * the AES's main from there.
 *
 * Where Coherent's setjmp keeps RR14 (the stack pointer) is found at
 * run time, the same way sjprobe.c does.
 *
 * Part of the GEM AES port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#include "aes.h"

EXTERN WORD	setjmp();
EXTERN VOID	longjmp();
EXTERN VOID	disp();

typedef union {
	BYTE	*p;
	UWORD	w[2];
} PWORDS;

MLOCAL WORD	c9_spi = -1;		/* jmp_buf index of the RR14 pair */
MLOCAL UDA	*c9_new;		/* process being started	*/
MLOCAL WORD	c9_tmp[16];		/* jmp_buf for starting it	*/
MLOCAL WORD	c9_jb[16];		/* jmp_buf for c9_findsp	*/
MLOCAL BYTE	*c9_pool;		/* next free stack top		*/
MLOCAL WORD	c9_left;		/* stacks left in the pool	*/

#define C9_NSTK		3		/* screen manager and spares	*/
#define C9_STKSZ	6144		/* bytes per process stack	*/
#define C9_POOLSZ	(C9_NSTK * C9_STKSZ)

/* reserve the pool in this frame, touching it from the top down so the
 * kernel grows the stack a little at a time, then run fn (the AES) */
	WORD
c9_runaes(fn, argc, argv)
	WORD		(*fn)();
	WORD		argc;
	BYTE		**argv;
{
	BYTE		pool[C9_POOLSZ];
	WORD		i;

	for (i = C9_POOLSZ - 1; i >= 0; i -= 256)
	  pool[i] = 0;
	pool[0] = 0;
	c9_pool = &pool[C9_POOLSZ - 16];
	c9_left = C9_NSTK;
	return( (*fn)(argc, argv) );
}

/* find the stack pointer in a jmp_buf, from the address of a local */
	MLOCAL VOID
c9_findsp()
{
	BYTE		here;
	PWORDS		u;
	WORD		i;

	u.p = &here;
	setjmp(c9_jb);
	/* Coherent's Z8001 jmp_buf is PC, R6..R15, so RR14 is the last
	 * pair; check it the way sjprobe.c does (R12/R13 can look alike,
	 * so take the highest pair that fits) */
	for (i = 10; i >= 0 && c9_spi < 0; i--)
	  if (((UWORD)c9_jb[i] & 0x7F00) == (u.w[0] & 0x7F00) &&
	      (UWORD)(u.w[1] - (UWORD)c9_jb[i+1]) < 128)
	    c9_spi = i;
}

/* the first thing a new process runs, on its own stack */
	MLOCAL VOID
c9_start()
{
	(*c9_new->u_code)();
	/* an AES process never returns */
	for (;;)
	  dsptch();
}

/* called from getpd(): nothing to set up for segments on the Z8001 */
	VOID
setdsss(uda)
	UDA		*uda;
{
	uda->u_started = FALSE;
}

/* make process p start at codevalue when it is first switched to */
	VOID
psetup(p, codevalue)
	PD		*p;
	BYTE		*codevalue;
{
	PWORDS		u;

	u.p = codevalue;
	p->p_uda->u_code = (VOID (*)())u.p;
	p->p_uda->u_started = FALSE;
}

/* the state is saved by dsptch() before disp() is entered */
	VOID
savestat(uda)
	UDA		*uda;
{
}

	VOID
dsptch()
{
	UDA		*uda;

	if (indisp)
	  return;
	indisp = TRUE;
	uda = rlr->p_uda;
	uda->u_started = TRUE;
	if (setjmp(uda->u_jb) == 0)
	  disp();
	/* back here when this process is switched to again */
}

	VOID
switchto(uda)
	UDA		*uda;
{
	PWORDS		top;

	indisp = FALSE;
	if (uda->u_started)
	  longjmp(uda->u_jb, 1);
	if (c9_spi < 0)
	  c9_findsp();
	uda->u_started = TRUE;
	c9_new = uda;
	if (c9_left <= 0) {
	  /* out of stacks: should not happen with SINGLAPP's processes */
	  indisp = TRUE;
	  return;
	}
	c9_left--;
	top.p = c9_pool;
	c9_pool -= C9_STKSZ;
	if (setjmp(c9_tmp) == 0) {
	  c9_tmp[c9_spi] = top.w[0];
	  c9_tmp[c9_spi + 1] = top.w[1];
	  longjmp(c9_tmp, 1);
	}
	/* now on the new stack: no locals from here on */
	c9_start();
}

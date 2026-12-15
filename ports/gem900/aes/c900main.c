/*
 * c900main.c - start-up for the GEM AES on the C900, in place of
 * GEMSTART.AS and GEMGMAIN.AS, and the table of linked-in programs.
 *
 * segld calls umain() on the process's own stack. It fills in what DOS
 * would have handed the AES (a PSP with an empty command tail, and an
 * environment with a PATH), moves to the GEM tree, and runs gem_main()
 * through c9_runaes(), which first carves the stacks for the AES's
 * other processes from the stack segment (c900disp.c).
 *
 * Part of the GEM AES port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#include "aes.h"

#define C9ROOT		"/gem"

EXTERN WORD	chdir();
EXTERN WORD	c9_runaes();
EXTERN VOID	gem_main();
EXTERN WORD	c9_demo();
EXTERN WORD	GEMAIN();		/* the FreeGEM Desktop (desktop/) */
EXTERN WORD	totpds;

MLOCAL BYTE	c9_psp[256];
MLOCAL BYTE	c9_env[] = "PATH=C:\\\0\0";
MLOCAL BYTE	*c9_argv[] = { "DESKTOP.APP", (BYTE *)0 };


/* [C900] the fault report: on a segmentation or bus fault, say where
 * GEM was (the last AES call, the last DOS call of the Desktop and the
 * last eight VDI calls) on the console, then leave */
GLOBAL WORD	c9_aesop = -1;
GLOBAL WORD	c9_dosop = 0;
GLOBAL WORD	c9_fx[6];	/* objc_find: start, x, y, tree hi, lo, current obj */
EXTERN int	c9_vring[8][3];
EXTERN int	c9_vnext;
EXTERN int	signal(), write();
EXTERN		exit();
MLOCAL BYTE	c9_fl[256];
MLOCAL BYTE	c9_fhd[] = "\nGEM fault: sig ";
MLOCAL WORD	c9_fn;

	MLOCAL VOID
c9_fh(v)
	WORD		v;
{
	WORD		i, d;

	for (i = 12; i >= 0; i -= 4)
	{
	  d = (v >> i) & 0x0F;
	  c9_fl[c9_fn++] = d < 10 ? d + '0' : d - 10 + 'A';
	}
	c9_fl[c9_fn++] = ' ';
}

	MLOCAL WORD
c9_fault(sig)
	WORD		sig;
{
	WORD		i, k;

	c9_fn = 0;
	for (i = 0; c9_fhd[i]; i++)
	  c9_fl[c9_fn++] = c9_fhd[i];
	c9_fh(sig);
	c9_fl[c9_fn++] = 'a';
	c9_fh(c9_aesop);
	c9_fl[c9_fn++] = 'd';
	c9_fh(c9_dosop);
	c9_fl[c9_fn++] = 'f';
	for (i = 0; i < 6; i++)
	  c9_fh(c9_fx[i]);
	c9_fl[c9_fn++] = '\n';
	for (i = 0; i < 8; i++)
	{
	  k = (c9_vnext + i) & 7;
	  c9_fh(c9_vring[k][0]);
	  c9_fh(c9_vring[k][1]);
	  c9_fh(c9_vring[k][2]);
	  c9_fl[c9_fn++] = i == 3 || i == 7 ? '\n' : '|';
	}
	write(2, c9_fl, c9_fn);
	exit(4);
	return(0);
}

/* the programs the shell can run: DOS file name, then entry */
	WORD
c9_apps(name, tail)
	BYTE		*name;
	BYTE		*tail;
{
	if (strcmp(name, "DESKTOP.APP"))
	  return( GEMAIN(1, c9_argv) );
	if (strcmp(name, "DEMO.APP"))
	  return( c9_demo() );
	return(-1);
}

	MLOCAL WORD
c9_gem(argc, argv)
	WORD		argc;
	BYTE		**argv;
{
	gem_main();
	return(0);
}

	WORD
umain(argc, argv)
	WORD		argc;
	BYTE		**argv;
{
	signal(11, c9_fault);		/* SIGSEGV */
	signal(10, c9_fault);		/* SIGBUS */
	signal(4, c9_fault);		/* SIGILL */
	bfill(256, 0, c9_psp);
	c9_psp[0x80] = 0;		/* empty command tail */
	c9_psp[0x81] = 0x0D;
	ad_s1fcb = (LPVOID)&c9_psp[0x5C];
	ad_s2fcb = (LPVOID)&c9_psp[0x6C];
	ad_stail = (LPBYTE)&c9_psp[0x80];
	ad_envrn = (LPBYTE)c9_env;
	totpds = 2;			/* no desk accessories */
	if (chdir(C9ROOT) < 0)
	  return(2);
	return( c9_runaes(c9_gem, argc, argv) );
}

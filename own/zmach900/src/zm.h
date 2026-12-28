/*
 * zm.h - zm900, a Z-machine interpreter for Coherent 0.7.3 on the
 * Commodore 900.  Written from the Z-Machine Standards Document 1.1.
 *
 * K&R C for Coherent cc: no prototypes, no void *, no const, no string
 * concatenation, no #elif or defined().  int is 16 bits on the Z8001,
 * long and pointers 32.  The same sources build on a modern host with
 * cc -std=gnu89 for testing, so every 16-bit Z value is either kept in
 * an unsigned short or masked with WMASK before it is stored.
 *
 * External names are unique in their first seven characters.
 *
 * Copyright (c) 2026 Andrew Christison.  MIT licence (see ../LICENSE).
 */
#include <stdio.h>

typedef	unsigned short	zword;		/* a 16-bit Z-machine word */
typedef	long		zaddr;		/* a byte address in the story */

#define	WMASK		0xFFFFL
/* Z-machine words are kept as unsigned numbers. SX gives the signed value
 * where an instruction asks for one.
 */
#define	SX(v)		zsx((long)(v))		/* sign-extend a word */

/* sizes (data space is ~64K on Coherent: keep the sum well under) */
#define	STKSIZE		1024		/* evaluation + locals stack, words */
#define	MAXFRAME	96		/* routine call depth */
#define	PGSIZE		512		/* paging unit (one disk block) */
#define	PGSHIFT		9
#define	NPAGE		24		/* page cache: 12 KB */
#ifndef RESMAX
/* The host tests build with a much smaller value, so that nearly every read
 * goes through the page cache.
 */
#define	RESMAX		32768L		/* resident story bytes at most */
#endif

/* header fields */
/* Offsets into the first 64 bytes of a story file. The layout is given in
 * section 11 of the Standards Document.
 */
#define	H_VERSION	0x00  /* story version, 1 to 8 */
#define	H_FLAGS1	0x01  /* what the interpreter can do */
#define	H_HIGH		0x04  /* start of high memory */
#define	H_INITPC	0x06  /* address of the first instruction */
#define	H_DICT		0x08  /* dictionary */
#define	H_OBJECTS	0x0A  /* object table */
#define	H_GLOBALS	0x0C  /* global variables */
#define	H_STATIC	0x0E  /* static memory: end of the writable part */
#define	H_FLAGS2	0x10  /* what the story wants to use */
#define	H_ABBREVS	0x18  /* abbreviations table */
#define	H_FLEN		0x1A  /* file length, in units of 2, 4 or 8 */
#define	H_CHECKSUM	0x1C  /* sum of the bytes after the header */
#define	H_INTERP	0x1E  /* interpreter number, then its version */
#define	H_SCRROWS	0x20  /* screen height, lines */
#define	H_SCRCOLS	0x21  /* screen width, characters */
#define	H_SCRW		0x22  /* width in units */
#define	H_SCRH		0x24  /* height in units */
#define	H_FONTW		0x26  /* font size in units */
#define	H_FONTH		0x27
#define	H_ROUTOFF	0x28  /* routine and string offsets, v6 and 7 */
#define	H_STROFF	0x2A
#define	H_TERMCH	0x2E  /* terminating characters (not used here) */
#define	H_ALPHA		0x34  /* custom alphabet table, v5 on */
#define	H_STDREV	0x32  /* revision of the standard obeyed */
#define	H_EXTTAB	0x36  /* header extension (not used here) */

/* call-frame store marker: the routine's result is thrown away */
#define	NOSTORE		(-1)
#define	INTSTORE	(-2)		/* interrupt routine (read timeouts) */

/* What a routine call has to remember. The local variables are not here:
 * they lie on the evaluation stack from f_bp on, followed by the values the
 * routine pushes. Returning cuts the stack back to f_bp.
 */
struct frame {
	zaddr	f_pc;		/* return address */
	int	f_bp;		/* stack index of local 1 */
	int	f_sp;		/* stack index on entry (after locals) */
	int	f_store;	/* variable to store into, or NOSTORE */
	char	f_nloc;		/* number of locals */
	char	f_nargs;	/* arguments supplied (check_arg_count) */
};

/* zmem.c */
extern	int	zver;		/* story version, 1..8 */
extern	zaddr	zpc;		/* program counter */
extern	zaddr	zflen;		/* story length in bytes */
extern	unsigned zdyn;		/* size of dynamic memory */
extern	unsigned char *zmem;	/* resident part of the story */
extern	zaddr	zres;		/* bytes resident (>= zdyn) */
extern	zword	zstk[];  /* the stack */
extern	int	zsp;  /* its next free entry */
extern	struct	frame zfr[];  /* the calls in progress */
extern	int	zfp;		/* frames in use */
extern	zaddr	zabbr, zobjt, zglob, zdict, zalpha;  /* tables, from the header */
extern	long	zroff, zsoff;	/* v6/7 routine and string offsets */
extern	char	*zstory;	/* story file name */
int	zgetb();
zword	zgetw();
void	zsetb();
void	zsetw();
void	zload();
void	zhdrset();
void	zreset();
int	znextb();
zword	znextw();
zaddr	zunpk();
void	zfatal();
long	zsx();

/* zops.c */
void	zrun();
zword	zvar();
void	zsetv();
void	zcall();
void	zret();
extern	int	zquit;  /* set to leave the main loop */
extern	int	zrand();
void	zsrand();

/* zobj.c */
zaddr	oaddr();
int	oattr();
void	oattrs();
int	oparent();
int	osibling();
int	ochild();
void	oremov();
void	oinsert();
zaddr	oname();
zword	ogetp();
zaddr	opaddr();
int	oplen();
int	onextp();
void	oputp();

/* ztext.c */
void	tprint();
zaddr	tdecod();
void	tzchar();
void	tencode();
void	ttoken();
int	tlcase();
extern	int	tunic();

/* zio.c */
extern	int	scrrows, scrcols;
extern	int	iodumb;
extern	int	iowin;		/* current window: 0 lower, 1 upper */
extern	int	iostr;		/* output stream 1 enabled */
extern	int	iobufm;		/* buffer mode */
void	ioinit();
void	ioend();
void	ioputc();
void	ioputs();
void	ionum();
void	ioflush();
void	iostat();
void	iosplit();
void	iosetw();
void	ioerase();
void	ioeline();
void	iocursor();
void	iogetcur();
void	iostyle();
int	ioread();
int	iochar();
void	iostr3();
void	io3put();
void	iostr3e();
extern	int	iom3;		/* stream 3 nesting depth */
int	iosave();
int	iorest();
void	iomsg();

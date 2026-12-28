/*
 * pas900 - a Pascal compiler for the Commodore 900 under Coherent 0.7.3.
 *
 * pc translates a Pascal program into C in one pass and hands the C
 * to Coherent's own cc, which makes the l.out.  The language is ISO
 * Pascal with the common Turbo/Free Pascal extensions (strings,
 * Result, exit, inc/dec, else in case ...).  See ../README.md.
 *
 * MIT licence, (c) 2026 Andrew Christison.  See ../LICENSE.
 */
/* How the pieces fit:
 * - pclex.c reads the source and keeps the tables of types and symbols
 * - pcexpr.c turns expressions into C text
 * - pcstmt.c handles declarations and statements, writes the C file and
 * runs cc
 *
 * Everything happens in one pass and no tree is built. A routine of the
 * compiler reads its piece of Pascal and at once writes or returns the C
 * for it. This keeps the compiler small enough for the C900.
 *
 * Names in the C it writes are a letter and a number, so that they cannot
 * clash with C's own names or with each other. Coherent's C looks only at
 * the first few characters of a name.
 * - G5 a variable of the program, P5 a routine, T5 a type, S5 a record
 * - struct F5 the frame of routine P5: its parameters and variables
 * - in a frame, v7 is a variable, r5 the result and u5 the frame of the
 * routine around this one
 * - f5 a field of a record
 * - a5 a parameter as it arrives, before it is copied to the frame
 * - L1, C1, W1 temporaries of for, case and with
 *
 * C has no nested routines. Pascal's can use the variables of the routines
 * around them. That is why the variables are in a struct: a pointer to it
 * is handed to each inner routine.
 */
#include <stdio.h>

/* ---- limits (sized for Coherent's 64 KB data segment) ---- */
#define MAXSYM	400		/* symbols in scope at once */
#define NAMEPOOL 6000		/* bytes of identifier text */
#define MAXTYPE	300  /* types, the unnamed ones too */
#define ARENA	6000		/* expression text */
#define MAXLEV	12		/* procedure nesting */
#define MAXPAR	300		/* parameter list entries */
#define MAXFLD	300		/* record fields */
#define MAXWITH	8  /* with statements inside each other */
#define MAXIN	4		/* "in" tests inside each other */
#define IDLEN	40  /* characters of a name that count */
#define STRMAX	255  /* longest string */

/* ---- tokens ---- */
#define T_EOF	0  /* end of the source */
#define T_ID	1  /* a name, in tokstr */
#define T_INT	2  /* whole number, in tokint */
#define T_REAL	3  /* real number, as text in tokstr */
#define T_STR	4  /* string, in tokstr with toklen */
/* punctuation: single chars use their ASCII code; these are two-char */
#define T_ASSIGN 200	/* := */
#define T_LE	201  /* <= */
#define T_GE	202  /* >= */
#define T_NE	203  /* <> */
#define T_DOTDOT 204  /* .. */
/* keywords */
#define K_AND	300
#define K_ARRAY	301
#define K_BEGIN	302
#define K_CASE	303
#define K_CONST	304
#define K_DIV	305
#define K_DO	306
#define K_DOWNTO 307
#define K_ELSE	308
#define K_END	309
#define K_FILE	310
#define K_FOR	311
#define K_FUNCTION 312
#define K_GOTO	313
#define K_IF	314
#define K_IN	315
#define K_LABEL	316
#define K_MOD	317
#define K_NIL	318
#define K_NOT	319
#define K_OF	320
#define K_OR	321
#define K_PACKED 322
#define K_PROCEDURE 323
#define K_PROGRAM 324
#define K_RECORD 325
#define K_REPEAT 326
#define K_SET	327
#define K_THEN	328
#define K_TO	329
#define K_TYPE	330
#define K_UNTIL	331
#define K_VAR	332
#define K_WHILE	333
#define K_WITH	334
#define K_XOR	335
#define K_SHL	336
#define K_SHR	337
#define K_FORWARD 338
#define K_OTHERWISE 339
#define K_STRING 340

/* ---- types ---- */
#define TY_INT	1	/* integer: 16-bit (short) */
#define TY_LONG	2	/* longint: 32-bit */
#define TY_CHAR	3
#define TY_BOOL	4
#define TY_REAL	5	/* double */
#define TY_STR	6	/* shortstring, len byte + chars */
#define TY_ENUM	7  /* (red, green, blue) */
#define TY_SUBR	8	/* subrange of base */
#define TY_ARRAY 9
#define TY_REC	10
#define TY_PTR	11
#define TY_SET	12
#define TY_TEXT	13	/* text file */
#define TY_NIL	14	/* type of nil */
#define TY_VOID	15  /* no value: a procedure */

/* A type is known by its index in types[]. Two types are the same only if
 * their index is, apart from subranges, which count as their base type.
 */
struct type {
	char tkind;
	char temit;		/* typedef written */
	short tbase;		/* subrange base, array element, ptr target, set base */
	short tindex;		/* array index type */
	long tlo, thi;		/* ordinal bounds; string capacity in hi */
	short tfld0, tnfld;	/* record fields: symbol range */
	short tptr;		/* forward pointer: name offset in pool, -1 done */
	short tcid;		/* C typedef number (T<cid>) */
};

/* ---- symbols ---- */
#define S_CONST	1  /* constant, or a value of an enum */
#define S_TYPE	2
#define S_VAR	3	/* variable or value parameter */
#define S_VARP	4	/* var parameter (a pointer in C) */
#define S_PROC	5
#define S_FUNC	6
#define S_FIELD	7
#define S_LABEL	8  /* label of a goto */
#define S_STD	9	/* builtin procedure / function */
#define S_PROG	10  /* not used */

struct sym {
	short sname;		/* offset in namepool */
	char skind;
	char slev;		/* 0 = program level */
	short stype;
	short scid;		/* C name number */
	long sival;		/* const value / builtin code / label number */
	short spar0, snpar;	/* procs: parameter list */
	char sfwd;		/* declared forward, body not yet seen */
	char sconst;		/* S_CONST: 0 ordinal, 1 real, 2 string */
	short ssval;		/* S_CONST real/string: text offset in namepool */
};

/* Parameters are kept apart from the symbols, because a call must still
 * know them when the routine's own scope is gone.
 */
struct param {
	short ptype;
	char pbyref;
	short pname;		/* namepool offset */
};

/* an expression: C text plus Pascal type */
struct expr {
	char *s;		/* C text (in the arena) */
	short etype;
	char econst;		/* ordinal constant with value v */
	char lval;		/* designator (can be assigned, passed by var) */
	long v;
};

/* ---- globals (pclex.c) ---- */
extern struct type types[];
extern struct sym syms[];
extern struct param pars[];
extern struct sym flds[];
extern int ntypes, nsyms, npars, nflds;
extern int scopebase[];
extern char namepool[];
extern int tok;  /* the current token */
extern char tokstr[];  /* its text, names in small letters */
extern int toklen;  /* length of a string */
extern long tokint;  /* value of a whole number */
extern int lineno;
extern FILE *out;  /* the C file being written */
extern int level;  /* 0 in the program, 1 in a routine... */
extern int cidseq;  /* next number for a C name */
extern int t_int, t_long, t_char, t_bool, t_real, t_str, t_text, t_nil, t_void;  /* index of the built-in types */
extern int curfunc[];		/* symbol of the routine at each level */

/* functions that return non-int */
char *aalloc();
char *cat2();
char *cat3();
char *cat4();
char *cat5();
char *nm_();
char *lnm();
char *intarg();
/* K&R has no prototypes: an int passed where a long is expected breaks
   on Coherent (16-bit int), so these widen their argument */
#define nm(v)		nm_((long)(v))
#define setconst(e, v, t)	setconst_(e, (long)(v), t)
char *ctype();
long constord();
char *castto();
char *pstrlit();
char *labelname();
char *partype();
char *rettype();
char *frameat();
char *varref();
char *resref();
char *strof();
char *convert();
char *linkarg();
char *callargs();
char *cname();
char *tokname();
long ordlo();
long ordhi();

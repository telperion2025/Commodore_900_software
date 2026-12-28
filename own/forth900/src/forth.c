/*
 * forth900 - a Forth for the Commodore 900 under Coherent 0.7.3.
 *
 * A Forth-83 flavoured, indirect-threaded Forth in K&R C, built by
 * Coherent's own cc.  It grew out of SYNTON 80 (cpm_workstation,
 * forth/synton80.asm): the same word set is here, plus the parts of
 * the Forth-83 / ANS core that SYNTON left for later (DOES>, +LOOP,
 * LEAVE, pictured numbers, base-aware output, ' EXECUTE, FORGET,
 * WORDS, INCLUDE ...).
 *
 * Model
 *   - 16-bit cells, two's complement, little-endian in memory.
 *   - One flat memory array mem[] holds the dictionary, the terminal
 *     input buffer, PAD and the user variables.  Addresses are offsets
 *     into mem[], so @ and ! can never touch the C program itself.
 *   - Separate data and return stacks (C arrays), checked for
 *     underflow and overflow.
 *   - Header: [link 2][flags|len 1][name len][pad to even]
 *             [code 2][param 2][body ...]
 *     xt = address of the code cell; the param cell holds the DOES>
 *     thread for CREATE ... DOES> words.
 *   - Names are matched without regard to case.
 *
 * MIT licence, (c) 2026 Andrew Christison.  See ../LICENSE.
 */
#include <stdio.h>
#include <setjmp.h>

#define MEMSZ	30000		/* bytes of Forth memory */
#define DSZ	128		/* data stack cells */
#define RSZ	128		/* return stack cells */
#define TIBSZ	132		/* terminal input buffer */
#define NAMEMAX	31
#define MAXINC	6		/* INCLUDE nesting */

typedef short cell;

/* memory map (byte offsets in mem[]) */
#define A_STATE	0  /* 0 interpreting, -1 compiling */
#define A_BASE	2  /* number base */
#define A_TOIN	4  /* >IN: next character in TIB */
#define A_NTIB	6  /* #TIB: characters in TIB */
#define A_DP	8  /* first free byte of the dictionary */
#define A_LATEST 10  /* link field of the newest word */
#define A_SPAN	12  /* characters read by ACCEPT */
#define A_HLD	14  /* start of the number being built */
#define A_TBUF	16		/* [xt][halt] for execute() */
#define A_TIB	24
#define A_PAD	(A_TIB + TIBSZ)		/* word buffer / pictured numbers */
#define A_HOLD	(A_PAD + 80)		/* end of the pictured-number area */
#define A_SBUF	(A_HOLD + 2)		/* S" buffer when interpreting */
#define A_DICT	(A_SBUF + 82)  /* the dictionary starts here */

unsigned char mem[MEMSZ];
cell ds[DSZ], rs[RSZ];
int sp, rp;			/* number of items on each stack */
unsigned ip;			/* interpretation pointer */
jmp_buf errjmp;  /* where err() goes back to */
FILE *infile[MAXINC + 1];	/* infile[0] = stdin */
int incdepth;  /* how deep in INCLUDE files */
int interactive;  /* 1 when typing at a terminal */
unsigned seed = 12345;
int quiet;  /* -q: no greeting */
unsigned fence;			/* FORGET may not go below this */
unsigned x_does_, x_leave_;  /* xts of the hidden words */
char abuf[64];			/* ABORT" message */

/* ---- memory access (byte-wise: no alignment traps on the Z8000) ---- */
/* Read a cell, signed and unsigned. The low byte comes first. */
#define GET(a)	((cell)(mem[(a)] | (mem[(a)+1] << 8)))
/* zero-extend a 16-bit value to unsigned long (Coherent cc reads 0xFFFF
   as the int -1, so "x & 0xFFFF" does not do it there) */
#define UL(x)	((unsigned long)((long)(x) & 0xFFFFL))
#define UGET(a)	((unsigned)(mem[(a)] | (mem[(a)+1] << 8)))

/* Store a cell. */
put(a, v)
unsigned a; int v;
{
	mem[a] = v & 255;
	mem[a+1] = (v >> 8) & 255;
}

/* ---- errors ---- */
char *errmsg;

/* Report an error: back to the main loop, which prints the message and
 * clears the stacks. A null message only does the clearing.
 */
err(m)
char *m;
{
	errmsg = m;
	longjmp(errjmp, 1);
}

/* Is the range of n bytes from a inside the memory? In long arithmetic,
 * because a + n can be more than 16 bits.
 */
chk(a, n)
unsigned a, n;
{
	if ((long)a + (long)n > (long)MEMSZ)
		err("address out of range");
}

/* ---- stacks ---- */
/* Put a value on the data stack. ds[sp-1] is the top item. */
push(v)
int v;
{
	if (sp >= DSZ) err("stack overflow");
	ds[sp++] = v;
}

/* Take the top item off. */
cell pop()
{
	if (sp <= 0) err("stack empty");
	return ds[--sp];
}

/* The same for the return stack. */
rpush(v)
int v;
{
	if (rp >= RSZ) err("return stack overflow");
	rs[rp++] = v;
}

cell rpop()
{
	if (rp <= 0) err("return stack empty");
	return rs[--rp];
}

/* Check that n items are there, for words that work on the stack in place. */
need(n)
int n;
{
	if (sp < n) err("stack empty");
}

/* ---- dictionary ---- */
/* The next free address of the dictionary. */
unsigned here() { return UGET(A_DP); }

/* Reserve n bytes (or give them back, if negative). The last 64 bytes stay
 * free.
 */
allot(n)
int n;
{
	long h;
	h = (long)here() + n;
	if (h > (long)MEMSZ - 64 || h < (long)A_DICT) err("dictionary full");
	put(A_DP, (int)h);
}

/* Append a cell to the dictionary. */
comma(v)
int v;
{
	unsigned h;
	h = here();
	allot(2);
	put(h, v);
}

/* Append a byte. */
ccomma(v)
int v;
{
	unsigned h;
	h = here();
	allot(1);
	mem[h] = v;
}

/* Cells begin at even addresses. */
align()
{
	if (here() & 1) ccomma(0);
}

/* A letter in lower case. */
lower(c)
int c;
{
	return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

/* names[] is counted: n[0] = length */
nameeq(a, s, n)
unsigned a; char *s; int n;
{
	int i;
	if ((mem[a] & 31) != n) return 0;
	for (i = 0; i < n; i++)
		if (lower(mem[a + 1 + i]) != lower(s[i])) return 0;
	return 1;
}

#define F_IMM	0x80  /* runs even while compiling */
#define F_HIDE	0x40  /* not found: still being defined */

/* name field address -> xt */
unsigned nfa2xt(nfa)
unsigned nfa;
{
	unsigned a;
	a = nfa + 1 + (mem[nfa] & 31);
	if (a & 1) a++;
	return a;
}

/* find s[0..n-1]; returns nfa or 0 */
unsigned find(s, n)
char *s; int n;
{
	unsigned lk;
	lk = UGET(A_LATEST);
	while (lk) {
		if (!(mem[lk + 2] & F_HIDE) && nameeq(lk + 2, s, n))
			return lk + 2;
		lk = UGET(lk);
	}
	return 0;
}

/* xt -> nfa (walk the chain); 0 if none */
unsigned xt2nfa(xt)
unsigned xt;
{
	unsigned lk;
	lk = UGET(A_LATEST);
	while (lk) {
		if (nfa2xt(lk + 2) == xt) return lk + 2;
		lk = UGET(lk);
	}
	return 0;
}

/* lay down a header; returns xt (code + param cells allotted) */
unsigned header(s, n, code)
char *s; int n, code;
{
	unsigned link, nfa;
	int i;
	if (n < 1) err("name expected");
	if (n > NAMEMAX) n = NAMEMAX;
	align();
	link = here();
	comma(UGET(A_LATEST));
	nfa = here();
	ccomma(n);
	for (i = 0; i < n; i++) ccomma(s[i]);
	align();
	put(A_LATEST, link);
	comma(code);
	comma(0);
	return nfa2xt(nfa);
}

/* ---- primitives ---- */
enum {
	/* The first group is what the code cell of a defined word holds (DOCOL for
	 * a colon word, DOVAR, DOCON, DODOES) or is laid down by the compiler. The
	 * rest are the words of the language, in the order of the cases below.
	 */
	P_DOCOL, P_DOVAR, P_DOCON, P_DODOES, P_EXIT, P_LIT, P_BRANCH,
	P_0BRANCH, P_DO, P_QDO, P_LOOP, P_PLOOP, P_DOTQ, P_SQ, P_ABORTQ,
	P_HALT,
	P_DUP, P_DROP, P_SWAP, P_OVER, P_ROT, P_MROT, P_NIP, P_TUCK,
	P_QDUP, P_PICK, P_ROLL, P_DEPTH, P_2DUP, P_2DROP, P_2SWAP, P_2OVER,
	P_TOR, P_RFROM, P_RAT, P_I, P_J, P_LEAVE, P_UNLOOP,
	P_ADD, P_SUB, P_MUL, P_DIV, P_MOD, P_DIVMOD, P_STARSLASH,
	P_SSMOD, P_NEGATE, P_ABS, P_MIN, P_MAX, P_SGN, P_1ADD, P_1SUB,
	P_2ADD, P_2SUB, P_2MUL, P_2DIV, P_UMUL, P_UMDIVMOD, P_LSHIFT,
	P_RSHIFT,
	P_EQ, P_NE, P_LT, P_GT, P_ULT, P_UGT, P_0EQ, P_0LT, P_0GT, P_0NE,
	P_AND, P_OR, P_XOR, P_INVERT, P_WITHIN,
	P_FETCH, P_STORE, P_CFETCH, P_CSTORE, P_PSTORE, P_2FETCH, P_2STORE,
	P_HERE, P_COMMA, P_CCOMMA, P_ALLOT, P_CELLS, P_CELLP, P_FILL,
	P_CMOVE, P_CMOVEUP, P_MOVE, P_COUNT, P_ALIGN,
	P_EMIT, P_KEY, P_CR, P_SPACE, P_SPACES, P_DOT, P_UDOT, P_DOTR,
	P_UDOTR, P_TYPE, P_ACCEPT, P_DOTS,
	P_LBHASH, P_HASH, P_HASHS, P_HASHG, P_HOLD, P_SIGN,
	P_COLON, P_SEMI, P_IF, P_ELSE, P_THEN, P_BEGIN, P_UNTIL, P_AGAIN,
	P_WHILE, P_REPEAT, P_CDO, P_CQDO, P_CLOOP, P_CPLOOP, P_CLEAVE,
	P_PAREN, P_BSLASH, P_CDOTQ, P_DOTP, P_CSQ, P_CABORTQ,
	P_VARIABLE, P_CONSTANT, P_CREATE, P_DOES, P_IMMEDIATE,
	P_LBRAC, P_RBRAC, P_LITERAL, P_TICK, P_BTICK, P_EXECUTE, P_FIND,
	P_WORD, P_CHAR, P_BCHAR, P_RECURSE, P_POSTPONE, P_EXITW,
	P_ABORT, P_QUIT, P_FORGET, P_WORDS, P_BYE, P_INCLUDE, P_SYSTEM,
	P_RANDOM, P_DUMP, P_TONUMBER, P_DECIMAL, P_HEX, P_EVALUATE,
	P_TOBODY, P_DOTNAME, P_DOESRT,
	NPRIM
};

struct pdef {
	char *name;
	int code;
	int imm;
};

/* Name, code, and 1 if the word is immediate. Two names may share a code. */
struct pdef ptab[] = {
	"EXIT", P_EXITW, 1,
	"DUP", P_DUP, 0, "DROP", P_DROP, 0, "SWAP", P_SWAP, 0,
	"OVER", P_OVER, 0, "ROT", P_ROT, 0, "-ROT", P_MROT, 0,
	"NIP", P_NIP, 0, "TUCK", P_TUCK, 0, "?DUP", P_QDUP, 0,
	"PICK", P_PICK, 0, "ROLL", P_ROLL, 0, "DEPTH", P_DEPTH, 0,
	"2DUP", P_2DUP, 0, "2DROP", P_2DROP, 0, "2SWAP", P_2SWAP, 0,
	"2OVER", P_2OVER, 0,
	">R", P_TOR, 0, "R>", P_RFROM, 0, "R@", P_RAT, 0, "I", P_I, 0,
	"J", P_J, 0, "UNLOOP", P_UNLOOP, 0,
	"+", P_ADD, 0, "-", P_SUB, 0, "*", P_MUL, 0, "/", P_DIV, 0,
	"MOD", P_MOD, 0, "/MOD", P_DIVMOD, 0, "*/", P_STARSLASH, 0,
	"*/MOD", P_SSMOD, 0, "NEGATE", P_NEGATE, 0, "ABS", P_ABS, 0,
	"MIN", P_MIN, 0, "MAX", P_MAX, 0, "SGN", P_SGN, 0,
	"1+", P_1ADD, 0, "1-", P_1SUB, 0, "2+", P_2ADD, 0, "2-", P_2SUB, 0,
	"2*", P_2MUL, 0, "2/", P_2DIV, 0, "UM*", P_UMUL, 0,
	"UM/MOD", P_UMDIVMOD, 0, "LSHIFT", P_LSHIFT, 0, "RSHIFT", P_RSHIFT, 0,
	"=", P_EQ, 0, "<>", P_NE, 0, "<", P_LT, 0, ">", P_GT, 0,
	"U<", P_ULT, 0, "U>", P_UGT, 0, "0=", P_0EQ, 0, "NOT", P_0EQ, 0,
	"0<", P_0LT, 0, "0>", P_0GT, 0, "0<>", P_0NE, 0,
	"AND", P_AND, 0, "OR", P_OR, 0, "XOR", P_XOR, 0,
	"INVERT", P_INVERT, 0, "WITHIN", P_WITHIN, 0,
	"@", P_FETCH, 0, "!", P_STORE, 0, "C@", P_CFETCH, 0, "C!", P_CSTORE, 0,
	"+!", P_PSTORE, 0, "2@", P_2FETCH, 0, "2!", P_2STORE, 0,
	"HERE", P_HERE, 0, ",", P_COMMA, 0, "C,", P_CCOMMA, 0,
	"ALLOT", P_ALLOT, 0, "CELLS", P_CELLS, 0, "CELL+", P_CELLP, 0,
	"FILL", P_FILL, 0, "CMOVE", P_CMOVE, 0, "CMOVE>", P_CMOVEUP, 0,
	"MOVE", P_MOVE, 0, "COUNT", P_COUNT, 0, "ALIGN", P_ALIGN, 0,
	"EMIT", P_EMIT, 0, "KEY", P_KEY, 0, "CR", P_CR, 0,
	"SPACE", P_SPACE, 0, "SPACES", P_SPACES, 0, ".", P_DOT, 0,
	"U.", P_UDOT, 0, ".R", P_DOTR, 0, "U.R", P_UDOTR, 0,
	"TYPE", P_TYPE, 0, "ACCEPT", P_ACCEPT, 0, ".S", P_DOTS, 0,
	"<#", P_LBHASH, 0, "#", P_HASH, 0, "#S", P_HASHS, 0, "#>", P_HASHG, 0,
	"HOLD", P_HOLD, 0, "SIGN", P_SIGN, 0,
	":", P_COLON, 0, ";", P_SEMI, 1, "IF", P_IF, 1, "ELSE", P_ELSE, 1,
	"THEN", P_THEN, 1, "BEGIN", P_BEGIN, 1, "UNTIL", P_UNTIL, 1,
	"AGAIN", P_AGAIN, 1, "WHILE", P_WHILE, 1, "REPEAT", P_REPEAT, 1,
	"DO", P_CDO, 1, "?DO", P_CQDO, 1, "LOOP", P_CLOOP, 1,
	"+LOOP", P_CPLOOP, 1, "LEAVE", P_CLEAVE, 1,
	"(", P_PAREN, 1, "\\", P_BSLASH, 1, ".\"", P_CDOTQ, 1,
	".(", P_DOTP, 1, "S\"", P_CSQ, 1, "ABORT\"", P_CABORTQ, 1,
	"VARIABLE", P_VARIABLE, 0, "CONSTANT", P_CONSTANT, 0,
	"CREATE", P_CREATE, 0, "DOES>", P_DOES, 1, "IMMEDIATE", P_IMMEDIATE, 0,
	"[", P_LBRAC, 1, "]", P_RBRAC, 0, "LITERAL", P_LITERAL, 1,
	"'", P_TICK, 0, "[']", P_BTICK, 1, "EXECUTE", P_EXECUTE, 0,
	"FIND", P_FIND, 0, "WORD", P_WORD, 0, "CHAR", P_CHAR, 0,
	"[CHAR]", P_BCHAR, 1, "RECURSE", P_RECURSE, 1,
	"POSTPONE", P_POSTPONE, 1, "[COMPILE]", P_POSTPONE, 1,
	"ABORT", P_ABORT, 0, "QUIT", P_QUIT, 0, "FORGET", P_FORGET, 0,
	"WORDS", P_WORDS, 0, "BYE", P_BYE, 0, "INCLUDE", P_INCLUDE, 0,
	"SYSTEM", P_SYSTEM, 0, "RANDOM", P_RANDOM, 0, "DUMP", P_DUMP, 0,
	">NUMBER", P_TONUMBER, 0, "DECIMAL", P_DECIMAL, 0, "HEX", P_HEX, 0,
	"EVALUATE", P_EVALUATE, 0, ">BODY", P_TOBODY, 0, ".NAME", P_DOTNAME, 0,
	0, 0, 0
};

/* xts of the hidden runtime words, filled in at startup */
unsigned x_exit, x_lit, x_branch, x_0branch, x_do, x_qdo, x_loop,
	x_ploop, x_dotq, x_sq, x_abortq, x_halt;

/* control-flow tags on the data stack while compiling */
/* Each opening word leaves its address and tag; the closing word checks the
 * tag, so that wrongly nested structures are reported.
 */
#define T_IF	0x7101
#define T_BEGIN	0x7102
#define T_DO	0x7103
#define T_COLON	0x7104
#define T_WHILE	0x7105

/* ---- output ---- */
/* Print a character. */
emit(c)
int c;
{
	putchar(c);
}

/* Print n characters from address a. */
type(a, n)
unsigned a; int n;
{
	if (n < 0) return;
	chk(a, n);
	while (n-- > 0) putchar(mem[a++]);
}

/* pictured numeric output: digits grow down from A_HOLD */
holdc(c)
int c;
{
	unsigned h;
	h = UGET(A_HLD) - 1;
	if (h < A_PAD) err("pictured number too long");
	put(A_HLD, h);
	mem[h] = c;
}

unsigned long udiv;		/* scratch for # */

/* Take the last digit off udiv and put it in front of the number. */
hashdigit()
{
	unsigned b;
	int d;
	b = UGET(A_BASE);
	if (b < 2 || b > 36) err("bad BASE");
	d = udiv % b;
	udiv = udiv / b;
	holdc(d < 10 ? '0' + d : 'A' + d - 10);
}

/* format n (signed if sgn) into the hold area; returns length, addr in *ap */
fmtnum(n, sgn, ap)
int n, sgn; unsigned *ap;
{
	int neg;
	neg = 0;
	if (sgn && (cell)n < 0) {
		neg = 1;
		udiv = (unsigned long)(-(long)(cell)n);
	} else
		udiv = UL(n);
	put(A_HLD, A_HOLD);
	do hashdigit(); while (udiv);
	if (neg) holdc('-');
	*ap = UGET(A_HLD);
	return A_HOLD - *ap;
}

/* Print n in a field of the given width. */
printnum(n, sgn, width)
int n, sgn, width;
{
	unsigned a;
	int len;
	len = fmtnum(n, sgn, &a);
	while (width-- > len) putchar(' ');
	type(a, len);
}

/* ---- input ---- */
/* read a line from the current source into TIB; 0 at end of file */
refill()
{
	FILE *f;
	int c, n;
	f = infile[incdepth];
	if (incdepth == 0 && interactive) fflush(stdout);
	n = 0;
	for (;;) {
		c = getc(f);
		if (c == EOF) {
			if (n == 0) return 0;
			break;
		}
		if (c == '\n') break;
		if (c == '\r') continue;
		if (c == '\t') c = ' ';
		if (n < TIBSZ) mem[A_TIB + n++] = c;
	}
	put(A_NTIB, n);
	put(A_TOIN, 0);
	return 1;
}

/* parse the next word delimited by blanks (or by delim if not blank);
   returns length, start address in *ap */
parse(delim, ap)
int delim; unsigned *ap;
{
	unsigned in, n;
	in = UGET(A_TOIN);
	n = UGET(A_NTIB);
	if (delim == ' ')
		while (in < n && mem[A_TIB + in] <= ' ') in++;
	*ap = A_TIB + in;
	while (in < n) {
		if (delim == ' ' ? mem[A_TIB + in] <= ' ' : mem[A_TIB + in] == delim)
			break;
		in++;
	}
	put(A_TOIN, in < n ? in + 1 : in);
	return A_TIB + in - *ap;
}

char wbuf[NAMEMAX + 2];

/* next blank-delimited word into wbuf; returns length (0 = end of line) */
nextword()
{
	unsigned a;
	int n, i;
	n = parse(' ', &a);
	if (n > NAMEMAX) n = NAMEMAX;
	for (i = 0; i < n; i++) wbuf[i] = mem[a + i];
	wbuf[n] = 0;
	return n;
}

needword()
{
	int n;
	n = nextword();
	if (n == 0) err("name expected");
	return n;
}

/* number conversion in BASE; returns 1 and the value in *vp */
number(s, n, vp)
char *s; int n; int *vp;
{
	int neg, i, d, c;
	unsigned b;
	long v;
	b = UGET(A_BASE);
	neg = 0;
	i = 0;
	/* 'c' is the code of the character c. $ # and % set the base for one
	 * number.
	 */
	if (n == 3 && s[0] == '\'' && s[2] == '\'') {
		*vp = s[1];
		return 1;
	}
	if (i < n && s[i] == '$') { b = 16; i++; }
	else if (i < n && s[i] == '#') { b = 10; i++; }
	else if (i < n && s[i] == '%') { b = 2; i++; }
	if (i < n && s[i] == '-') { neg = 1; i++; }
	if (i >= n) return 0;
	v = 0;
	for (; i < n; i++) {
		c = lower(s[i]);
		if (c >= '0' && c <= '9') d = c - '0';
		else if (c >= 'a' && c <= 'z') d = c - 'a' + 10;
		else return 0;
		if (d >= b) return 0;
		v = v * b + d;
		v &= 0xFFFFL;
	}
	if (neg) v = -v;
	*vp = (cell)v;
	return 1;
}

/* ---- the inner interpreter ---- */
#define STATE	GET(A_STATE)

/* Append a word to the definition being compiled. */
compile(xt)
unsigned xt;
{
	comma(xt);
}

/* run xt to completion */
execute(xt)
unsigned xt;
{
	unsigned saveip, w, a, b;
	int t, n, x, y, z, i;
	long l, m;
	unsigned long ul;

	/* A two-cell thread in mem[]: the word itself and then (HALT), which ends
	 * the loop. So a word can be run from C, even within another one.
	 */
	saveip = ip;
	put(A_TBUF, xt);
	put(A_TBUF + 2, x_halt);
	ip = A_TBUF;
	for (;;) {
		w = UGET(ip);
		ip += 2;
	dispatch:
		if (w >= MEMSZ - 4) err("bad execution token");
		/* w = the xt of the word. Its code cell says what to do, and ip already
		 * points to the next cell of the thread.
		 */
		switch (UGET(w)) {
		/* A colon word: remember where we were and go on in its body. */
		case P_DOCOL:
			rpush(ip);
			ip = w + 4;
			break;
		case P_DOVAR:
			push(w + 4);
			break;
		case P_DOCON:
			push(GET(w + 4));
			break;
		/* Push the address of the data, then run the thread after DOES>. */
		case P_DODOES:
			push(w + 4);
			rpush(ip);
			ip = UGET(w + 2);
			break;
		case P_EXIT:
			ip = rpop();
			break;
		case P_HALT:
			ip = saveip;
			return;
		case P_LIT:  /* the number is in the next cell */
			push(GET(ip));
			ip += 2;
			break;
		case P_BRANCH:  /* so is the target of a branch */
			ip = UGET(ip);
			break;
		case P_0BRANCH:
			if (pop() == 0) ip = UGET(ip);
			else ip += 2;
			break;
		case P_QDO:
			need(2);
			if (ds[sp-1] == ds[sp-2]) {
				sp -= 2;
				ip = UGET(ip);
				break;
			}
			/* fall into DO */
		case P_DO:
			x = pop();	/* index */
			y = pop();	/* limit */
			rpush(UGET(ip));	/* leave address */
			rpush(y);
			rpush(x);
			ip += 2;
			break;
		/* A loop keeps three cells on the return stack: the address after the
		 * loop, the limit and the index. The end is reached when index = limit.
		 */
		case P_LOOP:
			if (rp < 3) err("LOOP without DO");
			rs[rp-1]++;
			if (rs[rp-1] == rs[rp-2]) {
				rp -= 3;
				ip += 2;
			} else
				ip = UGET(ip);
			break;
		case P_PLOOP:
			if (rp < 3) err("+LOOP without DO");
			n = pop();
			/* crossed the boundary between limit-1 and limit? */
			x = (cell)(rs[rp-1] - rs[rp-2]);
			y = (cell)(x + n);
			rs[rp-1] += n;
			if ((n >= 0 && x < 0 && y >= 0) || (n < 0 && x >= 0 && y < 0)) {
				rp -= 3;
				ip += 2;
			} else
				ip = UGET(ip);
			break;
		/* The text is in the thread, after its length; ip moves past it to the
		 * next even address.
		 */
		case P_DOTQ:
			n = mem[ip];
			type(ip + 1, n);
			ip = (ip + 2 + n) & ~1;
			break;
		case P_SQ:
			n = mem[ip];
			push(ip + 1);
			push(n);
			ip = (ip + 2 + n) & ~1;
			break;
		case P_ABORTQ:
			n = mem[ip];
			a = ip + 1;
			ip = (ip + 2 + n) & ~1;
			if (pop()) {
				if (n > 62) n = 62;
				for (i = 0; i < n; i++) abuf[i] = mem[a + i];
				abuf[n] = 0;
				err(abuf);
			}
			break;

		/* stack */
		case P_DUP: need(1); push(ds[sp-1]); break;
		case P_DROP: pop(); break;
		case P_SWAP: need(2); t = ds[sp-1]; ds[sp-1] = ds[sp-2]; ds[sp-2] = t; break;
		case P_OVER: need(2); push(ds[sp-2]); break;
		case P_ROT: need(3); t = ds[sp-3]; ds[sp-3] = ds[sp-2];
			ds[sp-2] = ds[sp-1]; ds[sp-1] = t; break;
		case P_MROT: need(3); t = ds[sp-1]; ds[sp-1] = ds[sp-2];
			ds[sp-2] = ds[sp-3]; ds[sp-3] = t; break;
		case P_NIP: need(2); ds[sp-2] = ds[sp-1]; sp--; break;
		case P_TUCK: need(2); t = ds[sp-1]; ds[sp-1] = ds[sp-2];
			ds[sp-2] = t; push(t); break;
		case P_QDUP: need(1); if (ds[sp-1]) push(ds[sp-1]); break;
		case P_PICK: n = pop(); if (n < 0) err("bad PICK"); need(n + 1);
			push(ds[sp-1-n]); break;
		case P_ROLL: n = pop(); if (n < 0) err("bad ROLL"); need(n + 1);
			t = ds[sp-1-n];
			for (i = sp-1-n; i < sp-1; i++) ds[i] = ds[i+1];
			ds[sp-1] = t; break;
		case P_DEPTH: push(sp); break;
		case P_2DUP: need(2); push(ds[sp-2]); push(ds[sp-2]); break;
		case P_2DROP: need(2); sp -= 2; break;
		case P_2SWAP: need(4);
			t = ds[sp-1]; ds[sp-1] = ds[sp-3]; ds[sp-3] = t;
			t = ds[sp-2]; ds[sp-2] = ds[sp-4]; ds[sp-4] = t; break;
		case P_2OVER: need(4); push(ds[sp-4]); push(ds[sp-4]); break;
		case P_TOR: rpush(pop()); break;
		case P_RFROM: push(rpop()); break;
		case P_RAT: if (rp < 1) err("return stack empty"); push(rs[rp-1]); break;
		case P_I: if (rp < 1) err("I outside DO"); push(rs[rp-1]); break;
		case P_J: if (rp < 4) err("J outside DO"); push(rs[rp-4]); break;
		case P_LEAVE:
			if (rp < 3) err("LEAVE outside DO");
			ip = (unsigned short)rs[rp-3];
			rp -= 3;
			break;
		case P_UNLOOP: if (rp < 3) err("UNLOOP outside DO"); rp -= 3; break;

		/* arithmetic */
		case P_ADD: y = pop(); x = pop(); push(x + y); break;
		case P_SUB: y = pop(); x = pop(); push(x - y); break;
		case P_MUL: y = pop(); x = pop(); push((int)((long)x * y)); break;
		case P_DIV: y = pop(); x = pop(); if (!y) err("division by zero");
			push((int)((long)x / y)); break;
		case P_MOD: y = pop(); x = pop(); if (!y) err("division by zero");
			push((int)((long)x % y)); break;
		case P_DIVMOD: y = pop(); x = pop(); if (!y) err("division by zero");
			push((int)((long)x % y)); push((int)((long)x / y)); break;
		case P_STARSLASH: z = pop(); y = pop(); x = pop();
			if (!z) err("division by zero");
			push((int)((long)x * y / z)); break;
		case P_SSMOD: z = pop(); y = pop(); x = pop();
			if (!z) err("division by zero");
			l = (long)x * y;
			push((int)(l % z)); push((int)(l / z)); break;
		case P_NEGATE: need(1); ds[sp-1] = -ds[sp-1]; break;
		case P_ABS: need(1); if (ds[sp-1] < 0) ds[sp-1] = -ds[sp-1]; break;
		case P_MIN: y = pop(); x = pop(); push(x < y ? x : y); break;
		case P_MAX: y = pop(); x = pop(); push(x > y ? x : y); break;
		case P_SGN: x = pop(); push(x > 0 ? 1 : x < 0 ? -1 : 0); break;
		case P_1ADD: need(1); ds[sp-1]++; break;
		case P_1SUB: need(1); ds[sp-1]--; break;
		case P_2ADD: need(1); ds[sp-1] += 2; break;
		case P_2SUB: need(1); ds[sp-1] -= 2; break;
		case P_2MUL: need(1); ds[sp-1] <<= 1; break;
		case P_2DIV: need(1); ds[sp-1] >>= 1; break;
		case P_UMUL:	/* u1 u2 -- ud (low high) */
			b = pop() & 0xFFFF; a = pop() & 0xFFFF;
			ul = UL(a) * UL(b);
			push((int)(ul & 0xFFFF)); push((int)((ul >> 16) & 0xFFFF)); break;
		case P_UMDIVMOD: /* ud u -- rem quot */
			b = pop() & 0xFFFF;
			y = pop(); x = pop();
			if (!b) err("division by zero");
			ul = (UL(y) << 16) | UL(x);
			push((int)(ul % UL(b))); push((int)(ul / UL(b))); break;
		case P_LSHIFT: n = pop(); a = pop() & 0xFFFF;
			push(n >= 16 ? 0 : (int)(a << n)); break;
		case P_RSHIFT: n = pop(); a = pop() & 0xFFFF;
			push(n >= 16 ? 0 : (int)(UL(a) >> n)); break;

		/* comparison and logic (true = -1) */
		case P_EQ: y = pop(); x = pop(); push(x == y ? -1 : 0); break;
		case P_NE: y = pop(); x = pop(); push(x != y ? -1 : 0); break;
		case P_LT: y = pop(); x = pop(); push(x < y ? -1 : 0); break;
		case P_GT: y = pop(); x = pop(); push(x > y ? -1 : 0); break;
		case P_ULT: b = pop() & 0xFFFF; a = pop() & 0xFFFF; push(a < b ? -1 : 0); break;
		case P_UGT: b = pop() & 0xFFFF; a = pop() & 0xFFFF; push(a > b ? -1 : 0); break;
		case P_0EQ: x = pop(); push(x == 0 ? -1 : 0); break;
		case P_0LT: x = pop(); push(x < 0 ? -1 : 0); break;
		case P_0GT: x = pop(); push(x > 0 ? -1 : 0); break;
		case P_0NE: x = pop(); push(x != 0 ? -1 : 0); break;
		case P_AND: y = pop(); x = pop(); push(x & y); break;
		case P_OR: y = pop(); x = pop(); push(x | y); break;
		case P_XOR: y = pop(); x = pop(); push(x ^ y); break;
		case P_INVERT: need(1); ds[sp-1] = ~ds[sp-1]; break;
		case P_WITHIN:	/* n lo hi -- flag : lo <= n < hi (unsigned trick) */
			z = pop(); y = pop(); x = pop();
			push(((unsigned)((x - y) & 0xFFFF) < (unsigned)((z - y) & 0xFFFF)) ? -1 : 0);
			break;

		/* memory */
		case P_FETCH: a = pop() & 0xFFFF; chk(a, 2); push(GET(a)); break;
		case P_STORE: a = pop() & 0xFFFF; x = pop(); chk(a, 2); put(a, x); break;
		case P_CFETCH: a = pop() & 0xFFFF; chk(a, 1); push(mem[a]); break;
		case P_CSTORE: a = pop() & 0xFFFF; x = pop(); chk(a, 1); mem[a] = x; break;
		case P_PSTORE: a = pop() & 0xFFFF; x = pop(); chk(a, 2);
			put(a, GET(a) + x); break;
		case P_2FETCH: a = pop() & 0xFFFF; chk(a, 4);
			push(GET(a + 2)); push(GET(a)); break;
		case P_2STORE: a = pop() & 0xFFFF; chk(a, 4);
			put(a, pop()); put(a + 2, pop()); break;
		case P_HERE: push(here()); break;
		case P_COMMA: comma(pop()); break;
		case P_CCOMMA: ccomma(pop()); break;
		case P_ALLOT: allot(pop()); break;
		case P_CELLS: need(1); ds[sp-1] *= 2; break;
		case P_CELLP: need(1); ds[sp-1] += 2; break;
		case P_FILL: x = pop(); n = pop(); a = pop() & 0xFFFF;
			if (n > 0) { chk(a, n); while (n--) mem[a++] = x; }
			break;
		case P_CMOVE: n = pop(); b = pop() & 0xFFFF; a = pop() & 0xFFFF;
			if (n > 0) { chk(a, n); chk(b, n); while (n--) mem[b++] = mem[a++]; }
			break;
		case P_CMOVEUP: n = pop(); b = pop() & 0xFFFF; a = pop() & 0xFFFF;
			if (n > 0) { chk(a, n); chk(b, n);
				while (n--) mem[b + n] = mem[a + n]; }
			break;
		/* Copies from the end when the target is higher, so that overlapping
		 * areas are safe.
		 */
		case P_MOVE: n = pop(); b = pop() & 0xFFFF; a = pop() & 0xFFFF;
			if (n > 0) { chk(a, n); chk(b, n);
				if (b > a) while (n--) mem[b + n] = mem[a + n];
				else while (n--) mem[b++] = mem[a++]; }
			break;
		case P_COUNT: a = pop() & 0xFFFF; chk(a, 1); push(a + 1); push(mem[a]); break;
		case P_ALIGN: align(); break;

		/* i/o */
		case P_EMIT: emit(pop()); break;
		case P_KEY: fflush(stdout); x = getc(infile[0]);  /* 4 stands for end of file */
			push(x == EOF ? 4 : x); break;
		case P_CR: putchar('\n'); break;
		case P_SPACE: putchar(' '); break;
		case P_SPACES: n = pop(); while (n-- > 0) putchar(' '); break;
		case P_DOT: printnum(pop(), 1, 0); putchar(' '); break;
		case P_UDOT: printnum(pop(), 0, 0); putchar(' '); break;
		case P_DOTR: n = pop(); printnum(pop(), 1, n); break;
		case P_UDOTR: n = pop(); printnum(pop(), 0, n); break;
		case P_TYPE: n = pop(); a = pop() & 0xFFFF; type(a, n); break;
		case P_ACCEPT:	/* addr n -- n' */
			n = pop(); a = pop() & 0xFFFF;
			if (n > 0) chk(a, n);
			fflush(stdout);
			i = 0;
			for (;;) {
				x = getc(infile[0]);
				if (x == EOF || x == '\n') break;
				if (x == '\r') continue;
				if (i < n) mem[a + i++] = x;
			}
			put(A_SPAN, i);
			push(i);
			break;
		case P_DOTS:
			printf("<%d> ", sp);
			for (i = 0; i < sp; i++) printnum(ds[i], 1, 0), putchar(' ');
			break;
		case P_LBHASH: put(A_HLD, A_HOLD); break;
		case P_HASH:	/* ud -- ud' */
			y = pop(); x = pop();
			udiv = (UL(y) << 16) | UL(x);
			hashdigit();
			push((int)(udiv & 0xFFFF)); push((int)(udiv >> 16));
			break;
		case P_HASHS:
			y = pop(); x = pop();
			udiv = (UL(y) << 16) | UL(x);
			do hashdigit(); while (udiv);
			push(0); push(0);
			break;
		case P_HASHG: pop(); pop(); a = UGET(A_HLD);
			push(a); push(A_HOLD - a); break;
		case P_HOLD: holdc(pop()); break;
		case P_SIGN: if (pop() < 0) holdc('-'); break;

		/* compiler */
		/* The new word is hidden until ; so that its name still means the older
		 * word inside it.
		 */
		case P_COLON:
			n = needword();
			a = header(wbuf, n, P_DOCOL);
			mem[UGET(A_LATEST) + 2] |= F_HIDE;
			put(A_STATE, -1);
			push(a);
			push(T_COLON);
			break;
		case P_SEMI:
			if (pop() != T_COLON) err("unstructured");
			pop();
			compile(x_exit);
			mem[UGET(A_LATEST) + 2] &= ~F_HIDE;
			put(A_STATE, 0);
			break;
		/* A forward branch: leave room for the target and note where it is. ELSE
		 * or THEN fills it in.
		 */
		case P_IF:
			compile(x_0branch);
			push(here()); push(T_IF);
			comma(0);
			break;
		case P_ELSE:
			if (pop() != T_IF) err("unstructured");
			a = pop();
			compile(x_branch);
			push(here()); push(T_IF);
			comma(0);
			put(a, here());
			break;
		case P_THEN:
			if (pop() != T_IF) err("unstructured");
			put(pop(), here());
			break;
		case P_BEGIN:
			push(here()); push(T_BEGIN);
			break;
		case P_UNTIL:
			if (pop() != T_BEGIN) err("unstructured");
			compile(x_0branch); comma(pop());
			break;
		case P_AGAIN:
			if (pop() != T_BEGIN) err("unstructured");
			compile(x_branch); comma(pop());
			break;
		case P_WHILE:
			if (sp < 2 || ds[sp-1] != T_BEGIN) err("unstructured");
			compile(x_0branch);
			push(here()); push(T_WHILE);
			comma(0);
			break;
		case P_REPEAT:
			if (pop() != T_WHILE) err("unstructured");
			a = pop();
			if (pop() != T_BEGIN) err("unstructured");
			compile(x_branch); comma(pop());
			put(a, here());
			break;
		case P_CDO:
		case P_CQDO:
			compile(UGET(w) == P_CDO ? x_do : x_qdo);
			push(here()); push(T_DO);
			comma(0);	/* leave address, patched by LOOP */
			break;
		/* The body starts after the leave address of DO, hence a + 2. */
		case P_CLOOP:
		case P_CPLOOP:
			if (pop() != T_DO) err("unstructured");
			a = pop();
			compile(UGET(w) == P_CLOOP ? x_loop : x_ploop);
			comma(a + 2);
			put(a, here());
			break;
		case P_CLEAVE:
			compile(x_leave_);
			break;
		case P_PAREN: parse(')', &a); break;
		case P_BSLASH: put(A_TOIN, UGET(A_NTIB)); break;
		/* Interpreting: print the text, or keep it in a buffer. Compiling: put it
		 * into the definition.
		 */
		case P_CDOTQ:
		case P_CSQ:
		case P_CABORTQ:
			n = parse('"', &a);
			if (STATE == 0) {
				if (UGET(w) == P_CDOTQ) { type(a, n); break; }
				if (UGET(w) == P_CSQ) {
					if (n > 80) n = 80;
					for (i = 0; i < n; i++) mem[A_SBUF + i] = mem[a + i];
					push(A_SBUF); push(n);
					break;
				}
			}
			compile(UGET(w) == P_CDOTQ ? x_dotq : UGET(w) == P_CSQ ? x_sq : x_abortq);
			if (n > 255) n = 255;
			ccomma(n);
			for (i = 0; i < n; i++) ccomma(mem[a + i]);
			align();
			break;
		case P_DOTP: n = parse(')', &a); type(a, n); break;
		case P_VARIABLE:
			n = needword();
			header(wbuf, n, P_DOVAR);
			comma(0);
			break;
		case P_CONSTANT:
			n = needword();
			x = pop();
			header(wbuf, n, P_DOCON);
			comma(x);
			break;
		case P_CREATE:
			n = needword();
			header(wbuf, n, P_DOVAR);
			break;
		case P_DOES:
			/* compile: (DOES) EXIT, the thread after it is the action */
			compile(x_does_);
			break;
		case P_IMMEDIATE: mem[UGET(A_LATEST) + 2] |= F_IMM; break;
		case P_LBRAC: put(A_STATE, 0); break;
		case P_RBRAC: put(A_STATE, -1); break;
		case P_LITERAL: compile(x_lit); comma(pop()); break;
		case P_TICK:
		case P_BTICK:
			n = needword();
			a = find(wbuf, n);
			if (!a) err(wbuf[0] ? "undefined word" : "name expected");
			if (UGET(w) == P_BTICK) { compile(x_lit); comma(nfa2xt(a)); }
			else push(nfa2xt(a));
			break;
		case P_EXECUTE:
			w = pop() & 0xFFFF;
			goto dispatch;
		case P_FIND:	/* c-addr -- c-addr 0 | xt 1 | xt -1 */
			a = pop() & 0xFFFF; chk(a, 32);
			n = mem[a] & 31;
			for (i = 0; i < n; i++) wbuf[i] = mem[a + 1 + i];
			b = find(wbuf, n);
			if (!b) { push(a); push(0); }
			else { push(nfa2xt(b)); push((mem[b] & F_IMM) ? 1 : -1); }
			break;
		case P_WORD:	/* char -- c-addr */
			x = pop();
			n = parse(x, &a);
			if (n > 79) n = 79;
			for (i = n; i > 0; i--) mem[A_PAD + i] = mem[a + i - 1];
			mem[A_PAD] = n;
			push(A_PAD);
			break;
		case P_CHAR:
		case P_BCHAR:
			n = needword();
			if (UGET(w) == P_BCHAR) { compile(x_lit); comma(wbuf[0]); }
			else push(wbuf[0]);
			break;
		case P_RECURSE:
			if (STATE == 0) err("RECURSE outside :");
			compile(nfa2xt(UGET(A_LATEST) + 2));
			break;
		case P_POSTPONE:
			n = needword();
			a = find(wbuf, n);
			if (!a) err("undefined word");
			if (mem[a] & F_IMM) compile(nfa2xt(a));
			else {	/* compile code that compiles it */
				compile(x_lit); comma(nfa2xt(a));
				compile(nfa2xt(find(",", 1)));
			}
			break;
		case P_EXITW: compile(x_exit); break;
		case P_ABORT: err(0);
		case P_QUIT: sp = 0; err(0);
		/* Give back everything from this word's link field on. */
		case P_FORGET:
			n = needword();
			a = find(wbuf, n);
			if (!a) err("undefined word");
			if (a < fence) err("protected");
			put(A_DP, a - 2);
			put(A_LATEST, UGET(a - 2));
			break;
		case P_WORDS:  /* words starting with ( are hidden */
			b = UGET(A_LATEST);
			i = 0;
			while (b) {
				n = mem[b + 2] & 31;
				if (!(mem[b + 2] & F_HIDE) && mem[b + 3] != '(') {
					if (i + n + 1 > 63) { putchar('\n'); i = 0; }
					type(b + 3, n);
					putchar(' ');
					i += n + 1;
				}
				b = UGET(b);
			}
			putchar('\n');
			break;
		case P_BYE: fflush(stdout); exit(0);
		case P_INCLUDE:
			n = needword();
			include(wbuf);
			break;
		case P_SYSTEM:	/* addr n -- */
			n = pop(); a = pop() & 0xFFFF;
			if (n < 0 || n > 120) err("bad string");
			chk(a, n);
			{
				char cmd[122];
				for (i = 0; i < n; i++) cmd[i] = mem[a + i];
				cmd[n] = 0;
				fflush(stdout);
				system(cmd);
			}
			break;
		case P_RANDOM:	/* n -- 0..n-1 */
			n = pop();
			seed = seed * 25173 + 13849;
			push(n > 0 ? (int)((seed & 0x7FFF) % n) : 0);
			break;
		case P_DUMP:	/* addr n -- */
			n = pop(); a = pop() & 0xFFFF;
			if (n > 0) chk(a, n);
			for (i = 0; i < n; i++) {
				if (i % 8 == 0) printf("\n%04X ", a + i);
				printf(" %02X", mem[a + i]);
			}
			putchar('\n');
			break;
		case P_TONUMBER:	/* ud addr n -- ud' addr' n' */
			n = pop(); a = pop() & 0xFFFF;
			y = pop(); x = pop();
			ul = (UL(y) << 16) | UL(x);
			b = UGET(A_BASE);
			while (n > 0) {
				t = lower(mem[a]);
				if (t >= '0' && t <= '9') t -= '0';
				else if (t >= 'a' && t <= 'z') t -= 'a' - 10;
				else break;
				if (t >= b) break;
				ul = ul * b + t;
				a++; n--;
			}
			push((int)(ul & 0xFFFF)); push((int)(ul >> 16));
			push(a); push(n);
			break;
		case P_DECIMAL: put(A_BASE, 10); break;
		case P_HEX: put(A_BASE, 16); break;
		case P_EVALUATE:
			n = pop(); a = pop() & 0xFFFF;
			evaluate(a, n);
			break;
		case P_TOBODY: need(1); ds[sp-1] += 4; break;
		case P_DOTNAME:
			a = xt2nfa(pop() & 0xFFFF);
			if (a) type(a + 1, mem[a] & 31);
			else printf("?");
			putchar(' ');
			break;
		case P_DOESRT:
			/* (DOES>): the newest word runs the thread after this cell */
			a = nfa2xt(UGET(A_LATEST) + 2);
			put(a, P_DODOES);
			put(a + 2, ip);
			ip = rpop();
			break;
		default:
			err("bad execution token");
		}
	}
}


/* ---- the outer interpreter ---- */
/* Handle the words of the current line. A known word is run, or compiled in
 * compile state unless it is immediate. Anything else must be a number.
 */
interpret()
{
	int n, v;
	unsigned nfa, xt;
	for (;;) {
		n = nextword();
		if (n == 0) return;
		nfa = find(wbuf, n);
		if (nfa) {
			xt = nfa2xt(nfa);
			if (STATE == 0 || (mem[nfa] & F_IMM))
				execute(xt);
			else
				compile(xt);
		} else if (number(wbuf, n, &v)) {
			if (STATE) { compile(x_lit); comma(v); }
			else push(v);
		} else
			err("undefined word");
	}
}

/* interpret a string as if it were a line of input */
evaluate(a, n)
unsigned a; int n;
{
	unsigned char save[TIBSZ];
	unsigned sin, sn;
	int i;
	if (n < 0 || n > TIBSZ) err("string too long");
	chk(a, n);
	sin = UGET(A_TOIN);
	sn = UGET(A_NTIB);
	for (i = 0; i < TIBSZ; i++) save[i] = mem[A_TIB + i];
	for (i = 0; i < n; i++) mem[A_TIB + i] = mem[a + i];
	put(A_NTIB, n);
	put(A_TOIN, 0);
	interpret();
	for (i = 0; i < TIBSZ; i++) mem[A_TIB + i] = save[i];
	put(A_TOIN, sin);
	put(A_NTIB, sn);
}

/* load a source file; the rest of the current line is kept */
include(name)
char *name;
{
	FILE *f;
	unsigned char save[TIBSZ];
	unsigned sin, sn;
	int i;
	if (incdepth >= MAXINC) err("INCLUDE nested too deep");
	f = fopen(name, "r");
	if (!f) err("cannot open file");
	sin = UGET(A_TOIN);
	sn = UGET(A_NTIB);
	for (i = 0; i < TIBSZ; i++) save[i] = mem[A_TIB + i];
	infile[++incdepth] = f;
	while (refill())
		interpret();
	fclose(f);
	incdepth--;
	for (i = 0; i < TIBSZ; i++) mem[A_TIB + i] = save[i];
	put(A_TOIN, sin);
	put(A_NTIB, sn);
}

/* define a hidden runtime word (name starts with '(') */
unsigned hidden(name, code)
char *name; int code;
{
	return header(name, strlen(name), code);
}

/* Forth-level definitions loaded at start-up */
char *boot[] = {
	": TRUE -1 ; : FALSE 0 ; : BL 32 ; : CELL 2 ; : ERASE 0 FILL ;",
	": CHARS ; : CHAR+ 1+ ; : ALIGNED DUP 1 AND + ; : ? @ . ;",
	": LATEST LAST @ 2+ ; : S>D DUP 0< ; : 2CONSTANT CREATE , , DOES> 2@ ;",
	": 2VARIABLE CREATE 0 , 0 , ; : /STRING ROT OVER + -ROT - ;",
	": PAGE 12 EMIT ;",
	0
};

/* Build the dictionary: hidden words, primitives, constants, then the words
 * written in Forth. Then load files and read lines until the end of the
 * input.
 */
main(argc, argv)
int argc; char **argv;
{
	struct pdef *p;
	int i, j;

	put(A_BASE, 10);
	put(A_DP, A_DICT);
	put(A_LATEST, 0);
	put(A_STATE, 0);
	infile[0] = stdin;

	x_exit = hidden("(EXIT)", P_EXIT);
	x_lit = hidden("(LIT)", P_LIT);
	x_branch = hidden("(BRANCH)", P_BRANCH);
	x_0branch = hidden("(0BRANCH)", P_0BRANCH);
	x_do = hidden("(DO)", P_DO);
	x_qdo = hidden("(?DO)", P_QDO);
	x_loop = hidden("(LOOP)", P_LOOP);
	x_ploop = hidden("(+LOOP)", P_PLOOP);
	x_dotq = hidden("(.\")", P_DOTQ);
	x_sq = hidden("(S\")", P_SQ);
	x_abortq = hidden("(ABORT\")", P_ABORTQ);
	x_halt = hidden("(HALT)", P_HALT);
	x_does_ = hidden("(DOES>)", P_DOESRT);
	x_leave_ = hidden("(LEAVE)", P_LEAVE);
	for (p = ptab; p->name; p++) {
		header(p->name, strlen(p->name), p->code);
		if (p->imm) mem[UGET(A_LATEST) + 2] |= F_IMM;
	}
	konst("STATE", A_STATE); konst("BASE", A_BASE); konst(">IN", A_TOIN);
	konst("#TIB", A_NTIB); konst("DP", A_DP); konst("LAST", A_LATEST);
	konst("SPAN", A_SPAN); konst("TIB", A_TIB); konst("PAD", A_PAD);
	konst("LIMIT", MEMSZ);
	for (j = 0; boot[j]; j++) {
		if (setjmp(errjmp)) {
			printf("forth900: boot error: %s in %s\n", errmsg ? errmsg : "?", boot[j]);
			exit(1);
		}
		evaluate_c(boot[j]);
	}
	/* The words so far cannot be forgotten. */
	fence = UGET(A_LATEST) + 2;

	interactive = isatty(0);
	quiet = 0;
	for (i = 1; i < argc; i++)
		if (argv[i][0] == '-' && argv[i][1] == 'q') quiet = 1;
	if (!quiet)
		printf("FORTH 900  Forth-83 for Coherent  (%u bytes free)\n",
			MEMSZ - here());

	/* files named on the command line are loaded first */
	for (i = 1; i < argc; i++) {
		if (argv[i][0] == '-') continue;
		if (setjmp(errjmp)) {
			report();
			exit(1);
		}
		include(argv[i]);
	}

	for (;;) {
		if (setjmp(errjmp)) {
			report();
			/* close any INCLUDE files */
			while (incdepth > 0) fclose(infile[incdepth--]);
			continue;
		}
		if (!refill()) break;
		interpret();
		if (interactive)
			printf(STATE ? " compiled\n" : " ok\n");
	}
	fflush(stdout);
	exit(0);
}

/* a constant whose value is a user-variable address */
konst(name, v)
char *name; int v;
{
	header(name, strlen(name), P_DOCON);
	comma(v);
}

/* Print the error, if any, and return to a clean state. */
report()
{
	if (errmsg == abuf)
		printf("%s\n", abuf);
	else if (errmsg)
		printf("%s ? %s\n", wbuf, errmsg);
	sp = 0;
	rp = 0;
	put(A_STATE, 0);
	/* drop a half-made definition */
	if (mem[UGET(A_LATEST) + 2] & F_HIDE) {
		put(A_DP, UGET(A_LATEST));
		put(A_LATEST, UGET(UGET(A_LATEST)));
	}
	fflush(stdout);
}

/* Interpret a C string. */
evaluate_c(s)
char *s;
{
	int n, i;
	n = strlen(s);
	for (i = 0; i < n && i < TIBSZ; i++) mem[A_TIB + i] = s[i];
	put(A_NTIB, i);
	put(A_TOIN, 0);
	interpret();
}

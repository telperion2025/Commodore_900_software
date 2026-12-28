/*
 * zops.c - zm900 instruction decoder and executor (versions 1-5, 7, 8).
 *
 * Copyright (c) 2026 Andrew Christison.  MIT licence (see ../LICENSE).
 */
#include "zm.h"

int	zquit;  /* 1 ends zrun() */

static	zword	op[8];		/* operands of the current instruction */
static	int	nop;		/* how many */
static	long	rseed = 1L;	/* random generator state */
static	int	rpredict;	/* > 0: predictable sequence 1..rpredict */
static	int	rcount;

long	time();

/* ---------------------------------------------------------------- RNG */

/* Start the generator. 0 is avoided, though it would work. */
void
zsrand(s)
	long s;
{
	rseed = s;
	if (rseed == 0L)
		rseed = 1L;
}

/* The next number, 0 to 32767. The high bits are used, because the low ones
 * of such a generator repeat after a few steps.
 */
static int
zrnd15()
{
	rseed = (rseed * 1103515245L + 12345L) & 0x7FFFFFFFL;
	return ((int)((rseed >> 16) & 0x7FFFL));
}

/* The random instruction. A positive r gives a number from 1 to r, a
 * negative one makes the sequence repeatable, and 0 makes it random again.
 */
int
zrand(r)
	int r;		/* signed range */
{
	if (r < 0) {
		if (-r < 1000) {	/* small: counting sequence (s2.4) */
			rpredict = -r;
			rcount = 0;
		} else {
			rpredict = 0;
			zsrand((long)-r);
		}
		return (0);
	}
	if (r == 0) {
		rpredict = 0;
		zsrand(time((long *)0));
		return (0);
	}
	if (rpredict > 0) {
		rcount++;
		if (rcount > rpredict)
			rcount = 1;
		return ((rcount - 1) % r + 1);
	}
	/* One more bit, so that the largest range, 32767, is covered evenly
	 * enough.
	 */
	return ((int)(((long)zrnd15() * 2L + (long)(zrnd15() & 1)) % (long)r) + 1);
}

/* ---------------------------------------------------------- variables */

/* Read a variable: 0 takes a value off the stack, 1 to 15 are the locals of
 * the current routine, 16 to 255 the globals. A routine cannot take values
 * that its caller pushed.
 */
zword
zvar(v)
	register int v;
{
	if (v == 0) {
		if (zsp <= (zfp > 0 ? zfr[zfp - 1].f_sp : 0))
			zfatal("stack underflow");
		return (zstk[--zsp]);
	}
	if (v < 16) {
		if (zfp == 0 || v > zfr[zfp - 1].f_nloc)
			zfatal("bad local variable");
		return (zstk[zfr[zfp - 1].f_bp + v - 1]);
	}
	return (zgetw(zglob + 2L * (long)(v - 16)));
}

/* Write a variable. 0 pushes a value. */
void
zsetv(v, x)
	register int v;
	long x;
{
	x &= WMASK;
	if (v == 0) {
		if (zsp >= STKSIZE)
			zfatal("stack overflow");
		zstk[zsp++] = (zword)x;
		return;
	}
	if (v < 16) {
		if (zfp == 0 || v > zfr[zfp - 1].f_nloc)
			zfatal("bad local variable");
		zstk[zfr[zfp - 1].f_bp + v - 1] = (zword)x;
		return;
	}
	zsetw(zglob + 2L * (long)(v - 16), (unsigned)x);
}

/* indirect references to the stack read and write the top in place */
static zword
zivar(v)
	int v;
{
	if (v == 0) {
		if (zsp <= 0)
			zfatal("stack underflow");
		return (zstk[zsp - 1]);
	}
	return (zvar(v));
}

/* The same for writing. */
static void
zisetv(v, x)
	int v;
	long x;
{
	if (v == 0) {
		if (zsp <= 0)
			zfatal("stack underflow");
		zstk[zsp - 1] = (zword)(x & WMASK);
		return;
	}
	zsetv(v, x);
}

/* Store the result of an instruction. The variable's number is the next
 * byte of the code.
 */
static void
zstore(x)
	long x;
{
	zsetv(znextb(), x);
}

/* The branch at the end of a test. Bit 7 of its first byte says whether to
 * branch on true or on false. Bit 6 says that the distance is short, six
 * bits; otherwise it is 14 bits with a sign. The distances 0 and 1 mean:
 * return false or true from the routine.
 */
static void
zbranch(c)
	int c;
{
	int b, off;

	b = znextb();
	if (b & 0x40)
		off = b & 0x3F;
	else {
		off = ((b & 0x3F) << 8) | znextb();
		if (off & 0x2000)
			off -= 0x4000;
	}
	if (((b & 0x80) != 0) != (c != 0))
		return;
	if (off == 0 || off == 1) {
		zret((long)off);
		return;
	}
	zpc += (long)off - 2L;  /* counted from after the branch */
}

/* --------------------------------------------------------- call/return */

/* call routine at packed address R with NA arguments ARGS, storing to S */
void
zcall(r, na, args, s)
	unsigned r;
	int na;
	zword *args;
	int s;
{
	zaddr a;
	register struct frame *f;
	int nl, i;
	zword w;

	/* Address 0 is allowed: nothing is called and the result is false. */
	if (r == 0) {
		if (s >= 0)
			zsetv(s, 0L);
		return;
	}
	/* A routine begins with the number of its locals. Up to version 4 their
	 * first values follow. The arguments replace the first of them.
	 */
	a = zunpk(r, 0);
	nl = zgetb(a++);
	if (nl > 15)
		zfatal("bad routine header");
	if (zfp >= MAXFRAME)
		zfatal("routine calls nested too deep");
	if (zsp + nl >= STKSIZE)
		zfatal("stack overflow");
	f = &zfr[zfp++];
	f->f_pc = zpc;
	f->f_bp = zsp;
	f->f_store = s;
	f->f_nloc = nl;
	f->f_nargs = na;
	for (i = 0; i < nl; i++) {
		if (zver <= 4) {
			w = zgetw(a);
			a += 2;
		} else
			w = 0;
		if (i < na)
			w = args[i];
		zstk[zsp++] = w;
	}
	f->f_sp = zsp;
	zpc = a;
}

/* Return x from the current routine and drop its part of the stack. */
void
zret(x)
	long x;
{
	register struct frame *f;
	int s;

	if (zfp <= 0) {
		zquit = 1;	/* returned from the main routine */
		return;
	}
	f = &zfr[--zfp];
	zsp = f->f_bp;
	zpc = f->f_pc;
	s = f->f_store;  /* negative: nobody wants the result */
	if (s >= 0)
		zsetv(s, x);
}

/* ------------------------------------------------------- save/restore */

/* save: after this the pc rests on the instruction's branch/store byte */
static void
dosave()
{
	int ok;

	ok = iosave();
	if (zver <= 3)
		zbranch(ok);
	else
		zstore((long)ok);
}

/* Restore. If it works, the program goes on after the save that wrote the
 * file, which now appears to give a second answer: 2, or a true branch.
 */
static void
dorest()
{
	int ok;

	ok = iorest();
	if (ok) {
		/* the pc now rests on the SAVE's branch/store byte */
		if (zver <= 3)
			zbranch(1);
		else
			zstore(2L);
		return;
	}
	if (zver <= 3)
		zbranch(0);
	else
		zstore(0L);
}

/* --------------------------------------------------------- operations */

/* Two operands. je can have up to four; it compares the first with all the
 * others. Results are cut to 16 bits by zsetv().
 */
static void
op2(n)
	int n;
{
	register long a, b;
	int i, c;

	a = (long)op[0];
	b = (long)op[1];
	switch (n) {
	case 1:		/* je */
		c = 0;
		for (i = 1; i < nop; i++)
			if (op[i] == op[0])
				c = 1;
		zbranch(c);
		break;
	case 2:		/* jl */
		zbranch(SX(a) < SX(b));
		break;
	case 3:		/* jg */
		zbranch(SX(a) > SX(b));
		break;
	/* Count down, then branch if below. The arithmetic wraps at 16 bits. */
	case 4:		/* dec_chk */
		a = SX((SX(zivar((int)a)) - 1L) & WMASK);
		zisetv((int)op[0], a);
		zbranch(a < SX(b));
		break;
	case 5:		/* inc_chk */
		a = SX((SX(zivar((int)a)) + 1L) & WMASK);
		zisetv((int)op[0], a);
		zbranch(a > SX(b));
		break;
	case 6:		/* jin */
		zbranch(oparent((int)a) == (int)b);
		break;
	case 7:		/* test */
		zbranch((a & b) == b);
		break;
	case 8:		/* or */
		zstore(a | b);
		break;
	case 9:		/* and */
		zstore(a & b);
		break;
	case 10:	/* test_attr */
		zbranch(oattr((int)a, (int)b));
		break;
	case 11:	/* set_attr */
		oattrs((int)a, (int)b, 1);
		break;
	case 12:	/* clear_attr */
		oattrs((int)a, (int)b, 0);
		break;
	case 13:	/* store */
		zisetv((int)a, b);
		break;
	case 14:	/* insert_obj */
		oinsert((int)a, (int)b);
		break;
	case 15:	/* loadw */
		zstore((long)zgetw((a + 2L * SX(b)) & WMASK));
		break;
	case 16:	/* loadb */
		zstore((long)zgetb((a + SX(b)) & WMASK));
		break;
	case 17:	/* get_prop */
		zstore((long)ogetp((int)a, (int)b));
		break;
	case 18:	/* get_prop_addr */
		zstore((long)opaddr((int)a, (int)b));
		break;
	case 19:	/* get_next_prop */
		zstore((long)onextp((int)a, (int)b));
		break;
	case 20:	/* add */
		zstore(SX(a) + SX(b));
		break;
	case 21:	/* sub */
		zstore(SX(a) - SX(b));
		break;
	case 22:	/* mul */
		zstore(SX(a) * SX(b));
		break;
	case 23:	/* div */
		if (b == 0L)
			zfatal("division by zero");
		zstore(SX(a) / SX(b));
		break;
	case 24:	/* mod */
		if (b == 0L)
			zfatal("division by zero");
		zstore(SX(a) % SX(b));
		break;
	case 25:	/* call_2s */
		zcall(op[0], 1, &op[1], znextb());
		break;
	case 26:	/* call_2n */
		zcall(op[0], 1, &op[1], NOSTORE);
		break;
	case 27:	/* set_colour: no colours on the C900 console */
		break;
	/* Return from the routine that did the catch, however deep the calls are
	 * now.
	 */
	case 28:	/* throw */
		if ((int)b > zfp || (int)b < 1)
			zfatal("bad throw");
		zfp = (int)b;
		zret(a);
		break;
	default:
		zfatal("illegal 2OP opcode");
	}
}

/* One operand. */
static void
op1(n)
	int n;
{
	register long a;
	int i;

	a = (long)op[0];
	switch (n) {
	case 0:		/* jz */
		zbranch(a == 0L);
		break;
	case 1:		/* get_sibling */
		i = osibling((int)a);
		zstore((long)i);
		zbranch(i != 0);
		break;
	case 2:		/* get_child */
		i = ochild((int)a);
		zstore((long)i);
		zbranch(i != 0);
		break;
	case 3:		/* get_parent */
		zstore((long)oparent((int)a));
		break;
	case 4:		/* get_prop_len */
		zstore((long)oplen(a));
		break;
	case 5:		/* inc */
		zisetv((int)a, SX(zivar((int)a)) + 1L);
		break;
	case 6:		/* dec */
		zisetv((int)a, SX(zivar((int)a)) - 1L);
		break;
	case 7:		/* print_addr */
		tdecod(a);
		break;
	case 8:		/* call_1s */
		zcall(op[0], 0, op, znextb());
		break;
	case 9:		/* remove_obj */
		oremov((int)a);
		break;
	case 10:	/* print_obj */
		if (a != 0L)
			tdecod(oname((int)a));
		break;
	case 11:	/* ret */
		zret(a);
		break;
	/* The distance is counted like that of a branch. */
	case 12:	/* jump */
		zpc += SX(a) - 2L;
		break;
	case 13:	/* print_paddr */
		tdecod(zunpk((unsigned)a, 1));
		break;
	case 14:	/* load */
		zstore((long)zivar((int)a));
		break;
	case 15:
		if (zver <= 4)	/* not */
			zstore(~a);
		else		/* call_1n */
			zcall(op[0], 0, op, NOSTORE);
		break;
	}
}

/* No operands. */
static void
op0(n)
	int n;
{
	switch (n) {
	case 0:		/* rtrue */
		zret(1L);
		break;
	case 1:		/* rfalse */
		zret(0L);
		break;
	/* The text follows the instruction in the code. */
	case 2:		/* print */
		zpc = tdecod(zpc);
		break;
	case 3:		/* print_ret */
		zpc = tdecod(zpc);
		ioputc('\n');
		zret(1L);
		break;
	case 4:		/* nop */
		break;
	case 5:		/* save */
		if (zver >= 5)
			zfatal("illegal 0OP opcode");
		dosave();
		break;
	case 6:		/* restore */
		if (zver >= 5)
			zfatal("illegal 0OP opcode");
		dorest();
		break;
	case 7:		/* restart */
		ioflush();
		zreset();
		iosplit(0);
		ioerase(-1);
		break;
	case 8:		/* ret_popped */
		zret((long)zvar(0));
		break;
	case 9:
		if (zver >= 5)	/* catch */
			zstore((long)zfp);
		else		/* pop */
			zvar(0);
		break;
	case 10:	/* quit */
		zquit = 1;
		break;
	case 11:	/* new_line */
		ioputc('\n');
		break;
	case 12:	/* show_status */
		if (zver <= 3)
			iostat();
		break;
	case 13:	/* verify: the story was read whole, call it good */
		zbranch(1);
		break;
	case 15:	/* piracy: this is a genuine copy */
		zbranch(1);
		break;
	default:
		zfatal("illegal 0OP opcode");
	}
}

/* copy_table */
static void
copytab(f, t, n)
	zaddr f, t;
	long n;
{
	long i;

	/* Copy n bytes from f to t; with t = 0, clear them instead. When the areas
	 * overlap, the direction is chosen so that the copy is right. A negative n
	 * asks for a forward copy whatever happens, which stories use to fill an
	 * area with a pattern.
	 */
	if (t == 0L) {
		for (i = 0L; i < (n < 0L ? -n : n); i++)
			zsetb(f + i, 0);
		return;
	}
	if (n < 0L || t < f || t >= f + n) {
		if (n < 0L)
			n = -n;
		for (i = 0L; i < n; i++)
			zsetb(t + i, zgetb(f + i));
	} else {
		for (i = n - 1L; i >= 0L; i--)
			zsetb(t + i, zgetb(f + i));
	}
}

/* print_table */
static void
prtab(a, w, h, skip)
	zaddr a;
	int w, h, skip;
{
	int r, c, y, x;

	/* Print a rectangle of text, w wide and h high, with skip bytes left out
	 * between the rows. In the upper window each row starts in the column of
	 * the first.
	 */
	iogetcur(&y, &x);
	for (r = 0; r < h; r++) {
		if (r > 0) {
			if (iowin == 1)
				iocursor(y + r, x);
			else
				ioputc('\n');
		}
		for (c = 0; c < w; c++)
			tzchar(zgetb(a++));
		a += skip;
	}
}

/* A variable number of operands. Missing ones get their default values
 * here.
 */
static void
opvar(n)
	int n;
{
	long a, b;
	int i, x, w;
	zaddr t;

	a = (long)op[0];
	b = (long)op[1];
	switch (n) {
	case 0:		/* call / call_vs */
		zcall(op[0], nop - 1, &op[1], znextb());
		break;
	case 1:		/* storew */
		/* Addresses wrap at 64 KB, as the standard asks. */
		zsetw((a + 2L * SX(b)) & WMASK, (unsigned)op[2]);
		break;
	case 2:		/* storeb */
		zsetb((a + SX(b)) & WMASK, op[2] & 0xFF);
		break;
	case 3:		/* put_prop */
		oputp((int)a, (int)b, op[2]);
		break;
	case 4:		/* sread / aread */
		if (nop < 2)
			op[1] = 0;
		x = ioread((zaddr)a, (zaddr)op[1]);
		if (zver >= 5)
			zstore((long)x);
		break;
	case 5:		/* print_char */
		tzchar((int)(a & 0x3FF));
		break;
	case 6:		/* print_num */
		ionum(SX(a));
		break;
	case 7:		/* random */
		zstore((long)zrand((int)SX(a)));
		break;
	case 8:		/* push */
		zsetv(0, a);
		break;
	case 9:		/* pull */
		x = zvar(0);
		zisetv((int)a, (long)x);
		break;
	case 10:	/* split_window */
		iosplit((int)a);
		break;
	case 11:	/* set_window */
		iosetw((int)a);
		break;
	case 12:	/* call_vs2 */
		zcall(op[0], nop - 1, &op[1], znextb());
		break;
	case 13:	/* erase_window */
		ioerase((int)SX(a));
		break;
	case 14:	/* erase_line */
		if (a == 1L)
			ioeline();
		break;
	case 15:	/* set_cursor */
		iocursor((int)SX(a), (int)SX(b));
		break;
	case 16:	/* get_cursor */
		iogetcur(&i, &x);
		zsetw((zaddr)a, (unsigned)i);
		zsetw((zaddr)a + 2L, (unsigned)x);
		break;
	case 17:	/* set_text_style */
		iostyle((int)a);
		break;
	case 18:	/* buffer_mode */
		ioflush();
		iobufm = (a != 0L);
		break;
	case 19:	/* output_stream */
		x = (int)SX(a);
		if (x == 1)
			iostr = 1;
		else if (x == -1)
			iostr = 0;
		else if (x == 3)
			iostr3((zaddr)b);
		else if (x == -3)
			iostr3e();
		break;
	case 20:	/* input_stream: keyboard only */
		break;
	case 21:	/* sound_effect: a bell for 1 and 2 */
		if (nop == 0 || a == 1L || a == 2L) {
			ioflush();
			putchar(7);
		}
		break;
	case 22:	/* read_char */
		zstore((long)iochar());
		break;
	/* Search a table for a word or a byte. The top bit of the form says word,
	 * the rest is the size of an entry.
	 */
	case 23:	/* scan_table */
		if (nop < 4)
			op[3] = 0x82;
		w = op[3] & 0x7F;
		t = (zaddr)b;
		for (i = 0; i < (int)op[2]; i++) {
			if (op[3] & 0x80) {
				if (zgetw(t) == op[0])
					break;
			} else if ((zword)zgetb(t) == op[0])
				break;
			t += (long)w;
		}
		if (i < (int)op[2]) {
			zstore((long)t);
			zbranch(1);
		} else {
			zstore(0L);
			zbranch(0);
		}
		break;
	case 24:	/* not */
		zstore(~a);
		break;
	case 25:	/* call_vn */
		zcall(op[0], nop - 1, &op[1], NOSTORE);
		break;
	case 26:	/* call_vn2 */
		zcall(op[0], nop - 1, &op[1], NOSTORE);
		break;
	case 27:	/* tokenise */
		if (nop < 3)
			op[2] = 0;
		if (nop < 4)
			op[3] = 0;
		ttoken((zaddr)a, (zaddr)b, (zaddr)op[2], (int)op[3]);
		break;
	case 28:	/* encode_text */
		tencode((zaddr)a + (long)op[2], (int)op[1], (zaddr)op[3]);
		break;
	case 29:	/* copy_table */
		copytab((zaddr)a, (zaddr)b, SX(op[2]));
		break;
	case 30:	/* print_table */
		if (nop < 3)
			op[2] = 1;
		if (nop < 4)
			op[3] = 0;
		prtab((zaddr)a, (int)op[1], (int)op[2], (int)op[3]);
		break;
	case 31:	/* check_arg_count */
		zbranch(zfp > 0 && (long)zfr[zfp - 1].f_nargs >= a);
		break;
	default:
		zfatal("illegal VAR opcode");
	}
}

/* Extended instructions, version 5 on. */
static void
opext(n)
	int n;
{
	long a, b, r;
	int p;

	a = (long)op[0];
	b = (long)op[1];
	switch (n) {
	case 0:		/* save (tables not supported: whole game) */
		zstore((long)iosave());
		break;
	case 1:		/* restore */
		if (iorest())
			zstore(2L);
		else
			zstore(0L);
		break;
	case 2:		/* log_shift */
		/* A positive count shifts left, a negative one right. */
		p = (int)SX(b);
		if (p >= 0)
			r = (a << p) & WMASK;
		else
			r = (a & WMASK) >> (-p);
		zstore(r);
		break;
	case 3:		/* art_shift */
		p = (int)SX(b);
		a = SX(a);
		if (p >= 0)
			r = a << p;
		else if (a >= 0L)
			r = a >> (-p);
		else
			/* C does not say how a negative number shifts right. Inverted, the
			 * number is not negative.
			 */
			r = ~((~a) >> (-p));
		zstore(r);
		break;
	case 4:		/* set_font: only font 1 */
		zstore(a == 1L || a == 0L ? 1L : 0L);
		break;
	case 9:		/* save_undo: not available */
		zstore(-1L);
		break;
	case 10:	/* restore_undo */
		zstore(0L);
		break;
	case 11:	/* print_unicode */
		tzchar(tunic((int)a));
		break;
	case 12:	/* check_unicode: printable ASCII only */
		zstore((a >= 32L && a <= 126L) ? 1L : 0L);
		break;
	case 13:	/* set_true_colour */
		break;
	default:
		zfatal("illegal EXT opcode");
	}
}

/* operand of type T */
static zword
operand(t)
	int t;
{
	/* The types: 0 a word, 1 a byte, 2 a variable. */
	switch (t) {
	case 0:
		return (znextw());
	case 1:
		return ((zword)znextb());
	case 2:
		return (zvar(znextb()));
	}
	return (0);
}

/* operands from a types byte; returns 0 once an 'omitted' was seen */
static int
types(b)
	int b;
{
	int s, t;

	/* Four types of two bits, the first at the top. 3 ends the list. */
	for (s = 6; s >= 0; s -= 2) {
		t = (b >> s) & 3;
		if (t == 3)
			return (0);
		op[nop++] = operand(t);
	}
	return (1);
}

/* Carry out instructions until the story quits. The first byte gives the
 * form of the instruction, the types of its operands and its number.
 * - below 80: two operands, each a byte or a variable
 * - 80 to BF: one operand or none; BE leads to the extended set
 * - C0 and up: up to four operands, or eight for two of the calls, with
 * their types in the next byte or two
 */
void
zrun()
{
	register int b;
	int t2;

	while (!zquit) {
		b = znextb();
		nop = 0;
		if (b < 0x80) {			/* long form 2OP */
			op[0] = (b & 0x40) ? zvar(znextb()) : (zword)znextb();
			op[1] = (b & 0x20) ? zvar(znextb()) : (zword)znextb();
			nop = 2;
			op2(b & 0x1F);
		} else if (b < 0xC0) {		/* short form */
			if (b == 0xBE && zver >= 5) {
				b = znextb();
				types(znextb());
				opext(b);
			} else if ((b & 0x30) == 0x30) {
				op0(b & 0x0F);
			} else {
				op[0] = operand((b >> 4) & 3);
				nop = 1;
				op1(b & 0x0F);
			}
		} else {			/* variable form */
			if (b == 0xEC || b == 0xFA) {	/* call_vs2/vn2 */
				t2 = znextb();
				t2 = (t2 << 8) | znextb();
				if (types(t2 >> 8))
					types(t2 & 0xFF);
			} else
				types(znextb());
			if (b & 0x20)
				opvar(b & 0x1F);
			else
				op2(b & 0x1F);
		}
	}
}

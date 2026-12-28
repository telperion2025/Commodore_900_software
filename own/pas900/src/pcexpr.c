/*
 * pcexpr.c - pas900: expressions, designators, calls and the builtin
 * functions.  Every expression becomes C text in the arena plus its
 * Pascal type; ordinal constants are folded.
 */
#include "pc.h"

/* the with-statement stack: record type and C pointer name */
/* Inside a with, fields can be used without the record's name. Each open
 * with has the record's type and the number of the C pointer to it.
 */
int withtype[MAXWITH], withcid[MAXWITH];
int nwith;
/* The program uses real numbers, or functions like sin: cc then needs -f or
 * -lm. Without them the program is smaller.
 */
int usesreal, usesmath;
extern char lastlit[];
extern int npredef;
extern int lastlitlen;

/* copy n bytes (Coherent's libc has no memcpy) */
memcpy_(d, s, n)
char *d, *s; int n;
{
	while (n-- > 0) *d++ = *s++;
}

/* builtin codes (S_STD ival) */
/* Only the numbers matter here: they link stdtab at the end of this file
 * with the cases in stdfunc() and, from 40 on, in stdproc() of pcstmt.c.
 */
#define B_ABS	1
#define B_SQR	2
#define B_ODD	3
#define B_ORD	4
#define B_CHR	5
#define B_SUCC	6
#define B_PRED	7
#define B_TRUNC	8
#define B_ROUND	9
#define B_SQRT	10
#define B_SIN	11
#define B_COS	12
#define B_ARCTAN 13
#define B_EXP	14
#define B_LN	15
#define B_LENGTH 16
#define B_COPY	17
#define B_POS	18
#define B_CONCAT 19
#define B_UPCASE 20
#define B_EOF	21
#define B_EOLN	22
#define B_RANDOM 23
#define B_PARAMCOUNT 24
#define B_PARAMSTR 25
#define B_SIZEOF 26
#define B_FRAC	27
#define B_INT	28
#define B_PI	29
#define B_KEYPRESSED 30
/* procedures */
#define B_WRITE	40
#define B_WRITELN 41
#define B_READ	42
#define B_READLN 43
#define B_NEW	44
#define B_DISPOSE 45
#define B_INC	46
#define B_DEC	47
#define B_HALT	48
#define B_EXIT	49
#define B_DELETE 50
#define B_INSERT 51
#define B_STR	52
#define B_VAL	53
#define B_ASSIGN 54
#define B_RESET	55
#define B_REWRITE 56
#define B_CLOSE	57
#define B_RANDOMIZE 58
#define B_APPEND 59
#define B_PAGE	60

/* ---- access paths ---- */

/* C text for the frame of scope level k, seen from the current level */
char *frameat(k)
int k;
{
	char *p;
	int i;
	/* The current routine's frame is the C variable F. From there u leads to
	 * the frame of the enclosing routine, and so on outwards.
	 */
	if (k == level) return "(&F)";
	/* member names are unique per frame struct (old C has one
	   namespace for all struct members): u<cid> = up, r<cid> = result */
	p = cat2("F.", cname("u", syms[curfunc[level]].scid));
	for (i = level - 1; i > k; i--)
		p = cat3(p, "->", cname("u", syms[curfunc[i]].scid));
	return p;
}

/* C text for variable symbol s */
char *varref(s)
int s;
{
	struct sym *p;
	char *r;
	p = &syms[s];
	/* input and output are in the runtime. A variable of the program is a C
	 * global, one of this routine is in F, and any other is reached through
	 * the frames. A var parameter is a pointer.
	 */
	if (p->scid < 0)
		r = p->scid == -1 ? "ps_in" : "ps_out";
	else if (p->slev == 0)
		r = cname("G", p->scid);
	else if (p->slev == level)
		r = cname("F.v", p->scid);
	else
		r = cat3(frameat(p->slev), "->", cname("v", p->scid));
	if (p->skind == S_VARP)
		r = cat3("(*", r, ")");
	return r;
}

/* C text for the result variable of the function whose body is at level k */
char *resref(k)
int k;
{
	char *r;
	r = cname("r", syms[curfunc[k]].scid);
	if (k == level) return cat2("F.", r);
	return cat3(frameat(k), "->", r);
}

/* Make e the constant v. Its value is kept beside the text, so that the
 * compiler can calculate with it. An integer that has grown too big
 * becomes a longint, and the text of a longint is always a long in C.
 */
setconst_(e, v, t)
struct expr *e; long v; int t;
{
	if (kindof(t) == TY_INT && (v > 32767 || v < -32768L)) t = t_long;
	e->econst = 1;
	e->v = v;
	e->etype = t;
	e->lval = 0;
	e->s = kindof(t) == TY_LONG ? lnm(v) : nm(v);
}

/* Make e a value that is only known when the program runs. */
setexpr(e, s, t)
struct expr *e; char *s; int t;
{
	e->s = s;
	e->etype = t;
	e->econst = 0;
	e->lval = 0;
}

/* ---- conversions ---- */

/* x as a string (char -> one-char string) */
char *strof(e)
struct expr *e;
{
	int k;
	k = kindof(e->etype);
	if (k == TY_STR) return e->s;
	if (k == TY_CHAR) {
		if (e->econst) {
			char c[2];
			c[0] = e->v;
			return pstrlit(c, 1);
		}
		return cat3("ps_chs(", e->s, ")");
	}
	error("string expected");
	return 0;
}

/* Can it be used as a string? */
isstrish(t)
int t;
{
	return kindof(t) == TY_STR || kindof(t) == TY_CHAR;
}

/* can a value of type from be assigned to type to? (to: declared type) */
compatible(to, from)
int to, from;
{
	int a, b;
	a = kindof(to);
	b = kindof(from);
	/* Whole numbers mix freely, and become real where needed. Other types must
	 * be the same, apart from the cases below. Ranges are not checked.
	 */
	if (basetype(to) == basetype(from)) return 1;
	if ((a == TY_INT || a == TY_LONG) && (b == TY_INT || b == TY_LONG)) return 1;
	if (a == TY_REAL && (b == TY_INT || b == TY_LONG || b == TY_REAL)) return 1;
	if (a == TY_STR && (b == TY_STR || b == TY_CHAR)) return 1;
	if (a == TY_PTR && b == TY_NIL) return 1;
	if (a == TY_PTR && b == TY_PTR &&
	    basetype(types[basetype(to)].tbase) == basetype(types[basetype(from)].tbase))
		return 1;
	if (a == TY_SET && b == TY_SET) return 1;
	if (a == TY_CHAR && b == TY_STR) return 0;
	if (a == TY_ENUM && b == TY_ENUM) return basetype(to) == basetype(from);
	return 0;
}

/* e as an int argument for the runtime. A longint has to be cut to an int
 * here: passed as it is, it would fill two places on the stack.
 */
char *intarg(e)
struct expr *e;
{
	if (kindof(e->etype) != TY_LONG) return e->s;
	if (e->econst && e->v <= 32767 && e->v >= -32768L) return nm(e->v);
	return cat3("((int)(", e->s, "))");
}

/* convert e for storing in type to (value context) */
char *convert(e, to)
struct expr *e; int to;
{
	int k;
	if (!compatible(to, e->etype)) {
		if (kindof(to) == TY_CHAR && kindof(e->etype) == TY_STR)
			error("char expected, found a string");
		error("type mismatch");
	}
	k = kindof(to);
	/* The casts are all written out. C would do most of them in an assignment,
	 * but not in a call.
	 */
	if (k == TY_REAL && kindof(e->etype) != TY_REAL)
		return cat3("((double)(", e->s, "))");
	if (k == TY_STR) return strof(e);
	if (k == TY_PTR && kindof(e->etype) == TY_NIL) return "0";
	/* no prototypes in K&R C: an int handed to a long parameter (or
	   the other way) must be cast, or the stack frame is wrong */
	if (k == TY_LONG && kindof(e->etype) != TY_LONG)
		return cat3("((long)(", e->s, "))");
	if (k == TY_INT) return intarg(e);
	return e->s;
}

/* ---- the expression parser ---- */
/* The grammar has four levels, one routine for each: expr handles the
 * comparisons, simpexpr adding, term multiplying, and factor the single
 * values. The routine for the tighter operators is called first, which
 * gives the order of evaluation. Each result gets parentheses, so C cannot
 * read it another way.
 */
expr(e)
struct expr *e;
{
	struct expr r;
	int op, k1, k2;
	char *cop;

	simpexpr(e);
	op = tok;
	if (op != '=' && op != T_NE && op != '<' && op != '>' && op != T_LE &&
	    op != T_GE && op != K_IN)
		return;
	lex();
	if (op == K_IN) {
		inexpr(e);
		return;
	}
	simpexpr(&r);
	cop = op == '=' ? "==" : op == T_NE ? "!=" : op == '<' ? "<" :
		op == '>' ? ">" : op == T_LE ? "<=" : ">=";
	k1 = kindof(e->etype);
	k2 = kindof(r.etype);
	/* Strings are compared by the runtime, which returns -1, 0 or 1. Two
	 * single characters are compared as numbers further down.
	 */
	if (isstrish(e->etype) && isstrish(r.etype) && (k1 == TY_STR || k2 == TY_STR)) {
		setexpr(e, cat5("(ps_scmp(", strof(e), ",", strof(&r), cat3(") ", cop, " 0)")),
			t_bool);
		return;
	}
	if (k1 == TY_SET && k2 == TY_SET) {
		if (op == '=') setexpr(e, cat5("ps_seq(", e->s, ",", r.s, ")"), t_bool);
		else if (op == T_NE) setexpr(e, cat5("(!ps_seq(", e->s, ",", r.s, "))"), t_bool);
		else if (op == T_LE) setexpr(e, cat5("ps_sle(", e->s, ",", r.s, ")"), t_bool);
		else if (op == T_GE) setexpr(e, cat5("ps_sle(", r.s, ",", e->s, ")"), t_bool);
		else error("bad set comparison");
		return;
	}
	/* The pairs that may be compared directly in C. */
	if (isnum(e->etype) && isnum(r.etype)) ;
	else if (isordinal(e->etype) && isordinal(r.etype) &&
		 basetype(e->etype) == basetype(r.etype)) ;
	else if ((k1 == TY_PTR || k1 == TY_NIL) && (k2 == TY_PTR || k2 == TY_NIL) &&
		 (op == '=' || op == T_NE)) ;
	else if (k1 == TY_BOOL && k2 == TY_BOOL) ;
	else
		error("type mismatch in comparison");
	/* Both known: work it out now. */
	if (e->econst && r.econst) {
		long a, b, v;
		a = e->v;
		b = r.v;
		v = op == '=' ? a == b : op == T_NE ? a != b : op == '<' ? a < b :
			op == '>' ? a > b : op == T_LE ? a <= b : a >= b;
		setconst(e, v, t_bool);
		return;
	}
	setexpr(e, cat5("(", e->s, cop, r.s, ")"), t_bool);
}

int indepth;	/* cells X[] in use: "in" tests around this one */

/* x in <set expression>: a constructor becomes a direct test */
inexpr(e)
struct expr *e;
{
	struct expr s, a, b;
	char *x, *pre, *test, *one;

	if (!isordinal(e->etype)) error("ordinal expected before 'in'");
	if (tok != '[') {
		simpexpr(&s);
		if (kindof(s.etype) != TY_SET) error("set expected after 'in'");
		setexpr(e, cat5("ps_inset((int)(", e->s, "),", s.s, ")"), t_bool);
		return;
	}
	/* x is evaluated once: through a cell of the C function unless simple.
	   One "in" inside another gets the next cell. */
	x = e->s;
	/* A set written out in the source needs no set at run time. "x in
	 * ['a'..'z', '_']" becomes two comparisons.
	 */
	pre = 0;
	if (!e->econst && !e->lval) {
		if (indepth >= MAXIN) error("'in' nested too deep");
		x = cat3("X[", nm(indepth), "]");
		pre = cat5("(", x, " = (", e->s, "))");
		indepth++;
	}
	lex();
	test = 0;
	while (tok != ']') {
		expr(&a);
		if (!isordinal(a.etype)) error("ordinal expected in set");
		if (accept(T_DOTDOT)) {
			expr(&b);
			one = cat5("(", x, ">=", a.s, cat5(" && ", x, "<=", b.s, ")"));
		} else
			one = cat5("(", x, "==", a.s, ")");
		test = test ? cat3(test, " || ", one) : one;
		if (!accept(',')) break;
	}
	expect(']');
	if (pre) indepth--;
	if (!test) test = "0";
	if (pre) test = cat5("(", pre, ", (", test, "))");
	setexpr(e, cat3("(", test, ")"), t_bool);
}

/* Sums: an optional sign, then terms joined by + - or xor. They are taken
 * from left to right.
 */
simpexpr(e)
struct expr *e;
{
	struct expr r;
	int op, neg, k1, k2;

	neg = 0;
	if (tok == '-') {
		neg = 1;
		lex();
	} else if (tok == '+')
		lex();
	term(e);
	if (neg) {
		if (!isnum(e->etype)) error("number expected after '-'");
		if (e->econst) setconst(e, -e->v, e->etype);
		else setexpr(e, cat3("(-", e->s, ")"), e->etype);
	}
	for (;;) {
		op = tok;
		if (op != '+' && op != '-' && op != K_OR && op != K_XOR) return;
		lex();
		term(&r);
		k1 = kindof(e->etype);
		k2 = kindof(r.etype);
		if (op == '+' && isstrish(e->etype) && isstrish(r.etype)) {  /* + joins strings */
			setexpr(e, cat5("ps_cat(", strof(e), ",", strof(&r), ")"), t_str);
			continue;
		}
		/* + joins two sets and - takes the second away from the first. Term does
		 * the * that gives what they have in common.
		 */
		if (k1 == TY_SET && k2 == TY_SET) {
			if (op == '+') setexpr(e, cat5("ps_sunion(", e->s, ",", r.s, ")"), e->etype);
			else if (op == '-') setexpr(e, cat5("ps_sdiff(", e->s, ",", r.s, ")"), e->etype);
			else error("bad set operation");
			continue;
		}
		/* These words work on booleans and, bit by bit, on whole numbers. For
		 * booleans, C's || leaves the right side out when the left one decides.
		 */
		if (op == K_OR || op == K_XOR) {
			if (k1 == TY_BOOL && k2 == TY_BOOL) {
				if (e->econst && r.econst)
					setconst(e, op == K_OR ? (e->v || r.v) : (e->v != r.v), t_bool);
				else
					setexpr(e, cat5("(", e->s, op == K_OR ? " || " : " != ", r.s, ")"),
						t_bool);
			} else if (isint(e->etype) && isint(r.etype)) {
				arith(e, &r, op == K_OR ? "|" : "^", op);
			} else
				error("bad operands for or/xor");
			continue;
		}
		if (!isnum(e->etype) || !isnum(r.etype)) error("bad operands for + or -");
		arith(e, &r, op == '+' ? "+" : "-", op);
	}
}

/* numeric binary operation with folding; op is the token */
arith(e, r, cop, op)
struct expr *e, *r; char *cop; int op;
{
	int t;
	long a, b, v;
	/* The result is real if either side is, else long if either side is, else
	 * an integer.
	 */
	if (kindof(e->etype) == TY_REAL || kindof(r->etype) == TY_REAL) {
		t = t_real;
		usesreal = 1;
	} else if (kindof(e->etype) == TY_LONG || kindof(r->etype) == TY_LONG)
		t = t_long;
	else
		t = t_int;
	/* Constants: C's own / rounds towards zero, like Pascal's div. */
	if (e->econst && r->econst && t != t_real) {
		a = e->v;
		b = r->v;
		switch (op) {
		case '+': v = a + b; break;
		case '-': v = a - b; break;
		case '*': v = a * b; break;
		case K_DIV: if (!b) error("division by zero"); v = a / b; break;
		case K_MOD: if (!b) error("division by zero"); v = a - (a / b) * b; break;
		case K_AND: v = a & b; break;
		case K_OR: v = a | b; break;
		case K_XOR: v = a ^ b; break;
		case K_SHL: v = a << b; break;
		case K_SHR: v = (t == t_int ? (a & 0xFFFFL) : a) >> b; break;
		}
		if (t == t_int && (v > 32767 || v < -32768)) t = t_long;  /* grew too big for an int */
		setconst(e, v, t);
		return;
	}
	if (t == t_long && kindof(e->etype) != TY_LONG)
		e->s = cat3("((long)", e->s, ")");
	/* the count of a shift is an int, whatever is shifted */
	if (op == K_SHR || op == K_SHL)
		r->s = intarg(r);
	else if (t == t_long && kindof(r->etype) != TY_LONG)
		r->s = cat3("((long)", r->s, ")");
	/* mod and shr go through the runtime: mod so that it checks for zero, shr
	 * because C may copy the sign into the free bits.
	 */
	if (op == K_MOD)
		setexpr(e, cat5(t == t_long ? "ps_lmod(" : "ps_mod(", e->s, ",", r->s, ")"), t);
	else if (op == K_SHR)
		setexpr(e, cat5(t == t_long ? "ps_lshr(" : "ps_shr(", e->s, ",", r->s, ")"), t);
	else
		setexpr(e, cat5("(", e->s, cop, r->s, ")"), t);
}

/* Products: factors joined by * / div mod and shl shr. */
term(e)
struct expr *e;
{
	struct expr r;
	int op, k1, k2;

	factor(e);
	for (;;) {
		op = tok;
		if (op != '*' && op != '/' && op != K_DIV && op != K_MOD && op != K_AND &&
		    op != K_SHL && op != K_SHR)
			return;
		lex();
		factor(&r);
		k1 = kindof(e->etype);
		k2 = kindof(r.etype);
		if (op == '*' && k1 == TY_SET && k2 == TY_SET) {
			setexpr(e, cat5("ps_sinter(", e->s, ",", r.s, ")"), e->etype);
			continue;
		}
		if (op == K_AND) {
			if (k1 == TY_BOOL && k2 == TY_BOOL) {
				if (e->econst && r.econst)
					setconst(e, e->v && r.v, t_bool);
				else
					setexpr(e, cat5("(", e->s, " && ", r.s, ")"), t_bool);
			} else if (isint(e->etype) && isint(r.etype))
				arith(e, &r, "&", op);
			else
				error("bad operands for and");
			continue;
		}
		/* The slash always gives a real, even for two whole numbers. */
		if (op == '/') {
			if (!isnum(e->etype) || !isnum(r.etype)) error("bad operands for /");
			usesreal = 1;
			setexpr(e, cat5("((double)(", e->s, ") / (", r.s, "))"), t_real);
			continue;
		}
		if (op == '*') {
			if (!isnum(e->etype) || !isnum(r.etype)) error("bad operands for *");
			arith(e, &r, "*", op);
			continue;
		}
		if (!isint(e->etype) || !isint(r.etype)) error("integer operands expected");
		arith(e, &r, op == K_DIV ? "/" : op == K_SHL ? "<<" : "", op);
	}
}

/* One value: a constant, a name, a set, something in parentheses, not or @. */
factor(e)
struct expr *e;
{
	int s, k;
	switch (tok) {
	case T_INT:
		setconst(e, tokint, (tokint > 32767 || tokint < -32768) ? t_long : t_int);
		lex();
		return;
	case T_REAL:
		setexpr(e, cat2(tokstr, ""), t_real);
		usesreal = 1;
		lex();
		return;
	/* A string of one character counts as a character. strof() makes a string
	 * of it again where one is needed.
	 */
	case T_STR:
		memcpy_(lastlit, tokstr, toklen + 1);
		lastlitlen = toklen;
		if (toklen == 1) {
			setconst(e, tokstr[0] & 255, t_char);
		} else
			setexpr(e, pstrlit(tokstr, toklen), t_str);
		lex();
		return;
	case K_NIL:
		setexpr(e, "0", t_nil);
		lex();
		return;
	case '(':
		lex();
		expr(e);
		expect(')');
		if (!e->econst) e->s = cat3("(", e->s, ")");
		e->lval = 0;
		return;
	/* The opposite of a boolean, or all bits of a whole number inverted. */
	case K_NOT:
		lex();
		factor(e);
		k = kindof(e->etype);
		if (k == TY_BOOL) {
			if (e->econst) setconst(e, !e->v, t_bool);
			else setexpr(e, cat3("(!", e->s, ")"), t_bool);
		} else if (isint(e->etype)) {
			if (e->econst) setconst(e, ~e->v, e->etype);
			else setexpr(e, cat3("(~", e->s, ")"), e->etype);
		} else
			error("bad operand for not");
		return;
	case '[':
		setcons(e);
		return;
	/* The address of a variable. Its type is a new, nameless pointer type. */
	case '@':
		lex();
		designator(e, 0);
		if (!e->lval) error("variable expected after @");
		{
			int pt;
			/* no typedef here (we may be inside a C function): the
			   value only ever meets pointer variables */
			pt = newtype(TY_PTR);
			types[pt].tbase = e->etype;
			types[pt].temit = 1;
			setexpr(e, cat3("(&", e->s, ")"), pt);
		}
		return;
	case T_ID:
		designator(e, 0);
		return;
	}
	error("expression expected");
}

/* [a, b..c] as a set value */
setcons(e)
struct expr *e;
{
	struct expr a, b;
	char *s;
	int et;
	lex();
	/* Start with the empty set and wrap a call round it for each element. */
	s = "ps_sempty()";
	et = t_int;
	while (tok != ']') {
		expr(&a);
		if (!isordinal(a.etype)) error("ordinal expected in set");
		et = a.etype;
		if (accept(T_DOTDOT)) {
			expr(&b);
			s = cat5("ps_srange(", s, ",", intarg(&a), cat3(",", intarg(&b), ")"));
		} else
			s = cat5("ps_sadd(", s, ",", intarg(&a), ")");
		if (!accept(',')) break;
	}
	expect(']');
	k_settype(e, s, et);
}

int t_setany;  /* type of a set written out, made at first use */

/* Give e that type. It can be assigned to any set. */
k_settype(e, s, et)
struct expr *e; char *s; int et;
{
	if (!t_setany) {
		t_setany = newtype(TY_SET);
		types[t_setany].tbase = t_int;
		types[t_setany].temit = 1;
	}
	setexpr(e, s, t_setany);
}

/* ---- designators: variables, constants, calls, casts ---- */

/* find a with-field: returns the with slot, field in *fp */
withfield(name, fp)
char *name; int *fp;
{
	int i, f;
	for (i = nwith - 1; i >= 0; i--) {  /* the innermost with first */
		f = findfield(withtype[i], name);
		if (f >= 0) {
			*fp = f;
			return i;
		}
	}
	return -1;
}

/* asgn: called for the left side of := (function names mean the result) */
designator(e, asgn)
struct expr *e; int asgn;
{
	int s, w, f, k, t;
	char name[IDLEN + 1];
	struct sym *p;

	/* Everything that begins with a name. The fields of an open with come
	 * before all other names, and the special name Result after them.
	 */
	strcpy(name, tokstr);
	w = withfield(name, &f);
	if (w >= 0) {
		lex();
		setexpr(e, cat3(cname("W", withcid[w]), "->", cname("f", flds[f].scid)),
			flds[f].stype);
		e->lval = 1;
		selectors(e);
		return;
	}
	/* An ordinary name: what it stands for decides what may be done with it. */
	s = lookup(name);
	if (s < 0) {
		if (strcmp(name, "result") == 0) {
			k = curfuncbody();
			if (k < 0) error("Result outside a function");
			lex();
			setexpr(e, resref(k), syms[curfunc[k]].stype);
			e->lval = 1;
			selectors(e);
			return;
		}
		error2("'%s' not declared", name);
	}
	p = &syms[s];
	lex();
	switch (p->skind) {
	case S_CONST:
		if (p->sconst == 1) {
			setexpr(e, namepool + p->ssval, t_real);
			usesreal = 1;
		} else if (p->sconst == 2)
			setexpr(e, pstrlit(namepool + p->ssval, (int)p->sival), t_str);
		else
			setconst(e, p->sival, p->stype);
		return;
	/* A type used like a function converts a value: byte(x). */
	case S_TYPE:
		if (tok != '(') error("type used as a value");
		lex();
		{
			struct expr a;
			expr(&a);
			expect(')');
			t = p->stype;
			if (isordinal(t) && isordinal(a.etype)) {
				if (a.econst) setconst(e, a.v, t);
				else setexpr(e, cat5("((", ctype(t), ")(", a.s, "))"), t);
			} else if (kindof(t) == TY_PTR && (kindof(a.etype) == TY_PTR ||
				   kindof(a.etype) == TY_NIL)) {
				setexpr(e, cat5("((", ctype(t), ")(", a.s, "))"), t);
			} else if (kindof(t) == TY_REAL && isnum(a.etype)) {
				setexpr(e, cat3("((double)(", a.s, "))"), t);
			} else
				error("bad type cast");
		}
		return;
	case S_VAR:
	case S_VARP:
		setexpr(e, varref(s), p->stype);
		e->lval = 1;
		selectors(e);
		return;
	case S_FUNC:
		/* the function's own name on the left of := is its result */
		/* Inside function f, "f := 1" sets the result and everything else calls f
		 * again. asgn tells which of them this is.
		 */
		k = p->slev + 1;
		if (asgn && tok != '(' && k <= level && curfunc[k] == s) {
			setexpr(e, resref(k), p->stype);
			e->lval = 1;
			selectors(e);
			return;
		}
		callroutine(e, s);
		selectors(e);
		return;
	case S_PROC:
		error2("procedure '%s' used in an expression", name);
	case S_STD:  /* a function of the language itself */
		stdfunc(e, (int)p->sival);
		return;
	}
	error2("'%s' cannot be used here", name);
}

/* the innermost function body level, or -1 */
curfuncbody()
{
	int k;
	for (k = level; k >= 1; k--)
		if (curfunc[k] >= 0 && syms[curfunc[k]].skind == S_FUNC)
			return k;
	return -1;
}

/* [i,j]  .field  ^ */
/* What may follow a variable, in any number and order: an index, a field,
 * or the ^ of a pointer. Each one is added to the C text, and the type
 * becomes that of the part.
 */
selectors(e)
struct expr *e;
{
	struct expr ix;
	int t, f, k;
	for (;;) {
		t = basetype(e->etype);
		k = types[t].tkind;
		if (tok == '[') {
			lex();
			for (;;) {
				t = basetype(e->etype);
				k = types[t].tkind;
				expr(&ix);
				if (k == TY_STR) {
					if (!isint(ix.etype)) error("integer index expected");
					setexpr(e, cat4(e->s, "[", ix.s, "]"), t_char);
				} else if (k == TY_ARRAY) {
					int it;
					long lo;
					it = types[t].tindex;
					if (!isordinal(ix.etype)) error("ordinal index expected");
					lo = ordlo(it);
					/* C counts from 0, so the lower bound is taken off, at once if the
					 * index is a constant. Only constant indexes are checked.
					 */
					if (ix.econst && (ix.v < lo || ix.v > ordhi(it)))
						error("index out of range");
					if (ix.econst)
						setexpr(e, cat4(e->s, "[", nm(ix.v - lo), "]"), types[t].tbase);
					else if (lo == 0)
						setexpr(e, cat4(e->s, "[", ix.s, "]"), types[t].tbase);
					else
						setexpr(e, cat5(e->s, "[", ix.s, "-", cat2(nm(lo), "]")),
							types[t].tbase);
				} else
					error("array expected before '['");
				e->lval = 1;
				if (!accept(',')) break;
			}
			expect(']');
			continue;
		}
		/* Fields have a number of their own in C, so two records can use the same
		 * name.
		 */
		if (tok == '.') {
			lex();
			if (k != TY_REC) error("record expected before '.'");
			if (tok != T_ID) error("field name expected");
			f = findfield(t, tokstr);
			if (f < 0) error2("no field '%s'", tokstr);
			lex();
			setexpr(e, cat4(e->s, ".", cname("f", flds[f].scid), ""), flds[f].stype);
			e->lval = 1;
			continue;
		}
		if (tok == '^') {
			lex();
			if (k == TY_TEXT) error("file buffers are not supported");
			if (k != TY_PTR) error("pointer expected before '^'");
			setexpr(e, cat3("(*", e->s, ")"), types[t].tbase);
			e->lval = 1;
			continue;
		}
		return;
	}
}

/* ---- calls ---- */

/* the static link argument for a call of routine s */
char *linkarg(s)
int s;
{
	int k;
	k = syms[s].slev;	/* the routine lives in scope k */
	if (k == 0) return 0;
	return frameat(k);
}

/* argument list for routine s; returns the C argument text */
char *callargs(s)
int s;
{
	struct sym *p;
	struct expr a;
	char *r, *l, *one;
	int i, n, t;
	p = &syms[s];
	r = "";
	n = 0;
	/* A nested routine first gets the frame it lives in. */
	l = linkarg(s);
	if (l) {
		r = l;
		n++;
	}
	if (accept('(')) {
		for (i = 0; ; i++) {
			if (i >= p->snpar) error("too many arguments");
			t = pars[p->spar0 + i].ptype;
			/* A var parameter: pass the address. An array or string is an address
			 * already in C and gets a cast only.
			 */
			if (pars[p->spar0 + i].pbyref) {
				designator_arg(&a);
				if (!a.lval) error("variable expected for a var parameter");
				if (basetype(a.etype) != basetype(t) &&
				    !(kindof(t) == TY_STR && kindof(a.etype) == TY_STR))
					error("var parameter type mismatch");
				if (kindof(t) == TY_ARRAY || kindof(t) == TY_STR)
					one = cat5("((", ctype(t), " *)(", a.s, "))");
				else
					one = cat3("&(", a.s, ")");
			} else {
				/* A value parameter: evaluate it and change it to the declared type. */
				expr(&a);
				/* Arrays are always passed by address; the routine makes the copy. */
				if (kindof(t) == TY_ARRAY) {
					if (basetype(a.etype) != basetype(t)) error("array type mismatch");
					one = cat5("((", ctype(t), " *)(", a.s, "))");
				} else
					one = convert(&a, t);
			}
			r = n ? cat3(r, ", ", one) : one;
			n++;
			if (!accept(',')) break;
		}
		expect(')');
		i++;
	} else
		i = 0;
	/* There are no optional parameters. */
	if (i < p->snpar) error("too few arguments");
	return r;
}

/* a var argument: a plain designator */
designator_arg(e)
struct expr *e;
{
	if (tok != T_ID) error("variable expected");
	designator(e, 0);
}

/* Call a function or procedure and use what it returns. */
callroutine(e, s)
struct expr *e; int s;
{
	char *a;
	a = callargs(s);
	setexpr(e, cat4(cname("P", syms[s].scid), "(", a, ")"), syms[s].stype);
}

/* ---- builtin functions ---- */
/* The single argument of a built-in function, in parentheses. */
onearg(e)
struct expr *e;
{
	expect('(');
	expr(e);
	expect(')');
}

/* A call to built-in function b. The simple ones become C text and the rest
 * calls to the runtime (ps_...).
 */
stdfunc(e, b)
struct expr *e; int b;
{
	struct expr a, c, d;
	int k;
	switch (b) {
	case B_ABS:
	case B_SQR:
		onearg(&a);
		if (!isnum(a.etype)) error("number expected");
		k = kindof(a.etype);
		/* A function, not "x * x", because x could be a call and must be
		 * evaluated only once.
		 */
		if (b == B_SQR) {
			if (a.econst) { setconst(e, a.v * a.v, a.etype); return; }
			setexpr(e, cat5(k == TY_REAL ? "ps_rsqr(" : k == TY_LONG ?
				"ps_lsqr(" : "ps_isqr(", a.s, ")", "", ""), a.etype);
			return;
		}
		if (a.econst) { setconst(e, a.v < 0 ? -a.v : a.v, a.etype); return; }
		setexpr(e, cat3(k == TY_REAL ? "ps_rabs(" : k == TY_LONG ? "ps_labs(" :
			"ps_iabs(", a.s, ")"), a.etype);
		return;
	case B_ODD:
		onearg(&a);
		if (!isint(a.etype)) error("integer expected");
		setexpr(e, cat3("((", a.s, ") & 1)"), t_bool);
		return;
	/* In C these are numbers already, so a cast is all that is needed. */
	case B_ORD:
		onearg(&a);
		if (!isordinal(a.etype)) error("ordinal expected");
		if (a.econst) { setconst(e, a.v, kindof(a.etype) == TY_LONG ? t_long : t_int); return; }
		setexpr(e, kindof(a.etype) == TY_LONG ? a.s : cat3("((short)(", a.s, "))"),
			kindof(a.etype) == TY_LONG ? t_long : t_int);
		return;
	case B_CHR:
		onearg(&a);
		if (!isint(a.etype)) error("integer expected");
		if (a.econst) { setconst(e, a.v & 255, t_char); return; }
		setexpr(e, cat3("((unsigned char)(", a.s, "))"), t_char);
		return;
	/* Plus or minus one. At the end of the range this does not stop with an
	 * error.
	 */
	case B_SUCC:
	case B_PRED:
		onearg(&a);
		if (!isordinal(a.etype)) error("ordinal expected");
		if (a.econst) { setconst(e, a.v + (b == B_SUCC ? 1 : -1), a.etype); return; }
		setexpr(e, cat5("((", ctype(basetype(a.etype)), ")((", a.s,
			b == B_SUCC ? ")+1))" : ")-1))"), a.etype);
		return;
	case B_TRUNC:
	case B_ROUND:
		onearg(&a);
		if (!isnum(a.etype)) error("number expected");
		if (isint(a.etype)) { *e = a; return; }
		setexpr(e, cat3(b == B_TRUNC ? "ps_trunc(" : "ps_round(", a.s, ")"), t_long);
		return;
	case B_FRAC:
	case B_INT:
		onearg(&a);
		if (!isnum(a.etype)) error("number expected");
		setexpr(e, cat3(b == B_FRAC ? "ps_frac((double)(" : "ps_int((double)(",
			a.s, "))"), t_real);
		usesreal = 1;
		return;
	case B_SQRT: case B_SIN: case B_COS: case B_ARCTAN: case B_EXP: case B_LN:
		onearg(&a);
		if (!isnum(a.etype)) error("number expected");
		setexpr(e, cat4(b == B_SQRT ? "sqrt((double)(" : b == B_SIN ? "sin((double)(" :
			b == B_COS ? "cos((double)(" : b == B_ARCTAN ? "atan((double)(" :
			b == B_EXP ? "exp((double)(" : "log((double)(", a.s, "))", ""), t_real);
		usesreal = usesmath = 1;
		return;
	case B_PI:
		setexpr(e, "3.14159265358979", t_real);
		usesreal = 1;
		return;
	case B_LENGTH:  /* the length is the first byte */
		onearg(&a);
		if (kindof(a.etype) == TY_CHAR) { setconst(e, 1L, t_int); return; }
		if (kindof(a.etype) != TY_STR) error("string expected");
		setexpr(e, cat3("((short)(", a.s, ")[0])"), t_int);
		return;
	/* Three arguments, read here one by one. strof() lets a character be used
	 * for the string.
	 */
	case B_COPY:
		expect('(');
		expr(&a);
		expect(',');
		expr(&c);
		expect(',');
		expr(&d);
		expect(')');
		if (!isint(c.etype) || !isint(d.etype)) error("integer expected");
		setexpr(e, cat5("ps_copy(", strof(&a), ",", intarg(&c),
			cat3(",", intarg(&d), ")")), t_str);
		return;
	case B_POS:
		expect('(');
		expr(&a);
		expect(',');
		expr(&c);
		expect(')');
		setexpr(e, cat5("ps_pos(", strof(&a), ",", strof(&c), ")"), t_int);
		return;
	case B_CONCAT:
		expect('(');
		expr(&a);
		setexpr(e, strof(&a), t_str);
		while (accept(',')) {
			expr(&c);
			setexpr(e, cat5("ps_cat(", e->s, ",", strof(&c), ")"), t_str);
		}
		expect(')');
		return;
	case B_UPCASE:
		onearg(&a);
		if (kindof(a.etype) == TY_CHAR)
			setexpr(e, cat3("ps_upc(", a.s, ")"), t_char);
		else
			setexpr(e, cat3("ps_upstr(", strof(&a), ")"), t_str);
		return;
	/* Without an argument they ask about the standard input. */
	case B_EOF:
	case B_EOLN:
		if (accept('(')) {
			designator_arg(&a);
			if (kindof(a.etype) != TY_TEXT) error("text file expected");
			expect(')');
		} else
			setexpr(&a, "ps_in", t_text);
		setexpr(e, cat3(b == B_EOF ? "ps_eof(&" : "ps_eoln(&", a.s, ")"), t_bool);
		return;
	case B_RANDOM:
		if (accept('(')) {
			expr(&a);
			expect(')');
			if (!isint(a.etype)) error("integer expected");
			/* the runtime returns a long */
			setexpr(e, cat4(kindof(a.etype) == TY_LONG ? "(" : "((int)",
				"ps_random((long)(", a.s, ")))"), a.etype);
		} else {
			setexpr(e, "ps_rrandom()", t_real);
			usesreal = 1;
		}
		return;
	case B_PARAMCOUNT:
		setexpr(e, "ps_argc", t_int);
		return;
	case B_PARAMSTR:
		onearg(&a);
		setexpr(e, cat3("ps_argv(", intarg(&a), ")"), t_str);
		return;
	/* The name can be that of a type or of a variable. C does the counting. */
	case B_SIZEOF:
		expect('(');
		if (tok != T_ID) error("type or variable expected");
		k = lookup(tokstr);
		if (k >= 0 && syms[k].skind == S_TYPE) {
			ensure(syms[k].stype);
			setexpr(e, cat3("((short)sizeof(", ctype(syms[k].stype), "))"), t_int);
			lex();
		} else {
			designator(&a, 0);
			setexpr(e, cat3("((short)sizeof(", a.s, "))"), t_int);
		}
		expect(')');
		return;
	/* There is no way to ask Coherent for a waiting key: always false. */
	case B_KEYPRESSED:
		setexpr(e, "0", t_bool);
		return;
	}
	error("procedure used in an expression");
}

/* builtin table: name, code, is-function */
struct stdent {
	char *stn;
	int stc;
} stdtab[] = {
	"abs", B_ABS, "sqr", B_SQR, "odd", B_ODD, "ord", B_ORD, "chr", B_CHR,
	"succ", B_SUCC, "pred", B_PRED, "trunc", B_TRUNC, "round", B_ROUND,
	"sqrt", B_SQRT, "sin", B_SIN, "cos", B_COS, "arctan", B_ARCTAN,
	"exp", B_EXP, "ln", B_LN, "length", B_LENGTH, "copy", B_COPY,
	"pos", B_POS, "concat", B_CONCAT, "upcase", B_UPCASE, "eof", B_EOF,
	"eoln", B_EOLN, "random", B_RANDOM, "paramcount", B_PARAMCOUNT,
	"paramstr", B_PARAMSTR, "sizeof", B_SIZEOF, "frac", B_FRAC,
	"int", B_INT, "pi", B_PI, "keypressed", B_KEYPRESSED,
	"write", B_WRITE, "writeln", B_WRITELN, "read", B_READ,
	"readln", B_READLN, "new", B_NEW, "dispose", B_DISPOSE, "inc", B_INC,
	"dec", B_DEC, "halt", B_HALT, "exit", B_EXIT, "delete", B_DELETE,
	"insert", B_INSERT, "str", B_STR, "val", B_VAL, "assign", B_ASSIGN,
	"reset", B_RESET, "rewrite", B_REWRITE, "close", B_CLOSE,
	"randomize", B_RANDOMIZE, "append", B_APPEND, "page", B_PAGE,
	0, 0
};

/* predeclared names at level 0 */
stdinit()
{
	struct stdent *p;
	int s;
	/* These are ordinary symbols in the outermost scope, so a program may use
	 * the names for something else.
	 */
	for (p = stdtab; p->stn; p++) {
		s = newsym(p->stn, S_STD, t_void);
		syms[s].sival = p->stc;
	}
	s = newsym("integer", S_TYPE, t_int);
	s = newsym("longint", S_TYPE, t_long);
	s = newsym("char", S_TYPE, t_char);
	s = newsym("boolean", S_TYPE, t_bool);
	s = newsym("real", S_TYPE, t_real);
	s = newsym("double", S_TYPE, t_real);
	s = newsym("text", S_TYPE, t_text);
	{
		int b;
		/* byte is a range of integer. word does not fit 16 bits with a sign, so
		 * it is a range of longint and takes four bytes.
		 */
		b = newtype(TY_SUBR);
		types[b].tbase = t_int;
		types[b].tlo = 0;
		types[b].thi = 255;
		newsym("byte", S_TYPE, b);
		b = newtype(TY_SUBR);
		types[b].tbase = t_long;
		types[b].tlo = 0;
		types[b].thi = 65535L;
		newsym("word", S_TYPE, b);
	}
	s = newsym("true", S_CONST, t_bool);
	syms[s].sival = 1;
	s = newsym("false", S_CONST, t_bool);
	syms[s].sival = 0;
	s = newsym("maxint", S_CONST, t_int);
	syms[s].sival = 32767;
	s = newsym("maxlongint", S_CONST, t_long);
	syms[s].sival = 2147483647L;
	s = newsym("input", S_VAR, t_text);
	syms[s].scid = -1;
	s = newsym("output", S_VAR, t_text);
	syms[s].scid = -2;
	npredef = nsyms;  /* all below this may be redeclared */
}

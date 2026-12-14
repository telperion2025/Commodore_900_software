/*
 * pclex.c - pas900: lexer, errors, text arena, symbol and type tables,
 * C typedef emission.
 */
#include "pc.h"

struct type types[MAXTYPE];
struct sym syms[MAXSYM];
struct param pars[MAXPAR];
struct sym flds[MAXFLD];
int ntypes, nsyms, npars, nflds;
char namepool[NAMEPOOL];
int namelen;
int tok;
char tokstr[STRMAX + 2];
int toklen;
long tokint;
int lineno = 1;
FILE *src;
FILE *out;
extern char cfile[];
char *srcname;
int level;
int cidseq = 1;
int t_int, t_long, t_char, t_bool, t_real, t_str, t_text, t_nil, t_void;
int curfunc[MAXLEV + 1];

/* ---- errors ---- */
error(m)
char *m;
{
	fprintf(stderr, "%s:%d: %s\n", srcname, lineno, m);
	if (out) {
		fclose(out);
		unlink(cfile);		/* no half-written C left behind */
	}
	exit(1);
}

error2(m, a)
char *m, *a;
{
	char buf[120];
	sprintf(buf, m, a);
	error(buf);
}

/* ---- the expression text arena (mark/release) ---- */
char arena[ARENA];
int atop;

char *aalloc(n)
int n;
{
	char *p;
	if (atop + n > ARENA) error("expression too complex");
	p = arena + atop;
	atop += n;
	return p;
}

amark() { return atop; }

arelease(m)
int m;
{
	atop = m;
}

char *cat5(a, b, c, d, e)
char *a, *b, *c, *d, *e;
{
	char *p;
	p = aalloc(strlen(a) + strlen(b) + strlen(c) + strlen(d) + strlen(e) + 1);
	strcpy(p, a);
	strcat(p, b);
	strcat(p, c);
	strcat(p, d);
	strcat(p, e);
	return p;
}

char *cat4(a, b, c, d) char *a, *b, *c, *d; { return cat5(a, b, c, d, ""); }
char *cat3(a, b, c) char *a, *b, *c; { return cat5(a, b, c, "", ""); }
char *cat2(a, b) char *a, *b; { return cat5(a, b, "", "", ""); }

/* a number as arena text */
char *nm_(v)
long v;
{
	char buf[16];
	if (v == -2147483648L)
		return cat2("(-2147483647L-1)", "");
	if (v > 32767 || v < -32767)
		sprintf(buf, "%ldL", v);
	else
		sprintf(buf, "%ld", v);
	return cat2(buf, "");
}

/* a C identifier: prefix + number */
char *cname(pfx, n)
char *pfx; int n;
{
	char buf[12];
	sprintf(buf, "%s%d", pfx, n);
	return cat2(buf, "");
}

/* ---- names ---- */
addname(s)
char *s;
{
	int n, p;
	n = strlen(s) + 1;
	if (namelen + n > NAMEPOOL) error("too many identifiers");
	p = namelen;
	strcpy(namepool + p, s);
	namelen += n;
	return p;
}

/* ---- lexer ---- */
struct kw {
	char *kws;
	int kwt;
} kwtab[] = {
	"and", K_AND, "array", K_ARRAY, "begin", K_BEGIN, "case", K_CASE,
	"const", K_CONST, "div", K_DIV, "do", K_DO, "downto", K_DOWNTO,
	"else", K_ELSE, "end", K_END, "file", K_FILE, "for", K_FOR,
	"function", K_FUNCTION, "goto", K_GOTO, "if", K_IF, "in", K_IN,
	"label", K_LABEL, "mod", K_MOD, "nil", K_NIL, "not", K_NOT,
	"of", K_OF, "or", K_OR, "packed", K_PACKED, "procedure", K_PROCEDURE,
	"program", K_PROGRAM, "record", K_RECORD, "repeat", K_REPEAT,
	"set", K_SET, "then", K_THEN, "to", K_TO, "type", K_TYPE,
	"until", K_UNTIL, "var", K_VAR, "while", K_WHILE, "with", K_WITH,
	"xor", K_XOR, "shl", K_SHL, "shr", K_SHR, "forward", K_FORWARD,
	"otherwise", K_OTHERWISE, "string", K_STRING,
	0, 0
};

int peekc = -2;
int pendots;

rdc()
{
	int c;
	if (peekc != -2) {
		c = peekc;
		peekc = -2;
	} else
		c = getc(src);
	if (c == '\n') lineno++;
	return c;
}

unrdc(c)
int c;
{
	if (c == '\n') lineno--;
	peekc = c;
}

lowc(c)
int c;
{
	return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

isid(c)
int c;
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
		(c >= '0' && c <= '9');
}

isdig(c)
int c;
{
	return c >= '0' && c <= '9';
}

/* skip blanks and comments */
skipws()
{
	int c, d, depth;
	for (;;) {
		c = rdc();
		if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f')
			continue;
		if (c == '{') {
			if ((c = rdc()) == '$') {	/* compiler directive: ignored */
			}
			while (c != '}') {
				if (c == EOF) error("unterminated comment");
				c = rdc();
			}
			continue;
		}
		if (c == '(') {
			d = rdc();
			if (d == '*') {
				depth = 0;
				c = rdc();
				for (;;) {
					if (c == EOF) error("unterminated comment");
					if (c == '*') {
						c = rdc();
						if (c == ')') break;
						continue;
					}
					c = rdc();
				}
				continue;
			}
			unrdc(d);
			return '(';
		}
		if (c == '/') {
			d = rdc();
			if (d == '/') {
				while (c != '\n' && c != EOF) c = rdc();
				continue;
			}
			unrdc(d);
			return '/';
		}
		return c;
	}
}

/* read a quoted string and #nn codes into tokstr */
lexstr(c)
int c;
{
	toklen = 0;
	for (;;) {
		if (c == '\'') {
			for (;;) {
				c = rdc();
				if (c == EOF || c == '\n') error("unterminated string");
				if (c == '\'') {
					c = rdc();
					if (c != '\'') break;
				}
				if (toklen >= STRMAX) error("string too long");
				tokstr[toklen++] = c;
			}
		} else if (c == '#') {
			long v;
			c = rdc();
			v = 0;
			if (c == '$') {
				c = rdc();
				while (isdig(c) || (lowc(c) >= 'a' && lowc(c) <= 'f')) {
					v = v * 16 + (isdig(c) ? c - '0' : lowc(c) - 'a' + 10);
					c = rdc();
				}
			} else
				while (isdig(c)) {
					v = v * 10 + c - '0';
					c = rdc();
				}
			if (toklen >= STRMAX) error("string too long");
			tokstr[toklen++] = v;
		} else
			break;
	}
	unrdc(c);
	tokstr[toklen] = 0;
	tok = T_STR;
}

next()
{
	int c, d, i;
	struct kw *k;

	c = skipws();
	if (c == EOF) {
		tok = T_EOF;
		return;
	}
	if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_') {
		i = 0;
		while (isid(c)) {
			if (i < IDLEN) tokstr[i++] = lowc(c);
			c = rdc();
		}
		unrdc(c);
		tokstr[i] = 0;
		for (k = kwtab; k->kws; k++)
			if (strcmp(k->kws, tokstr) == 0) {
				tok = k->kwt;
				return;
			}
		tok = T_ID;
		return;
	}
	if (isdig(c) || c == '$') {
		i = 0;
		tokint = 0;
		if (c == '$') {
			c = rdc();
			while (isdig(c) || (lowc(c) >= 'a' && lowc(c) <= 'f')) {
				tokint = tokint * 16 + (isdig(c) ? c - '0' : lowc(c) - 'a' + 10);
				c = rdc();
			}
			unrdc(c);
			tok = T_INT;
			return;
		}
		while (isdig(c)) {
			tokstr[i++] = c;
			tokint = tokint * 10 + c - '0';
			c = rdc();
		}
		tok = T_INT;
		if (c == '.') {
			d = rdc();
			if (d == '.') {		/* 1..5: both dots are eaten */
				pendots = 1;
				tokstr[i] = 0;
				return;
			}
			if (!isdig(d)) error("digit expected after '.'");
			tokstr[i++] = '.';
			while (isdig(d)) {
				if (i < 30) tokstr[i++] = d;
				d = rdc();
			}
			c = d;
			tok = T_REAL;
		}
		if (c == 'e' || c == 'E') {
			if (tok == T_INT) tokstr[i++] = '.', tokstr[i++] = '0';
			tokstr[i++] = 'e';
			c = rdc();
			if (c == '+' || c == '-') {
				tokstr[i++] = c;
				c = rdc();
			}
			if (!isdig(c)) error("bad exponent");
			while (isdig(c)) {
				if (i < 30) tokstr[i++] = c;
				c = rdc();
			}
			tok = T_REAL;
		}
		unrdc(c);
		tokstr[i] = 0;
		return;
	}
	if (c == '\'' || c == '#') {
		lexstr(c);
		return;
	}
	d = rdc();
	if (c == ':' && d == '=') { tok = T_ASSIGN; return; }
	if (c == '<' && d == '=') { tok = T_LE; return; }
	if (c == '>' && d == '=') { tok = T_GE; return; }
	if (c == '<' && d == '>') { tok = T_NE; return; }
	if (c == '.' && d == '.') { tok = T_DOTDOT; return; }
	if (c == '(' && d == '.') { tok = '['; return; }
	if (c == '.' && d == ')') { tok = ']'; return; }
	unrdc(d);
	tok = c;
}

/* the real lexer: handles the "1..5" case where the number ate a dot */
lex()
{
	if (pendots) {
		pendots = 0;
		tok = T_DOTDOT;
		return;
	}
	next();
}

char *tokname(t)
int t;
{
	static char buf[8];
	struct kw *k;
	switch (t) {
	case T_EOF: return "end of file";
	case T_ID: return "identifier";
	case T_INT: return "number";
	case T_REAL: return "number";
	case T_STR: return "string";
	case T_ASSIGN: return ":=";
	case T_LE: return "<=";
	case T_GE: return ">=";
	case T_NE: return "<>";
	case T_DOTDOT: return "..";
	}
	for (k = kwtab; k->kws; k++)
		if (k->kwt == t) return k->kws;
	buf[0] = '\'';
	buf[1] = t;
	buf[2] = '\'';
	buf[3] = 0;
	return buf;
}

expect(t)
int t;
{
	char buf[60];
	if (tok != t) {
		sprintf(buf, "%s expected", tokname(t));
		error(buf);
	}
	lex();
}

accept(t)
int t;
{
	if (tok == t) {
		lex();
		return 1;
	}
	return 0;
}

/* ---- types ---- */
newtype(kind)
int kind;
{
	struct type *t;
	if (ntypes >= MAXTYPE) error("too many types");
	t = &types[ntypes];
	t->tkind = kind;
	t->temit = 0;
	t->tbase = 0;
	t->tindex = 0;
	t->tlo = t->thi = 0;
	t->tfld0 = t->tnfld = 0;
	t->tptr = -1;
	t->tcid = cidseq++;
	return ntypes++;
}

/* strip subranges; enums stay enums */
basetype(t)
int t;
{
	while (types[t].tkind == TY_SUBR) t = types[t].tbase;
	return t;
}

kindof(t)
int t;
{
	return types[basetype(t)].tkind;
}

isordinal(t)
int t;
{
	int k;
	k = kindof(t);
	return k == TY_INT || k == TY_LONG || k == TY_CHAR || k == TY_BOOL ||
		k == TY_ENUM;
}

isint(t)
int t;
{
	int k;
	k = kindof(t);
	return k == TY_INT || k == TY_LONG;
}

isnum(t)
int t;
{
	return isint(t) || kindof(t) == TY_REAL;
}

/* bounds of an ordinal type */
long ordlo(t)
int t;
{
	switch (kindof(t)) {
	case TY_INT: if (types[t].tkind != TY_SUBR) return -32768L; break;
	case TY_LONG: if (types[t].tkind != TY_SUBR) return -2147483647L - 1; break;
	case TY_CHAR: if (types[t].tkind != TY_SUBR) return 0; break;
	case TY_BOOL: if (types[t].tkind != TY_SUBR) return 0; break;
	}
	return types[t].tlo;
}

long ordhi(t)
int t;
{
	switch (kindof(t)) {
	case TY_INT: if (types[t].tkind != TY_SUBR) return 32767; break;
	case TY_LONG: if (types[t].tkind != TY_SUBR) return 2147483647L; break;
	case TY_CHAR: if (types[t].tkind != TY_SUBR) return 255; break;
	case TY_BOOL: if (types[t].tkind != TY_SUBR) return 1; break;
	}
	return types[t].thi;
}

/* the C type name of t (after ensure(t)) */
char *ctype(t)
int t;
{
	struct type *p;
	p = &types[t];
	switch (p->tkind) {
	case TY_INT: return "short";
	case TY_LONG: return "long";
	case TY_CHAR: return "unsigned char";
	case TY_BOOL: return "char";
	case TY_REAL: return "double";
	case TY_ENUM: return p->thi > 255 ? "short" : "unsigned char";
	case TY_SUBR:
		if (kindof(t) == TY_INT && p->tlo >= 0 && p->thi <= 255)
			return "unsigned char";
		return ctype(p->tbase);
	case TY_SET: return "struct pset";
	case TY_TEXT: return "struct pfile";
	case TY_NIL: return "char *";
	case TY_VOID: return "int";
	}
	return cname("T", p->tcid);
}

/* write the typedef for t (and what it needs) unless already written */
ensure(t)
int t;
{
	struct type *p;
	int i, tt;
	p = &types[t];
	if (p->temit) return;
	switch (p->tkind) {
	case TY_STR:
		p->temit = 1;
		fprintf(out, "typedef unsigned char T%d[%ld];\n", p->tcid, p->thi + 1);
		return;
	case TY_ARRAY:
		p->temit = 1;
		ensure(p->tbase);
		fprintf(out, "typedef %s T%d[%ld];\n", ctype(p->tbase), p->tcid,
			ordhi(p->tindex) - ordlo(p->tindex) + 1);
		return;
	case TY_REC:
		p->temit = 1;
		for (i = 0; i < p->tnfld; i++)
			ensure(flds[p->tfld0 + i].stype);
		fprintf(out, "typedef struct S%d {\n", p->tcid);
		for (i = 0; i < p->tnfld; i++)
			fprintf(out, "\t%s f%d;\t/* %s */\n", ctype(flds[p->tfld0 + i].stype),
				flds[p->tfld0 + i].scid, namepool + flds[p->tfld0 + i].sname);
		if (p->tnfld == 0) fprintf(out, "\tchar d%d;\n", p->tcid);
		fprintf(out, "} T%d;\n", p->tcid);
		return;
	case TY_PTR:
		if (p->tptr >= 0) return;	/* unresolved forward: later */
		p->temit = 1;
		tt = p->tbase;
		if (types[tt].tkind == TY_REC)
			fprintf(out, "typedef struct S%d *T%d;\n", types[tt].tcid, p->tcid);
		else {
			ensure(tt);
			fprintf(out, "typedef %s *T%d;\n", ctype(tt), p->tcid);
		}
		return;
	case TY_SUBR:
		ensure(p->tbase);
		p->temit = 1;
		return;
	}
	p->temit = 1;
}

/* write every type created so far that has no typedef yet */
int tflushed;
flushtypes()
{
	int i;
	for (i = tflushed; i < ntypes; i++) {
		if (types[i].tkind == TY_PTR && types[i].tptr >= 0)
			return;		/* still forward: stop here */
		ensure(i);
		tflushed = i + 1;
	}
}

/* ---- symbols ---- */
newsym(name, kind, type)
char *name; int kind, type;
{
	struct sym *s;
	if (nsyms >= MAXSYM) error("too many symbols");
	s = &syms[nsyms];
	s->sname = addname(name);
	s->skind = kind;
	s->slev = level;
	s->stype = type;
	s->scid = cidseq++;
	s->sival = 0;
	s->spar0 = s->snpar = 0;
	s->sfwd = 0;
	s->sconst = 0;
	s->ssval = 0;
	return nsyms++;
}

/* symbols of the current scope start here */
int scopebase[MAXLEV + 2];
int npredef;		/* symbols below this are predeclared */

/* look a name up in all visible scopes */
lookup(name)
char *name;
{
	int i;
	for (i = nsyms - 1; i >= 0; i--)
		if (strcmp(namepool + syms[i].sname, name) == 0)
			return i;
	return -1;
}

/* a new record field (fields live in flds[], outside the scopes) */
newfield(name, type)
char *name; int type;
{
	struct sym *s;
	if (nflds >= MAXFLD) error("too many record fields");
	s = &flds[nflds];
	s->sname = addname(name);
	s->skind = S_FIELD;
	s->stype = type;
	s->scid = cidseq++;
	return nflds++;
}

/* is name declared in the innermost scope already? */
inscope(name)
char *name;
{
	int i;
	/* predeclared names (builtins, integer, true ...) may be redeclared */
	for (i = nsyms - 1; i >= scopebase[level] && i >= npredef; i--)
		if (strcmp(namepool + syms[i].sname, name) == 0)
			return 1;
	return 0;
}

/* declare a new name in the current scope */
declare(name, kind, type)
char *name; int kind, type;
{
	if (inscope(name)) error2("'%s' declared twice", name);
	return newsym(name, kind, type);
}

/* field lookup in record type rt; -1 if none */
findfield(rt, name)
int rt; char *name;
{
	int i;
	struct type *p;
	p = &types[rt];
	for (i = 0; i < p->tnfld; i++)
		if (strcmp(namepool + flds[p->tfld0 + i].sname, name) == 0)
			return p->tfld0 + i;
	return -1;
}

openscope()
{
	if (level >= MAXLEV) error("routines nested too deep");
	level++;
	scopebase[level] = nsyms;
}

closescope()
{
	nsyms = scopebase[level];
	level--;
}

/* ---- constants as C text ---- */
/* a Pascal string as a C string literal with the length byte in front */
char *pstrlit(s, n)
char *s; int n;
{
	char *p, *q;
	int i, c;
	p = aalloc(n * 4 + 24);
	q = p;
	strcpy(q, "(unsigned char *)\"");
	q += strlen(q);
	sprintf(q, "\\%03o", n);
	q += 4;
	for (i = 0; i < n; i++) {
		c = s[i] & 255;
		if (c == '"' || c == '\\') {
			*q++ = '\\';
			*q++ = c;
		} else if (c < 32 || c > 126 || c == '?') {
			sprintf(q, "\\%03o", c);
			q += 4;
		} else
			*q++ = c;
	}
	*q++ = '"';
	*q = 0;
	return p;
}

/* ---- start-up ---- */
lexinit(f, name)
FILE *f; char *name;
{
	src = f;
	srcname = name;
	t_int = newtype(TY_INT);
	t_long = newtype(TY_LONG);
	t_char = newtype(TY_CHAR);
	t_bool = newtype(TY_BOOL);
	t_real = newtype(TY_REAL);
	t_str = newtype(TY_STR);
	types[t_str].thi = STRMAX;
	t_text = newtype(TY_TEXT);
	t_nil = newtype(TY_NIL);
	t_void = newtype(TY_VOID);
	lex();
}

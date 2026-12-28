/*
 * pcstmt.c - pas900: declarations, routines, statements, the program,
 * and main() (the driver that runs Coherent's cc).
 */
#include "pc.h"

extern int withtype[], withcid[], nwith, usesreal, usesmath;
extern char *srcname;
extern int npredef;
int frameout[MAXLEV + 1];  /* frame struct written for this level */
int i_;  /* loop counter of block() */
/* the last string literal read (for string constants) */
char lastlit[STRMAX + 1];
int lastlitlen;	/* its length */
int seq;			/* temporaries: L<n>, C<n>, W<n> */
int indent = 1;  /* tabs before each line of C */

/* builtin procedure codes (must match pcexpr.c) */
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

/* one line of C at the current indent */
emit(s)
char *s;
{
	int i;
	for (i = 0; i < indent; i++) putc('\t', out);
	fputs(s, out);
	putc('\n', out);
}

/* ---- constants ---- */
/* Read a constant with a countable value. Its type goes to *t. */
long constord(t)
int *t;
{
	struct expr e;
	int m;
	m = amark();
	expr(&e);
	if (!e.econst) error("constant expected");
	*t = e.etype;
	arelease(m);
	return e.v;
}

/* A variable goes into the frame of its routine, and that is written before
 * the first nested routine: too late for one declared after it.
 */
framecheck()
{
	if (level > 0 && frameout[level])
		error("declare variables before the nested routines");
}

constdecl()
{
	char name[IDLEN + 1];
	struct expr e;
	int s, m, t;
	/* const a = 1; or, with a type, const a: integer = 1; which is really a
	 * variable that starts with a value.
	 */
	lex();
	while (tok == T_ID) {
		strcpy(name, tokstr);
		lex();
		if (accept(':')) {		/* typed constant: an initialised variable */
			t = typedef_();
			expect('=');
			m = amark();
			expr(&e);
			framecheck();
			s = declare(name, S_VAR, t);
			flushtypes();
			/* C can initialise a global in its declaration, except for strings and
			 * anything calculated. Those are set at the start of the body.
			 */
			if (level == 0) {
				ensure(t);
				if (kindof(t) == TY_STR || !e.econst) {
					fprintf(out, "%s G%d;\t/* %s */\n", ctype(t), syms[s].scid, name);
					addinit(s, convert(&e, t));
				} else
					fprintf(out, "%s G%d = %s;\t/* %s */\n", ctype(t), syms[s].scid,
						convert(&e, t), name);
			} else
				addinit(s, convert(&e, t));
			arelease(m);
			expect(';');
			continue;
		}
		expect('=');
		m = amark();
		expr(&e);
		/* A true constant: only its value is kept, and no C is written. */
		s = declare(name, S_CONST, e.etype);
		if (e.econst)
			syms[s].sival = e.v;
		else if (kindof(e.etype) == TY_REAL && tokrealtext(&e)) {
			syms[s].sconst = 1;
			syms[s].ssval = addname(e.s);
		} else if (kindof(e.etype) == TY_STR && e.s[0] == '(') {
			/* a literal: keep its Pascal text */
			syms[s].sconst = 2;
			syms[s].ssval = addname(lastlit);
			syms[s].sival = lastlitlen;
		} else
			error("constant expected");
		arelease(m);
		expect(';');
	}
}

/* is e real constant text (digits, '.', 'e', sign, parentheses)? */
tokrealtext(e)
struct expr *e;
{
	char *p;
	for (p = e->s; *p; p++)
		if (!(isdig(*p) || *p == '.' || *p == 'e' || *p == '-' || *p == '+' ||
		      *p == '(' || *p == ')' || *p == ' '))
			return 0;
	return 1;
}


/* initialisers of typed constants inside routines, and of strings */
int initsym[64];  /* the variables to be set */
char *inittext[64];  /* the C text for each */
int ninit;  /* how many */
char initpool[1500];  /* the texts: the arena is cut back too soon */
int initlen;

/* Remember that variable s must be set to text. */
addinit(s, text)
int s; char *text;
{
	int n;
	n = strlen(text) + 1;
	if (ninit >= 64 || initlen + n > 1500) error("too many typed constants");
	strcpy(initpool + initlen, text);
	initsym[ninit] = s;
	inittext[ninit] = initpool + initlen;
	initlen += n;
	ninit++;
}

/* emit and drop the initialisers that belong to the current level */
doinits()
{
	int i, j, s;
	char buf[40];
	j = 0;
	for (i = 0; i < ninit; i++) {
		s = initsym[i];
		if (s < nsyms && syms[s].slev == level) {
			if (kindof(syms[s].stype) == TY_STR)
				emit(cat5("ps_sassign(", varref(s), ",", nm(types[basetype(syms[s].stype)].thi),
					cat3(",", inittext[i], ");")));
			else
				emit(cat4(varref(s), " = ", inittext[i], ";"));
		} else {
			initsym[j] = initsym[i];
			inittext[j] = inittext[i];
			j++;
		}
	}
	ninit = j;
}

/* ---- types ---- */
/* Names separated by commas, as in "a, b, c: integer". Returns how many. */
idlist(names, max)
char names[][IDLEN + 1]; int max;
{
	int n;
	n = 0;
	for (;;) {
		if (tok != T_ID) error("identifier expected");
		if (n >= max) error("too many names in one declaration");
		strcpy(names[n++], tokstr);
		lex();
		if (!accept(',')) break;
	}
	return n;
}

/* a type denoter; returns the type index */
typedef_()
{
	int t, s, it, et, a, k;
	long lo, hi;
	int lt, ht;
	char name[IDLEN + 1];

	accept(K_PACKED);  /* makes no difference here */
	switch (tok) {
	case K_STRING:
		lex();
		if (accept('[')) {
			hi = constord(&lt);
			expect(']');
			if (hi < 1 || hi > STRMAX) error("string length must be 1..255");
			t = newtype(TY_STR);
			types[t].thi = hi;
			return t;
		}
		return t_str;
	/* A pointer may name a type that comes later. Then the name is kept, and
	 * typedecl() looks it up at the end of the type section.
	 */
	case '^':
		lex();
		if (tok != T_ID) error("type name expected after ^");
		t = newtype(TY_PTR);
		s = lookup(tokstr);
		if (s >= 0 && syms[s].skind == S_TYPE)
			types[t].tbase = syms[s].stype;
		else
			types[t].tptr = addname(tokstr);	/* forward */
		lex();
		return t;
	case K_ARRAY:
		lex();
		expect('[');
		return arraytype();
	case K_RECORD:
		lex();
		t = newtype(TY_REC);
		types[t].tfld0 = nflds;
		fieldlist(t);
		expect(K_END);
		return t;
	case K_SET:
		lex();
		expect(K_OF);
		et = typedef_();
		if (!isordinal(et) || ordlo(et) < 0 || ordhi(et) > 255)
			error("set base must be an ordinal in 0..255");
		t = newtype(TY_SET);
		types[t].tbase = et;
		return t;
	case K_FILE:
		error("only text files are supported");
	/* An enumeration. Its values are constants numbered from 0. */
	case '(':
		lex();
		t = newtype(TY_ENUM);
		k = 0;
		for (;;) {
			if (tok != T_ID) error("identifier expected");
			s = declare(tokstr, S_CONST, t);
			syms[s].sival = k++;
			lex();
			if (!accept(',')) break;
		}
		expect(')');
		types[t].tlo = 0;
		types[t].thi = k - 1;
		return t;
	case T_ID:
		s = lookup(tokstr);
		if (s >= 0 && syms[s].skind == S_TYPE) {
			lex();
			return syms[s].stype;
		}
		break;
	}
	/* a subrange: const .. const */
	lo = constord(&lt);
	expect(T_DOTDOT);
	hi = constord(&ht);
	if (!isordinal(lt) || basetype(lt) != basetype(ht) && !(isint(lt) && isint(ht)))
		error("bad subrange");
	if (lo > hi) error("empty subrange");
	t = newtype(TY_SUBR);
	types[t].tbase = isint(lt) ? (lo < -32768L || hi > 32767 ? t_long : t_int) : basetype(lt);  /* long if 16 bits are too few */
	types[t].tlo = lo;
	types[t].thi = hi;
	return t;
}

/* after '[': index types, ']' of element */
arraytype()
{
	int it, et, t;
	long n;
	it = typedef_();
	if (!isordinal(it)) error("ordinal index type expected");
	n = ordhi(it) - ordlo(it) + 1;
	if (n > 32000L || n < 1) error("array too big");
	/* "array [a, b] of t" is short for "array [a] of array [b] of t". */
	if (accept(',')) {
		et = arraytype();
	} else {
		expect(']');
		expect(K_OF);
		et = typedef_();
	}
	t = newtype(TY_ARRAY);
	types[t].tindex = it;
	types[t].tbase = et;
	return t;
}

/* fields of record t up to END or ')'; variants are laid out flat */
fieldlist(t)
int t;
{
	char names[16][IDLEN + 1];
	int n, i, ft, s, lt;
	while (tok == T_ID) {
		n = idlist(names, 16);
		expect(':');
		ft = typedef_();
		for (i = 0; i < n; i++) {
			if (findfield(t, names[i]) >= 0) error2("field '%s' declared twice", names[i]);
			newfield(names[i], ft);
			types[t].tnfld++;
		}
		if (!accept(';')) break;
	}
	/* In Pascal the variants share memory. Here each has its own, which costs
	 * space, but a program that uses them properly sees no difference.
	 */
	if (accept(K_CASE)) {
		/* case [tag :] type of  c1, c2: (fields); ... */
		if (tok != T_ID) error("identifier expected");
		strcpy(names[0], tokstr);
		lex();
		if (accept(':')) {
			ft = typedef_();
			newfield(names[0], ft);
			types[t].tnfld++;
		} else {
			s = lookup(names[0]);
			if (s < 0 || syms[s].skind != S_TYPE) error("tag type expected");
		}
		expect(K_OF);
		while (tok != K_END && tok != ')') {
			for (;;) {
				constord(&lt);
				if (!accept(',')) break;
			}
			expect(':');
			expect('(');
			fieldlist(t);
			expect(')');
			if (!accept(';')) break;
		}
	}
}

/* The type section. */
typedecl()
{
	char name[IDLEN + 1];
	int t, s, i, f;
	lex();
	while (tok == T_ID) {
		strcpy(name, tokstr);
		lex();
		expect('=');
		t = typedef_();
		declare(name, S_TYPE, t);
		expect(';');
	}
	/* resolve forward pointers */
	for (i = 0; i < ntypes; i++)
		if (types[i].tkind == TY_PTR && types[i].tptr >= 0) {
			s = lookup(namepool + types[i].tptr);
			if (s < 0 || syms[s].skind != S_TYPE)
				error2("type '%s' not declared", namepool + types[i].tptr);
			types[i].tbase = syms[s].stype;
			types[i].tptr = -1;
		}
	flushtypes();
}

/* The var section. Globals are written at once. The variables of a routine
 * go into its frame, which emitframe() writes later.
 */
vardecl()
{
	char names[16][IDLEN + 1];
	int n, i, t, s;
	lex();
	while (tok == T_ID) {
		n = idlist(names, 16);
		expect(':');
		t = typedef_();
		flushtypes();
		framecheck();
		for (i = 0; i < n; i++) {
			s = declare(names[i], S_VAR, t);
			if (level == 0) {
				ensure(t);
				fprintf(out, "%s G%d;\t/* %s */\n", ctype(t), syms[s].scid, names[i]);
			}
		}
		expect(';');
	}
}

/* The label section. */
labeldecl()
{
	lex();
	for (;;) {
		if (tok != T_INT && tok != T_ID) error("label expected");
		declare(labelname(), S_LABEL, t_void);
		lex();
		if (!accept(',')) break;
	}
	expect(';');
}

/* the label in tok as a symbol name ("123" or the identifier) */
char *labelname()
{
	static char buf[IDLEN + 2];
	if (tok == T_INT) sprintf(buf, "%ld", tokint);
	else strcpy(buf, tokstr);
	return buf;
}

/* ---- routines ---- */

/* the C type of a parameter */
char *partype(t, byref)
int t, byref;
{
	int k;
	ensure(t);
	k = kindof(t);
	/* What a parameter looks like in C: arrays, files and strings come as an
	 * address.
	 */
	if (byref || k == TY_ARRAY || k == TY_TEXT)
		return cat2(ctype(t), " *");
	if (k == TY_STR) return "unsigned char *";
	return ctype(t);
}

/* the C return type of function s */
char *rettype(s)
int s;
{
	int t;
	t = syms[s].stype;
	if (syms[s].skind == S_PROC) return "int";
	if (kindof(t) == TY_STR) return "unsigned char *";
	ensure(t);
	return ctype(t);
}

/* write struct F<cid> for routine r whose scope is the current level */
emitframe(r)
int r;
{
	int i, k;
	struct sym *p;
	/* The frame must be written before the first nested routine, which uses
	 * it, or else before the routine's own body. So variables declared after a
	 * nested routine would come too late.
	 */
	if (frameout[level]) return;
	frameout[level] = 1;
	flushtypes();
	fprintf(out, "struct F%d {\t/* %s */\n", syms[r].scid, namepool + syms[r].sname);
	if (level >= 2)
		fprintf(out, "\tstruct F%d *u%d;\n", syms[curfunc[level - 1]].scid, syms[r].scid);
	if (syms[r].skind == S_FUNC)
		fprintf(out, "\t%s r%d;\n", ctype(syms[r].stype), syms[r].scid);
	k = 0;
	for (i = scopebase[level]; i < nsyms; i++) {
		p = &syms[i];
		if (p->skind == S_VAR) {
			ensure(p->stype);
			fprintf(out, "\t%s v%d;\t/* %s */\n", ctype(p->stype), p->scid,
				namepool + p->sname);
			k++;
		} else if (p->skind == S_VARP) {
			fprintf(out, "\t%s v%d;\t/* var %s */\n", partype(p->stype, 1), p->scid,
				namepool + p->sname);
			k++;
		}
	}
	if (k == 0 && level < 2 && syms[r].skind != S_FUNC)  /* C allows no empty struct */
		fprintf(out, "\tchar d%d;\n", syms[r].scid);
	fprintf(out, "};\n");
}

/* formal parameter list into pars[]; returns the count */
paramlist(r)
int r;
{
	char names[16][IDLEN + 1];
	int n, i, t, byref, s;
	syms[r].spar0 = npars;
	syms[r].snpar = 0;
	if (!accept('(')) return;
	for (;;) {
		byref = 0;
		if (accept(K_VAR)) byref = 1;
		else accept(K_CONST);  /* const is treated like a value */
		n = idlist(names, 16);
		expect(':');
		if (tok == K_ARRAY) error("give array parameters a type name");
		t = typedef_();
		if (kindof(t) == TY_TEXT) byref = 1;
		for (i = 0; i < n; i++) {
			if (npars >= MAXPAR) error("too many parameters");
			pars[npars].ptype = t;
			pars[npars].pbyref = byref;
			pars[npars].pname = addname(names[i]);
			npars++;
			syms[r].snpar++;
		}
		if (!accept(';')) break;
	}
	expect(')');
}

/* A procedure or function, with everything nested in it. */
routine()
{
	int isfunc, r, s, i, rt, fwd;
	char name[IDLEN + 1];
	char *ps, *pd;

	isfunc = tok == K_FUNCTION;
	lex();
	if (tok != T_ID) error("routine name expected");
	strcpy(name, tokstr);
	lex();
	/* a body for an earlier forward declaration? */
	r = -1;
	for (i = nsyms - 1; i >= scopebase[level] && i >= npredef; i--)
		if (strcmp(namepool + syms[i].sname, name) == 0) {
			r = i;
			break;
		}
	if (r >= 0) {
		if (!syms[r].sfwd || (syms[r].skind == S_FUNC) != isfunc)
			error2("'%s' declared twice", name);
		syms[r].sfwd = 0;
		/* The first list counts. The second one is read and thrown away. */
		if (tok == '(') {	/* repeated parameter list: skip it */
			int m;
			m = npars;
			s = syms[r].spar0;
			i = syms[r].snpar;
			paramlist(r);
			npars = m;
			syms[r].spar0 = s;
			syms[r].snpar = i;
		}
		if (isfunc && accept(':')) typedef_();
	} else {
		r = declare(name, isfunc ? S_FUNC : S_PROC, t_void);
		paramlist(r);
		if (isfunc) {
			expect(':');
			if (tok != T_ID && tok != K_STRING) error("result type expected");
			rt = typedef_();
			syms[r].stype = rt;
			if (kindof(rt) == TY_ARRAY || kindof(rt) == TY_TEXT)
				error("functions cannot return arrays or files");
		}
		flushtypes();
		/* Declare it in C before its body, so that calls from anywhere know what
		 * it returns.
		 */
		fprintf(out, "%s P%d();\t/* %s */\n", rettype(r), syms[r].scid, name);
	}
	expect(';');
	if (accept(K_FORWARD)) {
		syms[r].sfwd = 1;
		expect(';');
		return;
	}
	/* the body */
	/* Its parameters are the first names in the new scope; bodystart() relies
	 * on that.
	 */
	openscope();
	curfunc[level] = r;
	frameout[level] = 0;
	for (i = 0; i < syms[r].snpar; i++) {
		struct param *pp;
		pp = &pars[syms[r].spar0 + i];
		s = declare(namepool + pp->pname, pp->pbyref ? S_VARP : S_VAR, pp->ptype);
	}
	flushtypes();
	block(r);
	closescope();
	expect(';');
}

/* C function header and frame set-up for routine r (scope = level) */
bodystart(r)
int r;
{
	int i, n, first;
	struct sym *p;
	char *args;

	fprintf(out, "\n%s P%d(", rettype(r), syms[r].scid);
	first = 1;
	if (level >= 2) {
		fprintf(out, "up");
		first = 0;
	}
	n = syms[r].snpar;
	for (i = 0; i < n; i++) {
		fprintf(out, "%sa%d", first ? "" : ", ", syms[scopebase[level] + i].scid);
		first = 0;
	}
	fprintf(out, ")\n");
	if (level >= 2)
		fprintf(out, "struct F%d *up;\n", syms[curfunc[level - 1]].scid);
	for (i = 0; i < n; i++) {
		p = &syms[scopebase[level] + i];
		fprintf(out, "%s a%d;\n", partype(p->stype, p->skind == S_VARP), p->scid);
	}
	/* The frame starts as zeros, so unset variables are at least the same on
	 * every run. Then the arguments are copied into it.
	 */
	fprintf(out, "{\n\tstruct F%d F;\n", syms[r].scid);
	fprintf(out, "\tlong X[%d];\n", MAXIN);
	emit("ps_zero((char *)&F, sizeof(F));");
	if (level >= 2) fprintf(out, "\tF.u%d = up;\n", syms[r].scid);
	for (i = 0; i < n; i++) {
		p = &syms[scopebase[level] + i];
		if (p->skind == S_VARP || kindof(p->stype) == TY_TEXT)
			fprintf(out, "\tF.v%d = a%d;\n", p->scid, p->scid);
		else if (kindof(p->stype) == TY_STR)
			fprintf(out, "\tps_sassign(F.v%d, %ld, a%d);\n", p->scid,
				types[basetype(p->stype)].thi, p->scid);
		else if (kindof(p->stype) == TY_ARRAY)
			fprintf(out, "\tps_move((char *)F.v%d, (char *)a%d, sizeof(F.v%d));\n",
				p->scid, p->scid, p->scid);
		else
			fprintf(out, "\tF.v%d = a%d;\n", p->scid, p->scid);
	}
}

/* declarations then the compound statement */
block(r)
int r;
{
	/* The sections may come in any order and more than once. */
	for (;;) {
		switch (tok) {
		case K_LABEL: labeldecl(); continue;
		case K_CONST: constdecl(); continue;
		case K_TYPE: typedecl(); continue;
		case K_VAR: vardecl(); continue;
		case K_PROCEDURE:
		case K_FUNCTION:
			if (level > 0) emitframe(r);
			routine();
			continue;
		}
		break;
	}
	if (tok != K_BEGIN) error("begin expected");
	for (i_ = scopebase[level]; i_ < nsyms; i_++)
		if ((syms[i_].skind == S_PROC || syms[i_].skind == S_FUNC) && syms[i_].sfwd)
			error2("forward routine '%s' has no body", namepool + syms[i_].sname);
	/* Now everything is known: write the frame if need be and start the C
	 * function. The program itself becomes main().
	 */
	if (level > 0) {
		emitframe(r);
		bodystart(r);
	} else {
		fprintf(out, "\nmain(argc, argv)\nint argc; char **argv;\n{\n");
		fprintf(out, "\tlong X[%d];\n", MAXIN);
		emit("ps_init(argc, argv);");
	}
	doinits();
	lex();
	stmtlist(K_END);
	expect(K_END);
	fprintf(out, "Lexit: ;\n");  /* where exit jumps to */
	if (level == 0)
		emit("ps_exit(0);");
	else if (syms[r].skind == S_FUNC) {
		if (kindof(syms[r].stype) == TY_STR)
			fprintf(out, "\treturn ps_sret(F.r%d);\n", syms[r].scid);
		else
			fprintf(out, "\treturn F.r%d;\n", syms[r].scid);
	} else
		emit("return 0;");
	fprintf(out, "}\n");
}

/* ---- statements ---- */
/* Statements separated by semicolons, up to the word end. */
stmtlist(end)
int end;
{
	for (;;) {
		statement();
		if (accept(';')) continue;
		if (tok == end || tok == K_UNTIL || tok == K_END) return;
		error2("';' expected, found %s", tokname(tok));
	}
}

/* One statement. The C is written as the source is read; the arena is
 * emptied at the end, and earlier when a condition is out, since the body
 * may be long.
 */
statement()
{
	struct expr e, r;
	int s, m, k;
	char *t;

	m = amark();
	/* label prefix */
	if (tok == T_INT || tok == T_ID) {
		s = -1;
		if (tok == T_INT || ((s = lookup(tokstr)) >= 0 && syms[s].skind == S_LABEL)) {
			s = lookup(labelname());
			if (s < 0 || syms[s].skind != S_LABEL) error("undeclared label");
			fprintf(out, "Lab%s: ;\n", labelname());
			lex();
			expect(':');
		}
	}
	switch (tok) {
	case K_BEGIN:
		lex();
		stmtlist(K_END);
		expect(K_END);
		break;
	case K_IF:
		lex();
		expr(&e);
		if (kindof(e.etype) != TY_BOOL) error("boolean expected after if");
		emit(cat3("if (", e.s, ") {"));
		arelease(m);
		expect(K_THEN);
		indent++;
		statement();
		indent--;
		if (tok == K_ELSE) {
			lex();
			emit("} else {");
			indent++;
			statement();
			indent--;
		}
		emit("}");
		break;
	/* All these follow one pattern: write the C line that opens the block, let
	 * statement() write the body one tab further in, close the block.
	 */
	case K_WHILE:
		lex();
		expr(&e);
		if (kindof(e.etype) != TY_BOOL) error("boolean expected after while");
		emit(cat3("while (", e.s, ") {"));
		arelease(m);
		expect(K_DO);
		indent++;
		statement();
		indent--;
		emit("}");
		break;
	/* The condition is read after the body, just where C wants it. */
	case K_REPEAT:
		lex();
		emit("do {");
		indent++;
		stmtlist(K_UNTIL);
		indent--;
		expect(K_UNTIL);
		expr(&e);
		if (kindof(e.etype) != TY_BOOL) error("boolean expected after until");
		emit(cat3("} while (!", e.s, ");"));  /* until is the opposite of while */
		break;
	case K_FOR:
		forstmt();
		break;
	case K_CASE:
		casestmt();
		break;
	case K_WITH:
		withstmt();
		break;
	/* Only inside one routine, because a C goto cannot leave a function. */
	case K_GOTO:
		lex();
		s = lookup(labelname());
		if (s < 0 || syms[s].skind != S_LABEL) error("undeclared label");
		if (syms[s].slev != level) error("goto out of a routine is not supported");
		emit(cat3("goto Lab", labelname(), ";"));
		lex();
		break;
	/* A name can begin a call or an assignment. A with field hides a routine
	 * of the same name.
	 */
	case T_ID:
		s = lookup(tokstr);
		if (s >= 0 && syms[s].skind == S_STD && withfield_(tokstr) < 0) {
			lex();
			stdproc((int)syms[s].sival);
			break;
		}
		if (s >= 0 && syms[s].skind == S_PROC && withfield_(tokstr) < 0) {
			lex();
			emit(cat4(cname("P", syms[s].scid), "(", callargs(s), ");"));
			break;
		}
		designator(&e, 1);
		if (tok != T_ASSIGN) {
			if (s >= 0 && syms[s].skind == S_FUNC) {	/* call, result dropped */
				emit(cat2(e.s, ";"));
				break;
			}
			error(":= expected");
		}
		lex();
		if (!e.lval) error("cannot assign to this");
		expr(&r);
		assign(&e, &r);
		break;
	}
	arelease(m);
}

/* Is the name a field of an open with? */
withfield_(name)
char *name;
{
	int f;
	return withfield(name, &f);
}

/* dst := src */
assign(d, r)
struct expr *d, *r;
{
	int k;
	/* C can copy numbers, records and sets, but strings and arrays need a
	 * call.
	 */
	k = kindof(d->etype);
	if (k == TY_STR) {
		if (!isstrish(r->etype)) error("string expected");
		emit(cat5("ps_sassign(", d->s, ", ", nm(types[basetype(d->etype)].thi),
			cat3(", ", strof(r), ");")));
		return;
	}
	if (k == TY_ARRAY) {
		if (basetype(d->etype) != basetype(r->etype)) error("array type mismatch");
		emit(cat5("ps_move((char *)", d->s, ", (char *)", r->s,
			cat3(", sizeof(", d->s, "));")));
		return;
	}
	if (k == TY_TEXT) error("cannot assign files");
	emit(cat4(d->s, " = ", convert(r, d->etype), ";"));
}

forstmt()
{
	struct expr v, a, b;
	int down, n, k;
	char *lim;
	lex();
	if (tok != T_ID) error("loop variable expected");
	designator(&v, 0);
	if (!v.lval || !isordinal(v.etype)) error("ordinal loop variable expected");
	expect(T_ASSIGN);
	expr(&a);
	if (tok == K_TO) down = 0;
	else if (tok == K_DOWNTO) down = 1;
	else error("to or downto expected");
	lex();
	expr(&b);
	expect(K_DO);
	if (!isordinal(a.etype) || !isordinal(b.etype)) error("ordinal bounds expected");
	/* Pascal calculates the end value once, so it is kept in a variable of its
	 * own. The test comes before the counter changes: a loop up to the highest
	 * value of a type must stop, and not start again from the lowest.
	 */
	n = ++seq;
	lim = cname("L", n);
	emit(cat5("{ long ", lim, " = ", b.s, ";"));
	emit(cat4(v.s, " = ", a.s, ";"));
	emit(cat5("if (", v.s, down ? " >= " : " <= ", lim, ") for (;;) {"));
	indent++;
	statement();
	emit(cat5("if (", v.s, down ? " <= " : " >= ", lim, ") break;"));
	emit(cat3(v.s, down ? "--" : "++", ";"));
	indent--;
	emit("} }");
}

casestmt()
{
	struct expr e, a, b;
	int n, first, lt;
	char *c, *test, *one;
	long lo, hi;
	lex();
	expr(&e);
	if (!isordinal(e.etype)) error("ordinal expected after case");
	expect(K_OF);
	/* Turned into a chain of ifs. A C switch would need a case line for every
	 * value of a range.
	 */
	n = ++seq;
	c = cname("C", n);
	emit(cat5("{ long ", c, " = ", e.s, ";"));
	first = 1;
	while (tok != K_END && tok != K_ELSE && tok != K_OTHERWISE) {
		/* The constants of one branch, single values and ranges, joined by "or". */
		test = 0;
		for (;;) {
			lo = constord(&lt);
			if (accept(T_DOTDOT)) {
				hi = constord(&lt);
				one = cat5("(", c, " >= ", nm(lo), cat4(" && ", c, " <= ", cat2(nm(hi), ")")));
			} else
				one = cat4("(", c, " == ", cat2(nm(lo), ")"));
			test = test ? cat3(test, " || ", one) : one;
			if (!accept(',')) break;
		}
		expect(':');
		emit(cat4(first ? "if (" : "} else if (", test, ") {", ""));
		first = 0;
		indent++;
		statement();
		indent--;
		if (!accept(';')) break;
	}
	/* Without this part, a value that fits no branch does nothing. */
	if (tok == K_ELSE || tok == K_OTHERWISE) {
		lex();
		emit(first ? "{" : "} else {");
		first = 0;
		indent++;
		stmtlist(K_END);
		indent--;
	}
	if (!first) emit("}");
	expect(K_END);
	emit("}");
}

withstmt()
{
	struct expr e;
	int n, cnt, i;
	lex();
	/* "with a, b do" is two with statements in one. The record's address is
	 * taken once, at the start, as Pascal demands.
	 */
	cnt = 0;
	for (;;) {
		designator(&e, 0);
		if (kindof(e.etype) != TY_REC) error("record expected after with");
		if (nwith >= MAXWITH) error("with nested too deep");
		n = ++seq;
		emit(cat5("{ ", ctype(basetype(e.etype)), " *", cname("W", n),
			cat3(" = &(", e.s, ");")));
		withtype[nwith] = basetype(e.etype);
		withcid[nwith] = n;
		nwith++;
		cnt++;
		if (!accept(',')) break;
	}
	/* While the body is read, the fields of these records are known by name. */
	expect(K_DO);
	indent++;
	statement();
	indent--;
	for (i = 0; i < cnt; i++) emit("}");
	nwith -= cnt;
}

/* ---- builtin procedures ---- */

writeargs(ln)
int ln;
{
	struct expr e, w, d;
	char *f, *ws, *ds;
	int k, any;
	/* write and writeln: one runtime call for each value, chosen by its type.
	 * The first argument may be a file. "x:8:2" gives a width and a number of
	 * decimals; 0 and -1 mean that they are not given.
	 */
	f = "&ps_out";
	any = 0;
	if (accept('(')) {
		for (;;) {
			expr(&e);
			k = kindof(e.etype);
			if (k == TY_TEXT && !any) {
				f = cat2("&", e.s);
				any = 1;
				if (!accept(',')) break;
				continue;
			}
			/* The file can only come first, so any marks that the values have begun. */
			any = 1;
			ws = "0";
			ds = "-1";
			if (accept(':')) {
				expr(&w);
				if (!isint(w.etype)) error("integer field width expected");
				ws = intarg(&w);
				if (accept(':')) {
					expr(&d);
					if (!isint(d.etype)) error("integer precision expected");
					ds = intarg(&d);
				}
			}
			if (k == TY_INT || k == TY_LONG)
				emit(cat5("ps_wint(", f, ", (long)(", e.s, cat3("), ", ws, ");")));
			else if (k == TY_CHAR)
				emit(cat5("ps_wchar(", f, ", ", e.s, cat3(", ", ws, ");")));
			else if (k == TY_BOOL)
				emit(cat5("ps_wbool(", f, ", ", e.s, cat3(", ", ws, ");")));
			else if (k == TY_STR)
				emit(cat5("ps_wstr(", f, ", ", e.s, cat3(", ", ws, ");")));
			else if (k == TY_REAL) {
				usesreal = 1;
				emit(cat5("ps_wreal(", f, ", (double)(", e.s,
					cat5("), ", ws, ", ", ds, ");")));
			} else if (k == TY_ENUM)
				emit(cat5("ps_wint(", f, ", (long)(", e.s, cat3("), ", ws, ");")));
			else
				error("cannot write this type");
			if (!accept(',')) break;
		}
		expect(')');
	}
	if (ln) emit(cat3("ps_wln(", f, ");"));
}

readargs(ln)
int ln;
{
	struct expr e;
	char *f;
	int k, any;
	/* read and readln, in the same way. */
	f = "&ps_in";
	any = 0;
	if (accept('(')) {
		for (;;) {
			designator_arg(&e);
			k = kindof(e.etype);
			if (k == TY_TEXT && !any) {
				f = cat2("&", e.s);
				any = 1;
				if (!accept(',')) break;
				continue;
			}
			any = 1;
			if (!e.lval) error("variable expected");
			/* The runtime returns numbers as its result, but strings are read
			 * straight into the variable, with its size as the limit.
			 */
			if (k == TY_INT || k == TY_ENUM)
				emit(cat5(e.s, " = ps_rint(", f, ");", ""));
			else if (k == TY_LONG)
				emit(cat5(e.s, " = ps_rlong(", f, ");", ""));
			else if (k == TY_CHAR)
				emit(cat5(e.s, " = ps_rchar(", f, ");", ""));
			else if (k == TY_REAL) {
				usesreal = 1;
				emit(cat5(e.s, " = ps_rreal(", f, ");", ""));
			} else if (k == TY_STR)
				emit(cat5("ps_rstr(", f, ", ", e.s,
					cat3(", ", nm(types[basetype(e.etype)].thi), ");")));
			else
				error("cannot read this type");
			if (!accept(',')) break;
		}
		expect(')');
	}
	if (ln) emit(cat3("ps_rln(", f, ");"));
}

/* a var argument of a given kind */
lvalarg(e)
struct expr *e;
{
	designator_arg(e);
	if (!e->lval) error("variable expected");
}

/* A call to built-in procedure b. exit and halt are here too. */
stdproc(b)
int b;
{
	struct expr a, c, d;
	int k;
	char *s;
	switch (b) {
	case B_WRITE: writeargs(0); return;
	case B_WRITELN: writeargs(1); return;
	case B_READ: readargs(0); return;
	case B_READLN: readargs(1); return;
	/* sizeof takes the type from the variable, so the size is always right. */
	case B_NEW:
	case B_DISPOSE:
		expect('(');
		lvalarg(&a);
		expect(')');
		if (kindof(a.etype) != TY_PTR) error("pointer expected");
		if (b == B_NEW)
			emit(cat5(a.s, " = (", ctype(basetype(a.etype)), ")ps_new(sizeof(*",
				cat3(a.s, "));", "")));
		else
			emit(cat3("ps_free((char *)", a.s, ");"));
		return;
	case B_INC:
	case B_DEC:
		expect('(');
		lvalarg(&a);
		if (!isordinal(a.etype)) error("ordinal expected");
		s = "1";
		if (accept(',')) {
			expr(&c);
			if (!isint(c.etype)) error("integer expected");
			s = c.s;
		}
		expect(')');
		emit(cat5(a.s, b == B_INC ? " += " : " -= ", s, ";", ""));  /* C's += and -= do it */
		return;
	case B_HALT:
		s = "0";
		if (accept('(')) {
			expr(&a);
			expect(')');
			if (!isint(a.etype)) error("integer expected");
			s = intarg(&a);
		}
		emit(cat3("ps_exit(", s, ");"));
		return;
	/* Jump to the end of the routine. exit(value) sets the result first. */
	case B_EXIT:
		if (accept('(')) {
			k = curfuncbody();
			if (k != level) error("exit(value) outside a function");
			expr(&a);
			expect(')');
			c.s = resref(k);
			c.etype = syms[curfunc[k]].stype;
			assign(&c, &a);
		}
		emit("goto Lexit;");
		return;
	/* The string itself is changed, so it must be a variable. */
	case B_DELETE:
		expect('(');
		lvalarg(&a);
		if (kindof(a.etype) != TY_STR) error("string expected");
		expect(',');
		expr(&c);
		expect(',');
		expr(&d);
		expect(')');
		if (!isint(c.etype) || !isint(d.etype)) error("integer expected");
		emit(cat5("ps_delete(", a.s, ", ", intarg(&c), cat3(", ", intarg(&d), ");")));
		return;
	case B_INSERT:
		expect('(');
		expr(&c);
		expect(',');
		lvalarg(&a);
		if (kindof(a.etype) != TY_STR) error("string expected");
		expect(',');
		expr(&d);
		expect(')');
		if (!isint(d.etype)) error("integer expected");
		emit(cat5("ps_insert(", strof(&c), ", ", a.s,
			cat5(", ", nm(types[basetype(a.etype)].thi), ", ", intarg(&d), ");")));
		return;
	/* str(x:8:2, s) is write into a string. */
	case B_STR:
		{
			struct expr w, p;
			char *ws, *ds;
			expect('(');
			expr(&c);
			ws = "0";
			ds = "-1";
			if (accept(':')) {
				expr(&w);
				if (!isint(w.etype)) error("integer field width expected");
				ws = intarg(&w);
				if (accept(':')) {
					expr(&p);
					if (!isint(p.etype)) error("integer precision expected");
					ds = intarg(&p);
				}
			}
			expect(',');
			lvalarg(&a);
			expect(')');
			if (kindof(a.etype) != TY_STR) error("string expected");
			if (kindof(c.etype) == TY_REAL)
				s = cat5("ps_rtostr(", c.s, ", ", ws, cat3(", ", ds, ")"));
			else if (isint(c.etype))
				s = cat5("ps_itostr((long)(", c.s, "), ", ws, ")");
			else
				error("number expected");
			emit(cat5("ps_sassign(", a.s, ", ", nm(types[basetype(a.etype)].thi),
				cat3(", ", s, ");")));
		}
		return;
	/* val(s, x, code): code is 0, or the position of the first character that
	 * does not belong to a number.
	 */
	case B_VAL:
		expect('(');
		expr(&c);
		expect(',');
		lvalarg(&a);
		expect(',');
		lvalarg(&d);
		expect(')');
		if (!isint(d.etype)) error("integer code variable expected");
		k = kindof(a.etype);
		if (k == TY_REAL)
			emit(cat5(a.s, " = ps_rval(", strof(&c), ", &ps_code);", ""));
		else if (k == TY_INT || k == TY_LONG)
			emit(cat5(a.s, " = ps_lval(", strof(&c), ", &ps_code);", ""));
		else
			error("number variable expected");
		/* the code goes through ps_code, because d need not be a short */
		emit(cat2(d.s, " = ps_code;"));
		return;
	case B_ASSIGN:
		expect('(');
		lvalarg(&a);
		if (kindof(a.etype) != TY_TEXT) error("text file expected");
		expect(',');
		expr(&c);
		expect(')');
		emit(cat5("ps_assign(&", a.s, ", ", strof(&c), ");"));
		return;
	/* The file operations need nothing but the address of the file. */
	case B_RESET:
	case B_REWRITE:
	case B_CLOSE:
	case B_APPEND:
		expect('(');
		lvalarg(&a);
		if (kindof(a.etype) != TY_TEXT) error("text file expected");
		expect(')');
		emit(cat4(b == B_RESET ? "ps_reset(&" : b == B_REWRITE ? "ps_rewrite(&" :
			b == B_APPEND ? "ps_append(&" : "ps_close(&", a.s, ");", ""));
		return;
	case B_RANDOMIZE:
		emit("ps_randomize();");
		return;
	case B_PAGE:
		emit("ps_wchar(&ps_out, 12, 0);");
		return;
	}
	error("function used as a statement");
}

/* ---- the program ---- */
/* The whole source: heading, uses, and the block of the program. File names
 * in the heading and the units in uses are read and ignored.
 */
program()
{
	char name[IDLEN + 1];
	if (accept(K_PROGRAM)) {
		if (tok != T_ID) error("program name expected");
		lex();
		if (accept('(')) {
			while (tok == T_ID) {
				lex();
				if (!accept(',')) break;
			}
			expect(')');
		}
		expect(';');
	}
	if (tok == T_ID && strcmp(tokstr, "uses") == 0) {	/* uses crt; ignored */  /* "uses" is no reserved word here */
		lex();
		while (tok == T_ID) {
			lex();
			if (!accept(',')) break;
		}
		expect(';');
	}
	curfunc[0] = -1;
	block(-1);
	if (tok != '.') error("'.' expected at the end of the program");
}

/* ---- driver ---- */
char cfile[80], ofile[80];  /* name of the C file and of the program */

/* Say how to call the compiler, and stop. */
usage()
{
	fprintf(stderr, "usage: pc [-c] [-o out] [-v] prog.pas\n");
	fprintf(stderr, "  -c  write prog.c only, do not run cc\n");
	exit(2);
}

main(argc, argv)
int argc; char **argv;
{
	FILE *f;
	char *in, *p, *lib;
	char cmd[300];
	int i, conly, verbose, n, rc;

	/* The options may stand before or after the name of the source. */
	in = 0;
	conly = 0;
	verbose = 0;
	ofile[0] = 0;
	lib = "/usr/lib/libpas.a";
	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-c") == 0) conly = 1;
		else if (strcmp(argv[i], "-v") == 0) verbose = 1;
		else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) strcpy(ofile, argv[++i]);
		else if (strcmp(argv[i], "-L") == 0 && i + 1 < argc) lib = argv[++i];  /* another runtime library */
		else if (argv[i][0] == '-') usage();
		else in = argv[i];
	}
	if (!in) usage();
	f = fopen(in, "r");
	if (!f) {
		fprintf(stderr, "pc: cannot open %s\n", in);
		exit(1);
	}
	/* prog.pas -> prog.c and prog */
	n = strlen(in);
	if (n > 4 && strcmp(in + n - 4, ".pas") == 0) n -= 4;
	if (n > 70) n = 70;
	for (i = 0; i < n; i++) cfile[i] = in[i];
	cfile[n] = 0;
	if (!ofile[0]) strcpy(ofile, cfile);
	strcat(cfile, ".c");
	out = fopen(cfile, "w");
	if (!out) {
		fprintf(stderr, "pc: cannot write %s\n", cfile);
		exit(1);
	}
	fprintf(out, "/* %s, translated by pas900 */\n#include <pas.h>\n", in);
	/* The real work: tables, built-in names, then the whole program. */
	lexinit(f, in);
	stdinit();
	program();
	fclose(out);
	out = 0;
	fclose(f);
	if (conly) exit(0);
	/* Let Coherent's own compiler make the program. -i keeps code and data in
	 * separate segments, -f adds floating point to printf.
	 */
	sprintf(cmd, "cc -i %s-o %s %s %s%s", usesreal ? "-f " : "", ofile, cfile, lib,
		usesmath ? " -lm" : "");
	if (verbose) fprintf(stderr, "%s\n", cmd);
	rc = system(cmd);
	if (rc != 0) {
		fprintf(stderr, "pc: cc failed\n");
		exit(1);
	}
	exit(0);
}

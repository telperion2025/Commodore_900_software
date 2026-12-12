#!/usr/bin/env python3
"""krcheck.py - host-side gate for C sources meant for Coherent 0.7.3 cc.

Coherent's cc (C900, Z8001) is K&R C with void and enum. The in-emulator
dialect probe pinned what it rejects; this gate finds those constructs on
the host, plus the K&R bugs a 16-bit-int machine punishes, before the slow
in-emulator build:

  1. gcc with Coherent's own headers and full prototypes (c900.h's __P),
     -Wtraditional-conversion: every call whose arguments K&R would pass
     differently (an int where a long or a pointer is expected, ...).
  2. pycparser on the K&R view (C900_KR: __P() empty): ANSI definitions,
     prototypes, '...', calls through function pointers written f() or
     p->f() (cc: "call of non function"), 'void *'.
  3. a token lint of the source: string concatenation, \\x escapes, U
     suffixes, #elif, defined(), # and ## in macros.
  4. a link check: every undefined symbol must come from Coherent's libc
     or libm, from libc900, or from the program's own files.

usage: krcheck.py [-I DIR]... [--lib] FILE.c...   (exit 1 on any error)
  --lib  the files are a library: skip the undefined-symbol check
"""
import os, re, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
KIT = os.path.dirname(HERE)
SYSROOT = os.path.join(KIT, 'sysroot', 'include')
LIBDIR = os.path.join(KIT, 'lib')
sys.path.insert(0, HERE)
import unansi   # the lexer

errors = []
warnings = []

def err(f, line, msg):
    errors.append(f'{f}:{line}: error: {msg}')

def warn(f, line, msg):
    warnings.append(f'{f}:{line}: warning: {msg}')

DEFS = []   # -DNAME[=V] from the command line

def base_flags(incs):
    return DEFS + ['-std=gnu89', '-fno-builtin', '-fno-stack-protector', '-fno-pic', '-nostdinc', '-I', SYSROOT,
            '-I', LIBDIR] + sum([['-I', d] for d in incs], []) + \
           ['-Dreadonly=', '-Dz8001', '-DCOHERENT']

# ------------------------------------------------------------- 1. gcc
IGNORE = [
    re.compile(r'as unsigned due to prototype'),
    re.compile(r'as signed due to prototype'),
    re.compile(r'array subscript has type .char.'),
    re.compile(r'conflicting types for built-in'),
    re.compile(r'\[-Wunused'),
    re.compile(r'\[-Wparentheses\]'),
    re.compile(r'\[-Wmissing-braces\]'),
    re.compile(r'control reaches end of non-void'),
    re.compile(r'return type defaults to .int.'),
    re.compile(r'\[-Wimplicit-int\]'),
    re.compile(r'\[-Wpointer-sign\]'),
    re.compile(r'\[-Wdangling-else\]'),
    re.compile(r'\[-Wmisleading-indentation\]'),
    re.compile(r'discards .const. qualifier'),
    re.compile(r'\[-Wdiscarded-qualifiers\]'),
    re.compile(r'\[-Wincompatible-pointer-types-discards-qualifiers\]'),
    re.compile(r'\[-Wstringop'),
    re.compile(r'\[-Wformat-truncation'),
    re.compile(r'\[-Wformat-overflow'),
    re.compile(r'\[-Wchar-subscripts\]'),
    re.compile(r'\[-Wcomment\]'),
    re.compile(r'(assignment to|initialization of|returning) .* from incompatible pointer type .char \*.'),
    re.compile(r'comparison of distinct pointer types lacks a cast'),
]
SIZEOF_ARG = re.compile(r'^(\S+?):(\d+):(\d+): .*with different width due to prototype')

def sizeof_arg(ln):
    """is the argument a gcc width warning points at a sizeof?  Coherent's
    sizeof is an int (probe round 5), the host's is not: not a K&R bug"""
    m = SIZEOF_ARG.match(ln)
    if not m:
        return False
    try:
        src = open(m.group(1), encoding='latin1').read().split('\n')
        return src[int(m.group(2)) - 1][int(m.group(3)) - 1:].lstrip().startswith('sizeof')
    except (OSError, IndexError):
        return False

ERRORISH = re.compile(r'traditional-conversion|'
                      r'int-conversion|'
                      r'int-to-pointer|pointer-to-int|\[-Wformat\]|'
                      r'too few arguments|too many arguments|'
                      r'-Wreturn-type|uninitialized|-Woverflow')

def gcc_pass(files, incs):
    for f in files:
        cmd = ['gcc'] + base_flags(incs) + [
            '-fsyntax-only', '-fdiagnostics-column-unit=byte', '-Wall', '-Wextra', '-Wno-sign-compare',
            '-Wno-unused-parameter', '-Wno-missing-field-initializers',
            '-Wtraditional-conversion', '-Woverflow',
            f]
        p = subprocess.run(cmd, capture_output=True, text=True)
        for ln in p.stderr.splitlines():
            if 'error:' in ln:
                errors.append(ln)
            elif ': warning:' in ln:
                if any(r.search(ln) for r in IGNORE) or sizeof_arg(ln):
                    continue
                (errors if ERRORISH.search(ln) else warnings).append(ln)

# --------------------------------------------------------- 2. pycparser
def kr_view(f, incs):
    cmd = ['gcc', '-E', '-DC900_KR', '-D__attribute__(x)='] + base_flags(incs) + [f]
    p = subprocess.run(cmd, capture_output=True, text=True)
    if p.returncode:
        return None
    return p.stdout

_GETC = ('getc', 'getchar', 'fgetc', 'getch', 'wgetch')

def _is_getc(e):
    # getc/getchar are macros in Coherent stdio.h: after cpp they are a
    # ?: that calls the FILE's _gt function
    from pycparser import c_ast
    if isinstance(e, c_ast.FuncCall) and isinstance(e.name, c_ast.ID):
        return e.name.name in _GETC
    return isinstance(e, c_ast.TernaryOp) and '_gt' in _expr(e)

def ast_pass(files, incs):
    try:
        from pycparser import c_parser, c_ast
    except ImportError:
        warnings.append('pycparser not installed: AST checks skipped')
        return
    for f in files:
        src = kr_view(f, incs)
        if src is None:
            continue
        try:
            ast = c_parser.CParser().parse(src, f)
        except Exception as e:
            err(f, 0, f'pycparser could not parse the K&R view: {e}')
            continue
        funcs, fptrs = set(), set()

        class V(c_ast.NodeVisitor):
            def visit_FuncDef(self, n):
                funcs.add(n.decl.name)
                fd = n.decl.type
                if isinstance(fd, c_ast.FuncDecl) and fd.args is not None \
                        and n.param_decls is None and fd.args.params and \
                        not (len(fd.args.params) == 1 and _is_void(fd.args.params[0])):
                    if any(isinstance(p, (c_ast.Decl, c_ast.Typename))
                           for p in fd.args.params):
                        err(_file(n), _line(n), f'ANSI definition of {n.decl.name}()')
                for pd in (n.param_decls or []):
                    t = getattr(pd, 'type', None)
                    if isinstance(t, c_ast.TypeDecl) and isinstance(t.type, c_ast.IdentifierType) \
                            and t.type.names in (['size_t'], ['time_t'], ['off_t']):
                        warn(_file(n), _line(n), f'{n.decl.name}(): parameter {pd.name} is '
                             f'{t.type.names[0]} (long on Coherent): int-sized callers '
                             f'(sizeof, plain ints) pass 2 bytes')
                self.generic_visit(n)

            def visit_Decl(self, n):
                t = n.type
                if isinstance(t, c_ast.FuncDecl):
                    funcs.add(n.name)
                    if _from_source(n, f) and t.args is not None and t.args.params \
                            and any(isinstance(p, (c_ast.Decl, c_ast.Typename))
                                    for p in t.args.params):
                        if not (len(t.args.params) == 1 and _is_void(t.args.params[0])):
                            err(_file(n), _line(n), f'prototype for {n.name}() (use __P)')
                d = t
                while isinstance(d, (c_ast.PtrDecl, c_ast.ArrayDecl)):
                    d = d.type
                if isinstance(t, (c_ast.PtrDecl, c_ast.ArrayDecl)) and \
                        _has_func(t) and n.name:
                    fptrs.add(n.name)
                if _from_source(n, f) and _void_ptr(t):
                    err(_file(n), _line(n), f"'void *' in the declaration of {n.name}")
                self.generic_visit(n)

            def visit_EllipsisParam(self, n):
                if _from_source(n, f):
                    err(_file(n), _line(n), "'...' (variable arguments)")

            def visit_FuncCall(self, n):
                nm = n.name
                if _from_source(n, f):
                    if isinstance(nm, c_ast.StructRef):
                        err(_file(n), _line(n), 'call through a struct member '
                            f'{_expr(nm)}() - cc needs (*{_expr(nm)})()')
                    elif isinstance(nm, c_ast.ID) and nm.name in fptrs \
                            and nm.name not in funcs:
                        err(_file(n), _line(n), f'call through pointer {nm.name}() - '
                            f'cc needs (*{nm.name})()')
                    elif isinstance(nm, c_ast.ArrayRef):
                        err(_file(n), _line(n), 'call through an array element '
                            f'{_expr(nm)}() - cc needs (*{_expr(nm)})()')
                self.generic_visit(n)

            def visit_Cast(self, n):
                if _from_source(n, f) and _void_ptr(n.to_type.type):
                    err(_file(n), _line(n), "cast to 'void *'")
                self.generic_visit(n)

            # char is unsigned on Coherent: (*p = getc(f)) used as a value
            # is 255 at end of file and never equals EOF, so the loop that
            # waits for EOF spins for ever
            def _getc_into_char(self, e):
                if isinstance(e, c_ast.Assignment) and e.op == '=' \
                        and _is_getc(e.rvalue) \
                        and (isinstance(e.lvalue, c_ast.ArrayRef) or
                             (isinstance(e.lvalue, c_ast.UnaryOp) and e.lvalue.op == '*')) \
                        and _from_source(e, f):
                    err(_file(e), _line(e), f'{_expr(e.lvalue)} = getc() '
                        'used as a value: char is unsigned, EOF never matches - '
                        'read into an int first')

            def visit_BinaryOp(self, n):
                self._getc_into_char(n.left)
                self._getc_into_char(n.right)
                self.generic_visit(n)

            def visit_Switch(self, n):
                self._getc_into_char(n.cond)
                self.generic_visit(n)

        V().visit(ast)
        member_pass(ast, f)

# Coherent cc keeps one namespace for the members of every struct (the
# old K&R rule): a member name may be declared again only with the same
# type at the same offset, else "identifier X is being redeclared".
_members = {}   # name -> (offset, type text, struct, file, line)
_SIZES = {'char': 1, 'short': 2, 'int': 2, 'unsigned': 2, 'signed': 2,
          'long': 4, 'float': 4, 'double': 8, 'void': 1}

def member_pass(ast, f):
    from pycparser import c_ast, c_generator
    gen = c_generator.CGenerator()
    typedefs, structs = {}, {}

    def const(e):
        try:
            return int(eval(gen.visit(e).replace('L', '').replace('U', ''), {}))
        except Exception:
            return None

    def size(t):
        """(size, align) of a type node on the C900, None if unknown"""
        if isinstance(t, c_ast.TypeDecl):
            return size(t.type)
        if isinstance(t, c_ast.PtrDecl):
            return (4, 2)
        if isinstance(t, c_ast.ArrayDecl):
            e, n = size(t.type), const(t.dim) if t.dim is not None else 0
            if e is None or n is None:
                return None
            return (e[0] * n, e[1])
        if isinstance(t, c_ast.Enum):
            return (2, 2)
        if isinstance(t, (c_ast.Struct, c_ast.Union)):
            d = t.decls if t.decls is not None else structs.get(t.name)
            if d is None:
                return None
            off, top = 0, 0
            for m in d:
                z = size(m.type)
                if z is None:
                    return None
                if z[1] == 2 and off % 2:
                    off += 1
                if isinstance(t, c_ast.Union):
                    top = max(top, z[0])
                else:
                    off += z[0]
            tot = top if isinstance(t, c_ast.Union) else off
            return (tot + tot % 2, 2)
        if isinstance(t, c_ast.IdentifierType):
            names = [n for n in t.names if n not in ('unsigned', 'signed')] or ['int']
            if names[0] in typedefs:
                return size(typedefs[names[0]])
            if 'long' in names and 'double' not in names:
                return (4, 2)
            z = _SIZES.get(names[-1])
            if z is None:
                return None
            return (z, 1 if z == 1 else 2)
        return None

    class S(c_ast.NodeVisitor):
        def visit_Typedef(self, n):
            typedefs[n.name] = n.type
            self.generic_visit(n)

        def visit_Struct(self, n):
            self.generic_visit(n)
            if n.decls is None:
                return
            if n.name:
                structs[n.name] = n.decls
            off = 0
            for m in n.decls:
                z = size(m.type)
                if z is not None and z[1] == 2 and off is not None and off % 2:
                    off += 1
                # c900.h defines const and volatile away
                ty = re.sub(r'\b(const|volatile)\s+', '', gen.visit(m.type)).strip()
                where = (_file(m), _line(m))
                prev = _members.get(m.name)
                if prev is None:
                    _members[m.name] = (off, ty, n.name, where)
                elif (prev[0], prev[1]) != (off, ty) and prev[3] != where and \
                        (_from_source(m, f) or prev[3][0].startswith(
                            os.path.dirname(os.path.abspath(f)))):
                    msg = (f'member {m.name} of struct {n.name or "?"} is also a '
                           f'member of struct {prev[2] or "?"} ({prev[3][0]}:{prev[3][1]}) '
                           f'with another type or offset: Coherent cc has one '
                           f'namespace for struct members (rename one)')
                    e = f'{where[0]}:{where[1]}: error: {msg}'
                    if e not in errors:
                        errors.append(e)
                if off is not None:
                    off = None if z is None else off + z[0]

    S().visit(ast)

def _is_void(p):
    from pycparser import c_ast
    t = getattr(p, 'type', None)
    return isinstance(t, c_ast.TypeDecl) and \
        isinstance(t.type, c_ast.IdentifierType) and t.type.names == ['void']

def _has_func(t):
    from pycparser import c_ast
    while t is not None and not isinstance(t, c_ast.TypeDecl):
        if isinstance(t, c_ast.FuncDecl):
            return True
        t = getattr(t, 'type', None)
    return False

def _void_ptr(t):
    from pycparser import c_ast
    while isinstance(t, (c_ast.ArrayDecl, c_ast.FuncDecl)):
        t = t.type
    if isinstance(t, c_ast.PtrDecl):
        u = t.type
        return isinstance(u, c_ast.TypeDecl) and \
            isinstance(u.type, c_ast.IdentifierType) and u.type.names == ['void']
    return False

def _file(n): return n.coord.file if n.coord else '?'
def _line(n): return n.coord.line if n.coord else 0
def _from_source(n, f):
    return n.coord is not None and os.path.abspath(n.coord.file).startswith(
        os.path.dirname(os.path.abspath(f)))

def _expr(n):
    from pycparser import c_generator
    return c_generator.CGenerator().visit(n)

# ------------------------------------------------------------ 3. lint
def lint_pass(files):
    for f in files:
        src = open(f, encoding='latin1').read()
        for m in re.finditer(r'\b(lseek|fseek)\s*\([^,;]+,\s*([A-Za-z_][\w>.-]*)\s*\*\s*sizeof', src):
            err(f, src.count('\n', 0, m.start()) + 1,
                f'{m.group(1)}() offset {m.group(2)} * sizeof is an int on Coherent: cast to (long)')
        toks = unansi.lex(src)
        line = 1
        last_sig = None
        sigs = []
        for t in toks:
            if t.k not in ('ws', 'comment'):
                sigs.append(t)
                # ( void ) <operand>: cc1 dies on it for pointer calls
                if len(sigs) >= 4 and sigs[-4].v == '(' and sigs[-3].v == 'void' \
                        and sigs[-2].v == ')' and (t.k == 'id' or t.v in ('(', '*')):
                    warn(f, line, '(void) cast (cc1 "no match" on pointer-valued calls: drop it)')
                if len(sigs) >= 4 and sigs[-4].v == 'time' and sigs[-3].v == '(' \
                        and sigs[-2].v in ('0', '0L') and t.v == ')':
                    err(f, line, 'time(0): a 2-byte 0 where a 4-byte pointer is expected; use time((long *) 0)')
                if t.k == 'id' and t.v in ('entry', 'fortran', 'asm'):
                    err(f, line, f'"{t.v}" is a reserved word in K&R cc: rename it')
                # (int) random(): libc900's random() is a 31-bit long; the
                # cast keeps the low 16 bits, which can be negative
                if len(sigs) >= 4 and sigs[-4].v == '(' and sigs[-3].v in ('int', 'short') \
                        and sigs[-2].v == ')' and t.v == 'random':
                    err(f, line, '(int) random(): 16 bits of a 31-bit long, can be negative; cast the result of the %')
                if len(sigs) >= 3 and sigs[-3].v == '(' and sigs[-2].v == 'sig_t' and t.v == ')':
                    err(f, line, '(sig_t) cast: Coherent sig_t is unsigned, not a handler pointer')
            if t.k == 'pp':
                s = re.sub(r'/\*.*?\*/', ' ', t.v, flags=re.S).strip()
                if re.match(r'#\s*elif\b', s):
                    err(f, line, '#elif (cc: illegal control line)')
                if re.search(r'\bdefined\b', s) and re.match(r'#\s*(el)?if\b', s):
                    err(f, line, 'defined() (Coherent cpp crashes)')
                if re.match(r'#\s*define\b', s) and re.search(r'##|[^\'"]#\s*[A-Za-z_]', s[7:]):
                    err(f, line, '# or ## in a macro (cc: illegal # construct)')
            elif t.k == 'str':
                if last_sig is not None and last_sig.k == 'str':
                    err(f, line, 'adjacent string literals (cc does not concatenate)')
                if '\\x' in t.v:
                    err(f, line, '\\x escape (cc: use octal)')
            elif t.k == 'chr' and '\\x' in t.v:
                err(f, line, '\\x escape (cc: use octal)')
            elif t.k == 'num' and re.fullmatch(r'(0[xX][0-9a-fA-F]+|\d+)[lL]*[uU][lLuU]*', t.v):
                err(f, line, f'unsigned suffix in {t.v}')
            elif t.k == 'num' and re.fullmatch(r'\d+|0[xX][0-9a-fA-F]+', t.v):
                v = int(t.v, 16) if t.v.lower().startswith('0x') else \
                    int(t.v, 8) if t.v.startswith('0') else int(t.v)
                if v > 32767 and not t.v.lower().startswith('0x'):
                    warn(f, line, f'constant {t.v} does not fit a 16-bit int (add L)')
                elif v > 0xffff:
                    warn(f, line, f'constant {t.v} does not fit 16 bits (add L)')
            elif t.k == 'id' and t.v in ('const', 'volatile', 'signed') and \
                    not f.endswith('c900.h'):
                pass   # c900.h defines these away for cc
            if t.k not in ('ws', 'comment'):
                last_sig = t
            line += t.v.count('\n')

# ------------------------------------------------------------ 4. link
def defined_and_undefined(objs):
    d, u = set(), set()
    for o in objs:
        p = subprocess.run(['nm', o], capture_output=True, text=True)
        for ln in p.stdout.splitlines():
            parts = ln.split()
            if len(parts) == 2 and parts[0] == 'U':
                u.add(parts[1])
            elif len(parts) == 3 and parts[1] in 'TDBCRGS':
                d.add(parts[2])
    return d, u

def link_pass(files, incs, is_lib):
    tmp = tempfile.mkdtemp()
    objs = []
    for f in files:
        o = os.path.join(tmp, os.path.basename(f) + '.o')
        p = subprocess.run(['gcc', '-c', '-w', '-O0', '-o', o] + base_flags(incs) + [f],
                           capture_output=True, text=True)
        if p.returncode == 0:
            objs.append(o)
    libobjs = []
    for f in sorted(x for x in os.listdir(LIBDIR)
                    if x.endswith('.c') and (x.startswith('c_') or x == 'curses.c')):
        o = os.path.join(tmp, 'lib_' + f + '.o')
        subprocess.run(['gcc', '-c', '-w', '-o', o] + base_flags([]) +
                       [os.path.join(LIBDIR, f)], capture_output=True)
        libobjs.append(o)
    d, u = defined_and_undefined(objs)
    ld, _ = defined_and_undefined(libobjs)
    libc = set(open(os.path.join(KIT, 'sysroot', 'libc-symbols.txt')).read().split())
    # external names: Coherent's loader keeps 15 characters (+ '_')
    seen = {}
    for s in sorted(d | u):
        k = s[:15]
        if k in seen and seen[k] != s:
            err('link', 0, f'external names {seen[k]} and {s} are the same in '
                'their first 15 characters')
        seen[k] = s
    if is_lib:
        return
    for s in sorted(u - d - ld - libc):
        err('link', 0, f'undefined symbol {s} (not in Coherent libc/libm, '
            'libc900 or the program)')

def main():
    args = sys.argv[1:]
    incs, files, is_lib = [], [], False
    while args:
        a = args.pop(0)
        if a == '-I':
            incs.append(args.pop(0))
        elif a.startswith('-I'):
            incs.append(a[2:])
        elif a.startswith('-D'):
            DEFS.append(a)
        elif a == '--lib':
            is_lib = True
        else:
            files.append(a)
    if not files:
        raise SystemExit(__doc__)
    gcc_pass(files, incs)
    ast_pass(files, incs)
    # the token lint also reads the program's own headers
    hdrs = sorted({os.path.join(os.path.dirname(os.path.abspath(f)), h)
                   for f in files for h in os.listdir(os.path.dirname(os.path.abspath(f)))
                   if h.endswith('.h') and h not in ('c900.h', 'curses.h')})
    lint_pass(files + [h for h in hdrs if h not in files])
    link_pass(files, incs, is_lib)
    for w in warnings:
        print(w)
    for e in errors:
        print(e)
    print(f'krcheck: {len(files)} file(s), {len(errors)} error(s), '
          f'{len(warnings)} warning(s)')
    sys.exit(1 if errors else 0)

if __name__ == '__main__':
    main()

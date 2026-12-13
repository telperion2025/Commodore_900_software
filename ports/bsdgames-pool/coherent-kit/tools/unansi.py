#!/usr/bin/env python3
"""unansi.py - first-pass conversion of BSD (ANSI C) game sources to the
K&R dialect of Coherent 0.7.3's cc on the C900.

What it does (each one pinned by the in-emulator dialect probe):
  - ANSI function definitions -> K&R definitions (names in the parameter
    list, declarations before the body); (void) -> ()
  - prototype declarations -> name __P((params)) (c900.h defines __P:
    real prototypes for the host gate, () for Coherent cc)
  - prototypes inside casts and abstract declarators -> ()
  - 'void *' -> 'char *' (cc: illegal use of "void" type)
  - adjacent string literals are merged (cc has no concatenation)
  - \\xNN escapes -> octal (cc: illegal character constant)
  - U / UL suffixes dropped (cc: missing semicolon)
  - #if defined(X) / #if !defined(X) -> #ifdef / #ifndef (cpp crashes on
    defined()); other uses of defined() and every #elif are reported
  - system #includes mapped to what Coherent has, plus <c900.h>
  - BSD attribute macros (__dead2, __unused, __printflike, __FBSDID, ...)
    and 'inline' removed
It does NOT fix: calls through function pointers written p->fn() (cc
needs (*p->fn)()), switch on a long, variadic functions, int overflow
(int is 16 bits). It reports what it can see of those; the rest is the
porter's job and the dialect gate's.

usage: unansi.py IN.c OUT.c   (prints a report on stderr)
"""
import os, re, sys

KEEP_INCLUDES = {'stdio.h', 'ctype.h', 'signal.h', 'setjmp.h', 'math.h',
                 'errno.h', 'pwd.h', 'sgtty.h', 'sys/types.h', 'sys/stat.h',
                 'time.h', 'sys/timeb.h', 'sys/times.h', 'curses.h'}
DROP_INCLUDES = {'string.h', 'strings.h', 'stdlib.h', 'unistd.h', 'fcntl.h',
                 'err.h', 'stdarg.h', 'varargs.h', 'termios.h', 'termcap.h',
                 'sys/file.h', 'sys/param.h', 'sys/time.h', 'limits.h',
                 'stdbool.h', 'sys/wait.h', 'sys/ioctl.h', 'sys/cdefs.h',
                 'paths.h', 'stddef.h', 'locale.h', 'sys/select.h',
                 'sys/uio.h', 'sys/resource.h', 'libgen.h', 'inttypes.h',
                 'stdint.h', 'assert.h', 'sys/ttydefaults.h', 'sys/stdint.h',
                 'sys/socket.h', 'netinet/in.h', 'netdb.h', 'regex.h',
                 'sys/endian.h', 'machine/endian.h', 'grp.h', 'dirent.h'}
TYPE_WORDS = {'int', 'char', 'void', 'long', 'short', 'unsigned', 'signed',
              'struct', 'union', 'enum', 'double', 'float', 'const',
              'register', 'volatile', 'FILE', 'size_t', 'time_t', 'bool',
              'off_t', 'pid_t', 'uid_t', 'gid_t', 'u_char', 'u_short',
              'u_int', 'u_long', 'sig_t', 'jmp_buf', 'WINDOW', 'chtype',
              'ssize_t', 'mode_t', 'dev_t', 'ino_t', 'caddr_t', 'u_int32_t',
              'int32_t', 'uint32_t', 'int16_t', 'uint16_t', 'int8_t',
              'uint8_t', 'u_int8_t', 'u_int16_t'}
NOT_FUNCS = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'do',
             'else', 'case', 'goto', 'defined'}
ATTRS = ['__dead2', '__dead', '__unused', '__pure', '__pure2', '__packed',
         '__used', 'inline', '__inline', 'noreturn', '_Noreturn', '__restrict',
         'restrict', '__BEGIN_DECLS', '__END_DECLS']
ATTR_CALLS = ['__printflike', '__scanflike', '__FBSDID', '__RCSID',
              '__COPYRIGHT', '__SCCSID', '__attribute__', '__aligned',
              '__format_arg', '__section', '__nonnull']

report = []
VA_WORDS = ['va1', 'va2', 'va3', 'va4', 'va5', 'va6', 'va7', 'va8']
VARIADIC = set()
RENAME = {'err': 'g_err', 'errx': 'g_errx', 'warn': 'g_warn', 'warnx': 'g_warnx'}

def note(msg):
    report.append(msg)

# ---------------------------------------------------------------- lexer
TOK = re.compile(r'''
   (?P<ws>[ \t\r\n]+)
 | (?P<comment>/\*.*?\*/|//[^\n]*)
 | (?P<pp>^[ \t]*\#(?:\\\n|[^\n])*)
 | (?P<str>"(?:\\.|[^"\\\n])*")
 | (?P<chr>'(?:\\.|[^'\\\n])+')
 | (?P<num>\.?[0-9](?:[eE][+-]|[0-9a-zA-Z_.])*)
 | (?P<id>[A-Za-z_][A-Za-z0-9_]*)
 | (?P<punct>\.\.\.|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|.)
''', re.S | re.X | re.M)

class T:
    __slots__ = ('k', 'v')
    def __init__(self, k, v): self.k, self.v = k, v
    def __repr__(self): return f'{self.k}:{self.v!r}'

def lex(src):
    out, pos = [], 0
    while pos < len(src):
        m = TOK.match(src, pos)
        if not m:
            raise SystemExit(f'lex error at {src[pos:pos+40]!r}')
        k = m.lastgroup
        out.append(T(k, m.group()))
        pos = m.end()
    return out

def sig(toks, i, step=1):
    """index of the next significant token from i (inclusive)"""
    while 0 <= i < len(toks) and toks[i].k in ('ws', 'comment'):
        i += step
    return i

def match_paren(toks, i):
    """toks[i] is '(' ; return index of matching ')'"""
    d = 0
    for j in range(i, len(toks)):
        if toks[j].k == 'punct':
            if toks[j].v in '([{':
                d += 1
            elif toks[j].v in ')]}':
                d -= 1
                if d == 0:
                    return j
    raise SystemExit('unbalanced parentheses')

def text(toks): return ''.join(t.v for t in toks)

def split_params(toks):
    parts, cur, d = [], [], 0
    for t in toks:
        if t.k == 'punct' and t.v in '([{': d += 1
        if t.k == 'punct' and t.v in ')]}': d -= 1
        if d == 0 and t.k == 'punct' and t.v == ',':
            parts.append(cur); cur = []
        else:
            cur.append(t)
    if cur or parts:
        parts.append(cur)
    return parts

def is_typed_list(inner, typedefs):
    s = [t for t in inner if t.k not in ('ws', 'comment')]
    if not s:
        return False          # () - nothing to do
    return s[0].k == 'id' and (s[0].v in TYPE_WORDS or s[0].v in typedefs)

def param_name(p):
    s = [t for t in p if t.k not in ('ws', 'comment')]
    # function pointer: ( * name ) ( ... )
    for k in range(len(s) - 2):
        if s[k].v == '(' and s[k+1].v == '*' and s[k+2].k == 'id':
            return s[k+2].v
    ids = [t.v for t in s if t.k == 'id' and t.v not in TYPE_WORDS]
    # name is the last identifier before any [ or (
    name = None
    for t in s:
        if t.v in ('[',):
            break
        if t.k == 'id' and t.v not in TYPE_WORDS:
            name = t.v
    return name

# ------------------------------------------------------------ converter
SYS_TYPEDEFS = {'FILE', 'WINDOW', 'size_t', 'ssize_t', 'pid_t', 'time_t', 'off_t',
                'bool', 'u_char', 'u_short', 'u_int', 'u_long', 'uid_t', 'gid_t',
                'mode_t', 'chtype', 'jmp_buf', 'sig_t', 'dev_t', 'ino_t'}

def collect_typedefs(toks):
    typedefs = set()
    for k, t in enumerate(toks):
        if t.k == 'id' and t.v == 'typedef':
            # typedef ... NAME ;  (name = last id before ';' at depth 0)
            j, d, last = k + 1, 0, None
            while j < len(toks):
                v = toks[j]
                if v.k == 'punct' and v.v in '({[': d += 1
                elif v.k == 'punct' and v.v in ')}]': d -= 1
                elif v.k == 'id' and d <= 1: last = v.v
                if d == 0 and v.k == 'punct' and v.v == ';': break
                j += 1
            if last: typedefs.add(last)
        elif t.k == 'pp':
            # #define CARD short: a type alias the parser must know
            m = re.match(r'#\s*define\s+(\w+)\s+((unsigned|signed)\s+)?(char|short|int|long)\s*$', t.v.strip())
            if m: typedefs.add(m.group(1))
    return typedefs

def convert(src, path='?', extra_typedefs=()):
    toks = lex(src)
    typedefs = collect_typedefs(toks) | set(extra_typedefs) | SYS_TYPEDEFS

    # pass 1: preprocessor lines, attribute macros, literals
    i = 0
    while i < len(toks):
        t = toks[i]
        if t.k == 'pp':
            t.v = pp_line(t.v)
        elif t.k == 'comment' and t.v.startswith('//'):
            t.v = '/*' + t.v[2:].replace('*/', '* /') + ' */'
        elif t.k == 'id' and t.v in ATTRS:
            t.v = ''
            t.k = 'ws'
        elif t.k == 'id' and t.v in ATTR_CALLS:
            j = sig(toks, i + 1)
            if j < len(toks) and toks[j].v == '(':
                e = match_paren(toks, j)
                for x in toks[i:e+1]:
                    x.k, x.v = 'ws', ''
                # swallow a following ';' for __FBSDID("..");
                n = sig(toks, e + 1)
                if t.v in ('__FBSDID', '__RCSID', '__COPYRIGHT', '__SCCSID') \
                        and n < len(toks) and toks[n].v == ';':
                    toks[n].k, toks[n].v = 'ws', ''
        elif t.k == 'num':
            m = re.fullmatch(r'(0[xX][0-9a-fA-F]+|[0-9]+)([uUlL]+)', t.v)
            if m and 'u' in m.group(2).lower():
                t.v = m.group(1) + ('L' if 'l' in m.group(2).lower() else '')
        elif t.k in ('str', 'chr'):
            t.v = fix_escapes(t.v)
        elif t.k == 'id' and t.v == 'void':
            j = sig(toks, i + 1)
            if j < len(toks) and toks[j].v == '*':
                t.v = 'char'
        i += 1

    # pass 2: merge adjacent string literals
    i = 0
    while i < len(toks):
        if toks[i].k == 'str':
            j = sig(toks, i + 1)
            while j < len(toks) and toks[j].k == 'str':
                toks[i].v = toks[i].v[:-1] + toks[j].v[1:]
                for x in toks[i+1:j+1]:
                    x.k, x.v = ('ws', '') if x is not toks[j] else ('ws', '')
                j = sig(toks, i + 1)
        i += 1

    # pass 3: functions and prototypes
    out = []
    depth = 0
    i = 0
    while i < len(toks):
        t = toks[i]
        if t.k == 'punct' and t.v == '{': depth += 1
        if t.k == 'punct' and t.v == '}': depth -= 1
        if t.k == 'punct' and t.v == '(':
            e = match_paren(toks, i)
            inner = toks[i+1:e]
            prev = sig(toks, i - 1, -1)
            pv = toks[prev] if prev >= 0 else None
            nxt = sig(toks, e + 1)
            nv = toks[nxt] if nxt < len(toks) else None
            # abstract function declarator in a cast / sizeof: (*)(params)
            if pv is not None and pv.v == ')' and is_typed_list(inner, typedefs) \
                    and paren_is_abstract_ptr(toks, prev):
                out.append(T('punct', '()'))
                i = e + 1
                continue
            is_name = pv is not None and pv.k == 'id' and pv.v not in NOT_FUNCS \
                and pv.v not in TYPE_WORDS
            is_fp = pv is not None and pv.v == ')' and \
                paren_starts_with_star(toks, prev)        # (*name)(params)
            if (is_name or is_fp) and (is_typed_list(inner, typedefs) or
                                       not nonblank(inner)):
                if depth == 0 and is_name and nv is not None and nv.v == '{':
                    out.append(T('x', kr_definition(inner, path, pv.v)))
                    i = e + 1
                    continue
                if is_typed_list(inner, typedefs):
                    inner_txt = convert_nested(inner, typedefs)
                    if '...' in inner_txt:
                        # the definition takes eight int words: no prototype
                        out.append(T('x', '()'))
                        i = e + 1
                        continue
                    out.append(T('x', ' __P((' + promote_params(inner_txt) + '))'))
                    i = e + 1
                    continue
        out.append(t)
        i += 1
    return ''.join(x.v for x in out)

def nonblank(inner):
    return any(t.k not in ('ws', 'comment') for t in inner)

def paren_starts_with_star(toks, close_idx):
    """toks[close_idx] is ')': does its group begin with '*' ?"""
    d = 0
    for j in range(close_idx, -1, -1):
        if toks[j].k == 'punct' and toks[j].v in ')]}':
            d += 1
        elif toks[j].k == 'punct' and toks[j].v in '([{':
            d -= 1
            if d == 0:
                k = sig(toks, j + 1)
                return k < close_idx and toks[k].v == '*'
    return False

def paren_is_abstract_ptr(toks, close_idx):
    """toks[close_idx] is ')': is the group '(*)' or '( * )'?"""
    j = sig(toks, close_idx - 1, -1)
    if j < 0 or toks[j].v != '*':
        return False
    k = sig(toks, j - 1, -1)
    return k >= 0 and toks[k].v == '('

def convert_nested(inner, typedefs):
    """text of a parameter list with nested prototypes reduced to ()"""
    s = text(inner)
    return re.sub(r'\(\s*\*\s*([A-Za-z_]\w*)?\s*\)\s*\([^()]*\)',
                  lambda m: '(*' + (m.group(1) or '') + ')()', s)

def kr_definition(inner, path, fname):
    params = split_params(inner)
    names, decls = [], []
    if len(params) == 1 and text(params[0]).strip() == 'void':
        params = []
    for p in params:
        ptxt = text(p).strip()
        if ptxt == '...':
            # K&R pass-through: up to eight argument words (Coherent cc
            # passes every argument on the stack, pinned by the probe)
            names.extend(VA_WORDS)
            decls.append('\n\tint ' + ', '.join(VA_WORDS) + ';')
            VARIADIC.add(fname)
            continue
        n = param_name(p)
        if n is None:
            note(f'{path}: cannot name parameter {ptxt!r} of {fname}()')
            n = 'UNNAMED'
        names.append(n)
        ptxt = re.sub(r'\(\s*\*\s*(\w+)\s*\)\s*\([^()]*\)', r'(*\1)()', ptxt)
        ptxt = re.sub(r'\s+', ' ', ptxt)
        decls.append('\n\t' + ptxt + ';')
    return '(' + ', '.join(names) + ')' + ''.join(decls)

def fix_escapes(lit):
    def rep(m):
        v = int(m.group(1), 16)
        return '\\%03o' % (v & 0xff)
    if '\\x' in lit:
        lit = re.sub(r'\\x([0-9a-fA-F]{1,2})', rep, lit)
    lit = lit.replace('\\a', '\\007')
    return lit

def pp_line(line):
    s = line.strip()
    m = re.match(r'#\s*include\s*<([^>]+)>', s)
    if m:
        h = m.group(1)
        if h in KEEP_INCLUDES:
            return line
        if h in DROP_INCLUDES:
            return '#include <c900.h>\t/* was <%s> */' % h
        note(f'unknown system include <{h}> mapped to c900.h')
        return '#include <c900.h>\t/* was <%s> (unknown) */' % h
    m = re.match(r'#\s*if\s+(!?)\s*defined\s*\(?\s*(\w+)\s*\)?\s*$', s)
    if m:
        return ('#ifndef ' if m.group(1) else '#ifdef ') + m.group(2)
    if re.match(r'#\s*elif\b', s):
        note(f'#elif needs manual rewrite: {s}')
    elif 'defined' in s:
        note(f'defined() needs manual rewrite: {s}')
    m = re.match(r'#\s*(warning|error)\b', s)
    if m and m.group(1) == 'warning':
        return '/* ' + s + ' */'
    return line

VA = ', '.join(VA_WORDS)

def fix_varargs(res):
    if 'va_' not in res:
        return res
    res = re.sub(r'^[ \t]*va_list[ \t]+\w+[ \t]*;[ \t]*\n', '', res, flags=re.M)
    res = re.sub(r'^[ \t]*va_(start|end)[ \t]*\([^;]*\)[ \t]*;[ \t]*\n', '', res, flags=re.M)
    subs = [(r'\bvfprintf\s*\(([^,]+),\s*([^,]+),\s*\w+\s*\)', r'fprintf(\1, \2, ' + VA + ')'),
            (r'\bvprintf\s*\(([^,]+),\s*\w+\s*\)', r'printf(\1, ' + VA + ')'),
            (r'\bvsprintf\s*\(([^,]+),\s*([^,]+),\s*\w+\s*\)', r'sprintf(\1, \2, ' + VA + ')'),
            (r'\bvsnprintf\s*\(([^,]+),\s*([^,]+),\s*([^,]+),\s*\w+\s*\)', r'snprintf(\1, \2, \3, ' + VA + ')'),
            (r'\bvw_printw\s*\(([^,]+),\s*([^,]+),\s*\w+\s*\)', r'wprintw(\1, \2, ' + VA + ')'),
            (r'\bvwprintw\s*\(([^,]+),\s*([^,]+),\s*\w+\s*\)', r'wprintw(\1, \2, ' + VA + ')'),
            (r'\bvwarnx\s*\(([^,]+),\s*\w+\s*\)', r'warnx(\1, ' + VA + ')'),
            (r'\bvwarn\s*\(([^,]+),\s*\w+\s*\)', r'warn(\1, ' + VA + ')'),
            (r'\bverrx\s*\(([^,]+),\s*([^,]+),\s*\w+\s*\)', r'errx(\1, \2, ' + VA + ')'),
            (r'\bverr\s*\(([^,]+),\s*([^,]+),\s*\w+\s*\)', r'err(\1, \2, ' + VA + ')')]
    for a, b in subs:
        res = re.sub(a, b, res)
    if re.search(r'\bva_(arg|list|start)\b', res):
        note('va_arg/va_list left over: rewrite by hand')
    return res

def rename_local(res, src):
    for old, new in RENAME.items():
        if re.search(r'^' + old + r'\s*\(', src, flags=re.M):
            res = re.sub(r'\b' + old + r'\b(?=\s*\()', new, res)
            note(f'local {old}() renamed {new}() (libc900 has its own)')
    return res

PROMOTE = {'char': 'int', 'unsigned char': 'int', 'u_char': 'int',
           'short': 'int', 'unsigned short': 'int', 'u_short': 'int',
           'bool': 'int', 'float': 'double', 'const char': 'int'}

def promote_params(txt):
    """K&R callers pass char/short as int and float as double, and the
    K&R definition reads them that way: the host-check prototype must say
    so too, or every call looks like a width mismatch."""
    parts = [p.strip() for p in txt.split(',')]
    out = []
    for p in parts:
        q = re.sub(r'\s+', ' ', p)
        # an unnamed or named scalar of a promoted type (not a pointer)
        m = re.fullmatch(r'((?:unsigned |const )?(?:char|short|u_char|u_short|bool|float))(\s+[A-Za-z_]\w*)?', q)
        if m and m.group(1) in PROMOTE:
            out.append(PROMOTE[m.group(1)] + (m.group(2) or ''))
        else:
            out.append(p)
    return ', '.join(out)

def add_c900_include(res):
    m = re.search(r'^#', res, flags=re.M)
    pos = m.start() if m else 0
    return res[:pos] + '#include <c900.h>\n' + res[pos:]

def main():
    src = open(sys.argv[1], encoding='latin1').read()
    # typedef names from the program's own headers (CARD, PLAYER, ...)
    extra = set()
    d = os.path.dirname(os.path.abspath(sys.argv[1]))
    for h in sorted(os.listdir(d)):
        if h.endswith('.h'):
            extra |= collect_typedefs(lex(open(os.path.join(d, h), encoding='latin1').read()))
    res = convert(src, sys.argv[1], extra)
    # one c900.h include is enough
    seen = False
    lines = []
    for ln in res.split('\n'):
        if ln.startswith('#include <c900.h>'):
            if seen:
                continue
            seen = True
        lines.append(ln)
    res = '\n'.join(lines)
    res = fix_varargs(res)
    res = rename_local(res, src)
    # cc1 dies ("no match, op=65") on a (void) cast of a pointer-valued
    # call such as (void)strcpy(...); a discarded value needs no cast
    res, n = re.subn(r'\(void\)\s*(?=[A-Za-z_*(])', '', res)
    # sig_t is Coherent's 16-bit signal-bit type, not a handler pointer:
    # a (sig_t) cast would cut the 4-byte function address in half
    res, m = re.subn(r'\(\s*sig_t\s*\)\s*', '', res)
    if m:
        note(f'{m} (sig_t) casts dropped (Coherent sig_t is an unsigned)')
    if n:
        note(f'{n} (void) casts dropped (cc1 rejects them on pointer calls)')
    if '__P(' in res and '<c900.h>' not in res and 'c900.h' not in res:
        res = add_c900_include(res)
    open(sys.argv[2], 'w', encoding='latin1').write(res)
    for r in report:
        print(r, file=sys.stderr)

if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Turn ANSI C into K&R C for Coherent 0.7.3's cc (gem900 AES port).

usage: unproto.py FILE [FILE ...]      (rewrites in place)

1. Function definitions with typed parameter lists become K&R:
       WORD f(WORD a, BYTE *b)\n{      ->   WORD f(a, b)\nWORD a;\nBYTE *b;\n{
   (VOID)/(void) parameter lists become ().
2. Function declarations (ending in ';') lose their parameter lists:
       EXTERN VOID f(PD *p);           ->   EXTERN VOID f();
   Function-pointer parameters are handled by matching parentheses.

It only touches code outside comments and string literals, and it
leaves anything it cannot parse alone (and says so).
"""
import re
import sys

IDENT = re.compile(r'[A-Za-z_]\w*')


def mask(src):
    """Copy of src with comments and strings blanked (same length)."""
    out = list(src)
    i, n = 0, len(src)
    while i < n:
        if src.startswith('/*', i):
            j = src.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif src[i] in '"\'':
            q = src[i]
            j = i + 1
            while j < n and src[j] != q:
                j += 2 if src[j] == '\\' else 1
            for k in range(i + 1, min(j, n)):
                if out[k] != '\n':
                    out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


KNOWN = {'0': 0, '1': 1, 'MULTIAPP': 0, 'SINGLAPP': 1}


def depth_mask(m):
    """Blank the #else/#elif branches (and directive lines) so brace
    counting follows one consistent branch of every conditional."""
    out, stack = [], []
    for line in m.split('\n'):
        t = line.strip()
        skip = any(stack)
        if t.startswith('#'):
            d = t[1:].strip().split()[0] if t[1:].strip() else ''
            if d in ('if', 'ifdef', 'ifndef'):
                # follow the branch the AES build takes where it is known
                # (SINGLAPP 1, MULTIAPP 0, literal 0/1); else the first
                arg = t[1:].strip()[len(d):].strip().split('/*')[0].strip()
                stack.append(d == 'if' and KNOWN.get(arg, 1) == 0)
            elif d in ('else', 'elif') and stack:
                stack[-1] = not stack[-1] if d == 'else' else True
            elif d == 'endif' and stack:
                stack.pop()
            out.append(' ' * len(line))
            continue
        out.append(' ' * len(line) if skip else line)
    return '\n'.join(out)


def is_decl(m, at):
    """True when the text before the name at `at`, back to the previous
    statement boundary, is a declaration prefix (type words and '*'),
    not part of an expression statement such as a call."""
    b = max(m.rfind(';', 0, at), m.rfind('{', 0, at), m.rfind('}', 0, at),
            m.rfind('\n#', 0, at))
    if b >= 0 and m[b] == '\n':
        b = m.find('\n', b + 1)
    prefix = m[b + 1:at]
    return re.fullmatch(r'[\s\w\*]*\b[A-Za-z_]\w*[\s\*]+', prefix) is not None \
        and not re.search(r'\b(return|else|do|case|goto|default)\b', prefix)


def split_params(p):
    parts, depth, cur = [], 0, ''
    for ch in p:
        if ch == ',' and depth == 0:
            parts.append(cur)
            cur = ''
            continue
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        cur += ch
    parts.append(cur)
    return [x.strip() for x in parts if x.strip()]


def param_name(decl):
    """Name declared by one ANSI parameter declaration."""
    m = re.search(r'\(\s*\*\s*([A-Za-z_]\w*)\s*\)', decl)   # function pointer
    if m:
        return m.group(1)
    names = IDENT.findall(re.sub(r'\[[^\]]*\]', '', decl))
    return names[-1] if names else None


def convert(src, fname):
    m = mask(src)
    dm = depth_mask(m)
    out, pos = [], 0
    # an identifier followed by '(' at depth 0 of the file
    i, n, depth = 0, len(m), 0
    edits = []
    while i < n:
        ch = dm[i]
        if ch == '{':
            depth += 1
        elif ch == '}':
            depth -= 1
        elif m[i] == '(' and depth == 0:
            # find matching ')'
            j, d = i, 0
            while j < n:
                if m[j] == '(':
                    d += 1
                elif m[j] == ')':
                    d -= 1
                    if d == 0:
                        break
                j += 1
            if j >= n:
                break
            before = m[:i].rstrip()
            name_m = re.search(r'([A-Za-z_]\w*)$', before)
            k = j + 1
            while k < n and m[k] in ' \t\n':
                k += 1
            params = m[i + 1:j]
            if name_m and name_m.group(1) not in ('if', 'while', 'for',
                                                  'switch', 'return', 'sizeof'):
                inner = params.strip()
                if k < n and m[k] == '{' and inner and re.search(r'\w\s+[\*\w]', inner) \
                        and not re.fullmatch(r'(VOID|void)', inner):
                    decls = split_params(m[i + 1:j])
                    names = [param_name(d) for d in decls]
                    if None in names or '...' in inner:
                        print(f'{fname}: left alone (cannot parse): {name_m.group(1)}({inner})')
                    else:
                        edits.append((i + 1, j, ', '.join(names),
                                      ''.join(d + ';\n' for d in decls)))
                elif k < n and m[k] == '{' and re.fullmatch(r'(VOID|void)', inner):
                    edits.append((i + 1, j, '', ''))
                elif k < n and m[k] in ';,' and inner and is_decl(m, name_m.start()):
                    # a prototype: drop the parameter list
                    edits.append((i + 1, j, '', ''))
            i = j
        i += 1
    for a, b, names, decls in reversed(edits):
        if decls:
            # params text, then the declarations right after the ')'
            close = b + 1
            nl = '\n'
            src = src[:a] + names + ')' + nl + decls.rstrip('\n') + src[close:]
        else:
            src = src[:a] + src[b:]
    # 3. parameter lists inside function-pointer declarators and casts:
    #    WORD (*cb)(WORD)  ->  WORD (*cb)()   (only when the list holds types)
    fp = re.compile(r'(\(\s*\*\s*\w*\s*\))\s*\(([^()]*)\)')
    def fpfix(mo):
        inner = mo.group(2)
        if re.search(r'\b(VOID|void|WORD|UWORD|BYTE|UBYTE|LONG|ULONG|int|char|'
                     r'long|short|unsigned|BOOLEAN|LPVOID|LPBYTE|LPWORD|LPTREE|'
                     r'struct|PD|EVB|GRECT|OBJECT)\b', inner):
            return mo.group(1) + '()'
        return mo.group(0)
    m2 = mask(src)
    pieces, last = [], 0
    for mo in fp.finditer(m2):
        new = fpfix(re.match(fp, src[mo.start():mo.end()]) or mo)
        pieces.append(src[last:mo.start()])
        pieces.append(new if new != src[mo.start():mo.end()] else src[mo.start():mo.end()])
        last = mo.end()
    pieces.append(src[last:])
    src2 = ''.join(pieces)
    if src2 != src:
        edits.append(None)
    return src2, len(edits)


def main():
    for f in sys.argv[1:]:
        s = open(f, encoding='latin-1').read()
        t, k = convert(s, f)
        if t != s:
            open(f, 'w', encoding='latin-1').write(t)
        print(f'{f}: {k} edits')


main()

#!/usr/bin/env python3
"""Mechanical fixes for Coherent 0.7.3 cc (gem900 AES port), in place.

usage: coherentize.py FILE [FILE ...]

1. // comments become /* */ (Coherent cc is pre-C99).
2. Preprocessor lines lose leading white space ('\t#define' is an
   "illegal # construct" to Coherent cpp).
3. (void *) / (VOID *) / (VOID FAR *) casts become (char *): Coherent
   cc has no void pointers ("illegal use of void type").
Comments and string literals are left alone.
"""
import re
import sys


def fix_line_comments(src):
    out, i, n = [], 0, len(src)
    while i < n:
        if src.startswith('/*', i):
            j = src.find('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append(src[i:j])
            i = j
        elif src[i] in '"\'':
            q, j = src[i], i + 1
            while j < n and src[j] != q and src[j] != '\n':
                j += 2 if src[j] == '\\' else 1
            out.append(src[i:j + 1])
            i = j + 1
        elif src.startswith('//', i):
            j = src.find('\n', i)
            j = n if j < 0 else j
            body = src[i + 2:j].replace('*/', '* /').rstrip()
            out.append('/*' + body + ' */')
            i = j
        else:
            out.append(src[i])
            i += 1
    return ''.join(out)


def main():
    for f in sys.argv[1:]:
        s = open(f, encoding='latin-1').read()
        t = fix_line_comments(s)
        t = re.sub(r'^[ \t]+#', '#', t, flags=re.M)
        t = re.sub(r'\(\s*(?:void|VOID)\s*(?:FAR\s*|far\s*)?\*\s*\)', '(char *)', t)
        t = re.sub(r'\(\s*(?:FAR|far)\s+(?:void|VOID)\s*\*\s*\)', '(char *)', t)
        t = re.sub(r'\(\s*(?:VOID|void)\s+(?:FAR|far)\s*\*\s*\)', '(char *)', t)
        if t != s:
            open(f, 'w', encoding='latin-1').write(t)
            print('fixed', f)


main()

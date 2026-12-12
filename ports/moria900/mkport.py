#!/usr/bin/env python3
"""Prepare Umoria 5.6 for building inside Coherent 0.7.3 on the C900.

usage: mkport.py UMORIA_DIR COHERENT_SYSROOT_INCLUDE OUTDIR

UMORIA_DIR is a checkout of dungeons-of-moria/umoria at v5.6.0 (GPL-3+).
Writes floppy-sized trees OUTDIR/m9a, m9b and m9c, to be copied to
/work/m9 in Coherent (m9a/srca to /work/m9/srca and so on). They hold:
  src?/*.c    every Umoria module except io.c and unix.c, preprocessed
              on the host (Coherent's cpp crashes on #if defined() and
              has no #elif) against Coherent's own headers plus stubs,
              with (void) casts removed (they crash cc's code generator);
              io900.c (the tile front end) and c900.c in place of the two;
              c9gfx.c (the hi-res renderer).
  segld/      segld.c and libref.c (which pulls into the resident every
              libc routine the modules call)
  lib/        tiles.bin, font.bin and Umoria's help and news files
  mkmoria     the Coherent sh script that compiles and installs it all

Coherent's cc keeps a program's code and data in one 64 KB segment and
Umoria is about four times that, so the game is built as separate
objects (cc -c) that segld loads into heap segments at run time.
"""
import os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
LIBDIR = '/usr/games/lib/moria'
CCX = '/bin/ccx -VSPVAL -VSUREG -VSUVAR'	# cc without -VSINU (struct members)

STUBS = {
    'string.h': 'char *strcpy(), *strncpy(), *strcat(), *strncat(), *strchr(), *strrchr();\n'
                'char *index(), *rindex();\nint strcmp(), strncmp(), strlen();\n',
    'strings.h': '#include <string.h>\n',
    'memory.h': 'char *memcpy(), *memset();\n',
    'stdlib.h': 'char *malloc(), *calloc(), *realloc(), *getenv();\nlong atol();\nint atoi(), abs();\n',
    'unistd.h': '',
    'time.h': '#include <sys/time.h>\n',
    'ncurses.h': '',
    'curses.h': '',
    'limits.h': '#define UINT_MAX 0xFFFF\n#define INT_MAX 32767\n#define LONG_MAX 2147483647L\n',
    'fcntl.h': '#define O_RDONLY 0\n#define O_WRONLY 1\n#define O_RDWR 2\n',
    'sys/file.h': '#define O_RDONLY 0\n#define O_WRONLY 1\n#define O_RDWR 2\n',
    'sys/param.h': '#define MAXPATHLEN 128\n',
    'sys/ioctl.h': '#include <sgtty.h>\n',
    'sys/wait.h': '',
    'termio.h': '#include <sgtty.h>\n',
}

# what Coherent's headers lack; c900.c's topen() gives the O_ flags meaning
COMPAT = """#define O_CREAT 0x100
#define O_EXCL 0x200
#define O_TRUNC 0x400
#define L_SET 0
#define SIGFPE 12
#define SIGILL 13
#define SIGIOT 14
#define SIGBUS 15
#define LOCK_SH 1
#define LOCK_EX 2
#define LOCK_NB 4
#define LOCK_UN 8
#define L_INCR 1
#define L_XTND 2
#define ERR (-1)
#define OK 0
"""

def stripvoid(text):
    """Coherent's code generator dies on (void) applied to a call that
    returns a pointer or long ("No match / Cast S8"): drop the casts.
    Its parser also takes a trailing comma in a full initializer list as
    the start of one entry too many ("missing }"): drop those too."""
    text = re.sub(r'\(void\)\s*(?=[A-Za-z_(*])', '', text)
    return re.sub(r',(\s*)\}', r'\1}', text)

# cc2 "address error ... Fatal error: asmgen": the Z8000 has no 32-bit
# AND/OR, and cc2 cannot split a long operand reached through a pointer
# into its two words. In these files, compile without register (that
# alone fixes some) and read the long bit-flag fields through lget()
# (c900.c), so the operand is a value in registers.
NOREG = ('dungeon.c', 'misc1.c', 'moria1.c', 'moria2.c', 'recall.c')
_IDX = r'\[(?:[^\[\]]|\[[^\[\]]*\])*\]'
LONGF = re.compile(r'(?<![\w.>&])((?:\w+(?:' + _IDX + r')*(?:->|\.))+)'
                   r'(cmove|spells|r_cmove|r_spells|flags|status)\b'
                   r'(?!\s*(?:\.|->|[-+*/|&^]?=(?!=)|\+\+|--))')

# the same cc2 limit in code lgetfix() cannot reach: (file, old, new)
PATCHES = [
    ('misc1.c', '''    if (*test & mask) {
      *test &= ~mask;''', '''    if ((v = *test) & mask) {
      *test = v & ~mask;'''),
    ('misc1.c', '''   int32u mask = 0x1;''', '''   int32u mask = 0x1, v;'''),
    # build_tunnel's 8 KB of locals (on top of cave_gen's 1.6 KB) fault
    # past what the kernel will grow the stack by; neither recurses
    ('generate.c', '''  coords tunstk[1000], wallstk[1000];''',
                   '''  static coords tunstk[1000], wallstk[1000];'''),
    ('generate.c', '''  int16 yloc[400], xloc[400];''', '''  static int16 yloc[400], xloc[400];'''),
    # DEBUG (temporary): report the cave when alloc_object finds no spot
    ('misc3.c', '''int typ, num;
{
  register int i, j, k;
  for (k = 0; k < num; k++)
    {
      do
	{
	  i = randint(cur_height) - 1;
	  j = randint(cur_width) - 1;
	}''', '''int typ, num;
{
  register int i, j, k;
  long c9n = 0;
  for (k = 0; k < num; k++)
    {
      do
	{
	  i = randint(cur_height) - 1;
	  j = randint(cur_width) - 1;
	  if (++c9n == 20000L) c9dump(typ, i, j);
	}'''),
]

def cavefix(name, text):
    """The 52 KB cave array is a common the C900 tools mishandle, and
    as a pointer to rows cave[y] would be y * 792 bytes in, past 32767
    for y > 41: cc sign-extends that int offset. So cave becomes an
    array of 66 row pointers into one block that io900.c's init_curses()
    allocates inside one segment; cave[y][x] works unchanged."""
    text = text.replace('extern cave_type cave[66][198];', 'extern cave_type *cave[66];')
    if name == 'variable.c':
        if 'cave_type cave[66][198];' not in text:
            raise SystemExit('variable.c: cave definition not found')
        text = text.replace('cave_type cave[66][198];', 'cave_type *cave[66];')
    text = CAVET.sub('typedef struct cave_type\n{\n  unsigned int cptr : 8;\n  unsigned int tptr : 8;\n'
                     '  unsigned int fval : 8;\n', text)
    return text.replace('sizeof (cave)', '((unsigned)(66 * 198 * sizeof(cave_type)))')

# cc puts the cave flag bit fields in an int unit at odd offset 3, and a
# store to one rewrites the word at offset 2, zeroing fval. Umoria's own
# AMIGA layout keeps every field in word-aligned int units, same 4 bytes.
CAVET = re.compile(r'typedef struct cave_type\s*\{\s*int8u cptr;\s*int8u tptr;\s*int8u fval;\s*')

def lgetfix(text):
    return 'long lget();\n' + LONGF.sub(r'lget(&\1\2)', text)

def w(path, text, mode='w'):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, mode) as f:
        f.write(text)

def preprocess(work, sysroot, path, extra=()):
    r = subprocess.run(['gcc', '-E', '-P', '-traditional-cpp', '-nostdinc', '-undef',
                        '-DZ8001', '-DCOHERENT', '-DNO_STDINT', '-Dunix', *extra,
                        '-Dentry=c9entry',	# entry is a keyword to Coherent cc
                        '-I', os.path.join(work, 'hdr'), '-I', os.path.join(work, 'stubs'),
                        '-I', sysroot, '-include', os.path.join(work, 'stubs', 'c900compat.h'),
                        path], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f'host cpp failed on {path}:\n{r.stderr[:3000]}')
    text = '\n'.join(ln for ln in r.stdout.split('\n') if ln.strip())
    return stripvoid(text) + '\n'

def libc_names():
    return set(ln.split()[0] for ln in open(os.path.join(HERE, 'libc.syms'))
               if ln.strip() and not ln.startswith('#'))

def libref(sources):
    """libref.c: a table of every libc routine and variable the modules
    name, so the resident segld links them in for the modules to use."""
    have = libc_names()
    words = set()
    for text in sources:
        words |= set(re.findall(r'\b[A-Za-z_][A-Za-z0-9_]*\b', text))
    funcs, data = [], []
    for n in sorted(have):
        if not n.endswith('_') or n[:-1] not in words:
            continue
        c = n[:-1]
        if c in ('main', 'exit', 'printf', 'malloc', 'open', 'read', 'close', 'lseek',
                 'getenv', 'fopen', 'fgets', 'fclose'):
            continue		# segld uses these itself
        (data if c in ('_ctype', 'sys_errlist', 'sys_nerr', 'timezone', 'tzname',
                       '_iob', '_stdin', '_stdout', '_stderr') else funcs).append(c)
    out = ['/* generated by mkport.py: libc for the loaded modules */']
    for c in funcs:
        out.append(f'int {c}();')
    for c in data:
        out.append(f'extern char {c}[];')
    out.append('int (*libreff[])() = {')
    out += [f'\t{c},' for c in funcs] + ['\t0', '};']
    out.append('char *librefd[] = {')
    out += [f'\t{c},' for c in data] + ['\t0', '};']
    return '\n'.join(out) + '\n', funcs + data

def main():
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    um, sysroot, out = sys.argv[1:4]
    src = os.path.join(um, 'source')
    work = os.path.join(out, 'work')
    shutil.rmtree(out, ignore_errors=True)
    for name, text in STUBS.items():
        w(os.path.join(work, 'stubs', name), text)
    w(os.path.join(work, 'stubs', 'c900compat.h'), COMPAT)
    hdr = os.path.join(work, 'hdr')
    os.makedirs(hdr)
    for name in os.listdir(src):
        if name.endswith('.h'):
            shutil.copy(os.path.join(src, name), hdr)
    cfg = open(os.path.join(src, 'config.h')).read()
    cfg = cfg.replace('#define DEBIAN_LINUX', '/* not DEBIAN_LINUX */')
    cfg = cfg.replace('/home/dgrabiner/moria-5.6/files/', LIBDIR + '/')
    w(os.path.join(hdr, 'config.h'), cfg)
    for name in ('c9gfx.h',):
        shutil.copy(os.path.join(HERE, 'gfx', name), hdr)
    # the tile set and font, and tiles.h for io900.c
    tiles = os.path.join(work, 'tiles')
    subprocess.run([sys.executable, os.path.join(HERE, 'tiles', 'mktiles.py'), tiles], check=True)
    shutil.copy(os.path.join(tiles, 'tiles.h'), hdr)

    mods = []		# (name, preprocessed text)
    for name in sorted(os.listdir(src)):
        if not name.endswith('.c') or name in ('io.c',):
            continue
        shutil.copy(os.path.join(src, name), hdr)
        extra = ('-Dmain=umain',) if name == 'main.c' else ()
        if name in NOREG:
            extra += ('-Dregister=',)
        text = preprocess(work, sysroot, os.path.join(hdr, name), extra)
        if name in NOREG:
            text = lgetfix(text)
        text = cavefix(name, text)
        for f, old, new in PATCHES:
            if f == name:
                if old not in text:
                    raise SystemExit(f'patch for {f} no longer applies:\n{old}')
                text = text.replace(old, new)
        mods.append((name, text))
    for path in ('src/io900.c', 'src/c900.c', 'gfx/c9gfx.c'):
        shutil.copy(os.path.join(HERE, path), hdr)
        mods.append((os.path.basename(path),
                     cavefix(path, preprocess(work, sysroot, os.path.join(hdr, os.path.basename(path))))))
    ref, names = libref(t for _, t in mods)

    # three floppies' worth: the expanded headers make ~1.2 MB in all
    trees = ['m9a', 'm9b', 'm9c']
    total = sum(len(t) for _, t in mods)
    acc, where = 0, {}
    for name, text in mods:
        part = min(int(acc * 3 / total), 2)
        acc += len(text)
        w(os.path.join(out, trees[part], 'src' + trees[part][-1], name), text)
        where[name] = 'src' + trees[part][-1]
    w(os.path.join(out, 'm9c', 'segld', 'segld.c'), open(os.path.join(HERE, 'segld', 'segld.c')).read())
    w(os.path.join(out, 'm9c', 'segld', 'libref.c'), ref)
    w(os.path.join(out, 'm9c', 'segld', 'bft.c'), BFT)	# DEBUG (temporary)
    os.makedirs(os.path.join(out, 'm9c', 'lib'))
    for f in ('tiles.bin', 'font.bin'):
        shutil.copy(os.path.join(tiles, f), os.path.join(out, 'm9c', 'lib', f))
    for f in sorted(os.listdir(os.path.join(um, 'files'))):
        shutil.copy(os.path.join(um, 'files', f), os.path.join(out, 'm9c', 'lib', f))
    w(os.path.join(out, 'm9c', 'mkmoria'), mkmoria([n for n, _ in mods], where))
    shutil.rmtree(work)
    for t in trees:
        size = sum(os.path.getsize(os.path.join(r, f))
                   for r, _, fs in os.walk(os.path.join(out, t)) for f in fs)
        print(f'{t}: {size} bytes')
    print(f'libref: {len(names)} libc names')

BFT = r"""/* DEBUG (temporary): does a store to a bit field clobber fval? */
typedef struct ct { unsigned int a : 8, b : 8, f : 8; unsigned int lr : 1, fm : 1, pl : 1, tl : 1; } ct;
ct c[8];
dumpc(s) char *s; { int i; unsigned char *q = (unsigned char *)c;
  printf("%s:", s); for (i = 0; i < 16; i++) printf(" %02x", q[i]); printf("\n");
  for (i = 0; i < 32; i++) q[i] = 0; }
main()
{
  register ct *p; ct *u; register int j; int k; unsigned char fl = 2;
  printf("sizeof %d\n", sizeof(ct));
  c[0].f = 7; dumpc("f=7");
  c[0].lr = 1; dumpc("lr=1");
  c[0].tl = 1; dumpc("tl=1");
  c[0].f = 7; c[0].lr = 1; dumpc("f=7 lr=1");
  p = &c[0]; for (j = 0; j < 3; j++) { p->f = fl; p->lr = 1; p++; } dumpc("reg loop");
  u = &c[0]; for (k = 0; k < 3; k++) { u->f = fl; u->lr = 1; u++; } dumpc("auto loop");
  p = &c[0]; for (j = 0; j < 3; j++) { p->f = fl; p++; } dumpc("reg f only");
  return 0;
}
"""

def mkmoria(names, where):
    """Coherent sh (':' comments only, no case, no backticks): compile,
    link the resident, install. Floppy trees are copied to /work/m9 first."""
    L = '/work/m9/build.log'
    o = [': build Umoria for the C900', f'L={L}', 'cd /work/m9', 'echo "== moria900 build" > $L',
         'mkdir /usr/games', 'mkdir /usr/games/lib', f'cpdir /work/m9/lib {LIBDIR}',
         f'mkdir {LIBDIR}/obj', f'ls -l {LIBDIR} >> $L']
    for n in names:
        b = n[:-2]
        o += [f'echo "-- {b}" >> $L',
              f'{CCX} -c {where[n]}/{n} > err.txt 2>&1', 'echo "cc $?" >> $L', 'sed -n 1,6p err.txt >> $L',
              f'mv {b}.o {LIBDIR}/obj/{b}.o', f'size {LIBDIR}/obj/{b}.o >> $L 2>&1', 'sync']
    o += [f'nm {LIBDIR}/obj/variable.o >> $L 2>&1',
          'echo "== segld" >> $L', 'cd /work/m9/segld',
          'cc segld.c libref.c > err.txt 2>&1', 'echo "cc $?" >> $L', 'sed -n 1,20p err.txt >> $L',
          f'mv l.out {LIBDIR}/segld', f'size {LIBDIR}/segld >> $L 2>&1',
          'echo "== bft" >> $L', f'{CCX} -o bft bft.c >> $L 2>&1', 'echo "cc $?" >> $L', './bft >> $L 2>&1',
          'cd /work/m9']
    for i, n in enumerate(names):
        o.append(f'echo {LIBDIR}/obj/{n[:-2]}.o {">" if i == 0 else ">>"} {LIBDIR}/moria.lst')
    o += [f'echo SEGLD={LIBDIR}/segld > /usr/games/moria', 'echo export SEGLD >> /usr/games/moria',
          f'echo exec {LIBDIR}/segld {LIBDIR}/moria.lst \'$*\' >> /usr/games/moria',
          'chmod 755 /usr/games/moria', 'cat /usr/games/moria >> $L',
          'echo "== smoke" >> $L', f'SEGLD={LIBDIR}/segld', 'export SEGLD',
          f'{LIBDIR}/segld -v {LIBDIR}/moria.lst < /dev/null >> $L 2>&1', 'echo "run $?" >> $L',
          'sync', 'echo M9 DONE']
    return '\n'.join(o) + '\n'

if __name__ == '__main__':
    main()

/*
 * segld.c - a hand-made large model for Coherent 0.7.3 on the C900.
 *
 * Coherent's cc puts a program's code and static data in one 64 KB
 * segment, but malloc hands out memory from other segments, and code
 * runs from there. The compiler addresses every global and every call
 * with a full segmented address and its objects carry relocation
 * records, so this resident program can load ordinary cc -c objects
 * into heap blocks (one block per object, possibly in different
 * segments), relocate them, link them to each other and to the libc
 * already linked into this program, and call their main().
 *
 * usage: segld [-v] LIST [args...]
 *   LIST is a text file naming the objects, one per line. The resident
 *   symbol table is read from the file named by the environment
 *   variable SEGLD (default /usr/games/lib/segld). argv[0] for the
 *   loaded main is LIST.
 *
 * Object format (Coherent 0.7.3, Z8001; reverse engineered from cc
 * output, see README): 48-byte header, then text, data, debug,
 * symbols (22 bytes: name[16], type u16, addr), relocation stream.
 * Little-endian u16, longs as two little-endian u16 high word first.
 * Object addresses are linear: text from 0, data right after, bss
 * after data.
 *
 * K&R C for Coherent cc. GPL-3.0-or-later.
 */
#include <stdio.h>

#define HDRSZ	48
#define NSEG	9
#define S_TEXT	0
#define S_DATA	4
#define S_BSS	5
#define S_SYM	7
#define S_REL	8
#define T_ABS	9
#define T_REF	10
#define T_GLOBAL 0x10
#define NCPLN	16
#define SYMSZ	22
#define LR_SEG	0x0F
#define LR_PCR	0x10
#define LR_OP	0xE0
#define LR_BYTE	0x00
#define LR_WORD	0x20
#define LR_LONG	0x40
#define MAXMOD	96	/* GEM: AES 39 + Desktop 25 modules */
#define HASHSZ	1024

char *malloc();
long lseek();
int open(), read(), close();
char *getenv();

struct sym {
	char name[NCPLN];
	long addr;		/* segmented: seg << 24 | offset; -1 undefined */
	long csize;		/* largest common size seen, if a common */
	struct sym *next;
};

struct mod {
	char path[64];
	long size[NSEG];
	char *base;		/* text, data and bss, contiguous */
	int nsym;
	struct sym **local;	/* this object's symbol index -> symbol */
};

struct sym *hash[HASHSZ];
struct mod mods[MAXMOD];
int nmods;
int verbose;
int errors;

int le16(p)
char *p;
{
	return ((p[0] & 0xFF) | (p[1] & 0xFF) << 8);
}

long canon(p)
char *p;
{
	return (((long)le16(p) << 16) | ((long)le16(p + 2) & 0xFFFFL));
}

int hashof(s)
char *s;
{
	int h, i;

	h = 0;
	for (i = 0; i < NCPLN && s[i]; i++)
		h = (h * 31 + (s[i] & 0xFF)) & (HASHSZ - 1);
	return (h);
}

int symeq(a, b)
char *a, *b;
{
	int i;

	for (i = 0; i < NCPLN; i++) {
		if (a[i] != b[i])
			return (0);
		if (a[i] == 0)
			return (1);
	}
	return (1);
}

struct sym *lookup(name)
char *name;
{
	struct sym *s;

	for (s = hash[hashof(name)]; s; s = s->next)
		if (symeq(s->name, name))
			return (s);
	return (NULL);
}

struct sym *enter(name, addr)
char *name;
long addr;
{
	struct sym *s;
	int h, i;

	if ((s = lookup(name)) != NULL) {
		s->addr = addr;		/* a module overrides the resident */
		return (s);
	}
	s = (struct sym *)malloc(sizeof(struct sym));
	if (s == NULL) {
		printf("segld: out of memory for symbols\n");
		exit(1);
	}
	for (i = 0; i < NCPLN; i++)
		s->name[i] = 0;
	for (i = 0; i < NCPLN && name[i]; i++)
		s->name[i] = name[i];
	s->addr = addr;
	s->csize = 0;
	h = hashof(s->name);
	s->next = hash[h];
	hash[h] = s;
	return (s);
}

/* a symbol of one object only: not in the hash table */
struct sym *privsym(name, addr)
char *name;
long addr;
{
	struct sym *s;
	int i;

	s = (struct sym *)malloc(sizeof(struct sym));
	if (s == NULL) {
		printf("segld: out of memory for symbols\n");
		exit(1);
	}
	for (i = 0; i < NCPLN; i++)
		s->name[i] = name[i];
	s->addr = addr;
	s->csize = 0;
	s->next = NULL;
	return (s);
}

long segaddr(p)
char *p;
{
	return ((long)p);
}

/* a block of n bytes that does not cross a segment boundary */
char *segalloc(n)
long n;
{
	char *p;
	long a;
	int tries;

	if (n > 65000L)
		return (NULL);
	for (tries = 0; tries < 4; tries++) {
		p = malloc((unsigned)n);
		if (p == NULL)
			return (NULL);
		a = segaddr(p) & 0xFFFFL;
		if (a + n <= 0x10000L)
			return (p);
		/* leak it: the next block starts in a fresh segment */
	}
	return (NULL);
}

int readat(fd, off, buf, n)
int fd;
long off;
char *buf;
long n;
{
	int k;

	lseek(fd, off, 0);
	while (n > 0) {
		k = n > 16384L ? 16384 : (int)n;
		if (read(fd, buf, k) != k)
			return (-1);
		buf += k;
		n -= k;
	}
	return (0);
}

void readhdr(fd, size)
int fd;
long size[];
{
	char h[HDRSZ];
	int i;

	lseek(fd, 0L, 0);
	if (read(fd, h, HDRSZ) != HDRSZ || le16(h) != 0407) {
		size[0] = -1;
		return;
	}
	for (i = 0; i < NSEG; i++)
		size[i] = ((long)le16(h + 10 + 4 * i) & 0xFFFFL) |
		    ((long)le16(h + 12 + 4 * i) << 16);
}

/* resident symbols: our own l.out, written by ld (addresses final) */
void resident(path)
char *path;
{
	int fd, i;
	long size[NSEG], off, n;
	char e[SYMSZ];

	if ((fd = open(path, 0)) < 0) {
		printf("segld: cannot open resident %s\n", path);
		exit(1);
	}
	readhdr(fd, size);
	if (size[0] < 0) {
		printf("segld: %s is not an l.out\n", path);
		exit(1);
	}
	off = HDRSZ + size[0] + size[1] + size[3] + size[4] + size[6];
	n = size[S_SYM] / SYMSZ;
	lseek(fd, off, 0);
	for (i = 0; i < n; i++) {
		if (read(fd, e, SYMSZ) != SYMSZ)
			break;
		if ((le16(e + 16) & T_GLOBAL) && (le16(e + 16) & 0x0F) != T_REF)
			enter(e, canon(e + 18));
	}
	close(fd);
	if (verbose)
		printf("segld: %ld resident symbols\n", n);
}

/* pass 1: load an object's image and define its globals */
void load(m)
struct mod *m;
{
	int fd, i, t;
	long img, off, a;
	char e[SYMSZ];
	char *p;
	struct sym *s;

	if ((fd = open(m->path, 0)) < 0) {
		printf("segld: cannot open %s\n", m->path);
		exit(1);
	}
	readhdr(fd, m->size);
	if (m->size[0] < 0 || m->size[1] || m->size[2] || m->size[3]) {
		printf("segld: %s: unsupported object\n", m->path);
		exit(1);
	}
	img = m->size[S_TEXT] + m->size[S_DATA] + m->size[S_BSS];
	if ((m->base = segalloc(img + 2)) == NULL) {
		printf("segld: %s: no room for %ld bytes\n", m->path, img);
		exit(1);
	}
	if (readat(fd, (long)HDRSZ, m->base,
	    m->size[S_TEXT] + m->size[S_DATA]) < 0) {
		printf("segld: %s: short read\n", m->path);
		exit(1);
	}
	p = m->base + m->size[S_TEXT] + m->size[S_DATA];
	for (a = 0; a < m->size[S_BSS]; a++)
		*p++ = 0;
	m->nsym = m->size[S_SYM] / SYMSZ;
	m->local = (struct sym **)malloc(m->nsym * sizeof(struct sym *) + 4);
	off = HDRSZ + m->size[S_TEXT] + m->size[S_DATA] + m->size[6];
	lseek(fd, off, 0);
	for (i = 0; i < m->nsym; i++) {
		read(fd, e, SYMSZ);
		t = le16(e + 16);
		a = canon(e + 18);
		m->local[i] = NULL;
		if ((t & 0x0F) == T_REF) {
			/* undefined, or a common of size a: commons are
			 * allocated once every object is in (commons()) */
			s = lookup(e);
			if (s == NULL)
				s = enter(e, -1L);
			if (a < 0)	/* cc sign-extends sizes of 32-64 KB */
				a &= 0xFFFFL;
			if (a > s->csize)
				s->csize = a;
			m->local[i] = s;
		} else if ((t & 0x0F) == T_ABS) {
			m->local[i] = lookup(e);	/* e.g. SS: resident's */
			if (m->local[i] == NULL)
				m->local[i] = enter(e, a);
		} else {
			/* defined here: linear object address -> real */
			a = segaddr(m->base) + (a & 0xFFFFL);
			if (t & T_GLOBAL)
				m->local[i] = enter(e, a);
			else
				m->local[i] = privsym(e, a);
		}
	}
	close(fd);
	if (verbose)
		printf("segld: %s %ld+%ld+%ld at %lx\n", m->path, m->size[0],
		    m->size[4], m->size[5], segaddr(m->base));
}

/* give every common nobody defined a zeroed block of its own */
void commons()
{
	struct sym *s;
	char *p;
	long a;
	int h;

	for (h = 0; h < HASHSZ; h++)
		for (s = hash[h]; s; s = s->next) {
			if (s->addr == -1L && s->csize <= 0 && verbose)
				printf("segld: %.16s undefined (size %ld)\n",
				    s->name, s->csize);
			if (s->addr != -1L || s->csize <= 0)
				continue;
			p = segalloc(s->csize + 2);
			if (p == NULL) {
				printf("segld: no room for common %.16s (%ld)\n",
				    s->name, s->csize);
				exit(1);
			}
			for (a = 0; a < s->csize; a++)
				p[a] = 0;
			s->addr = segaddr(p);
			if (verbose)
				printf("segld: common %.16s %ld at %lx\n",
				    s->name, s->csize, s->addr);
		}
}

/* store a segmented address; keep the long-form flag of the old one */
void putaddr(p, v, kind)
char *p;
long v;
int kind;
{
	int seg;
	unsigned off;

	seg = (v >> 24) & 0x7F;
	off = v & 0xFFFF;
	switch (kind) {
	case LR_LONG:
		p[0] = (p[0] & 0x80) | seg;
		p[1] = 0;
		p[2] = off >> 8;
		p[3] = off;
		break;
	case LR_WORD:
		p[0] = off >> 8;
		p[1] = off;
		break;
	case LR_BYTE:
		p[0] = (p[0] & 0x80) | seg;
		break;
	}
}

long getaddr(p, kind)
char *p;
int kind;
{
	switch (kind) {
	case LR_LONG:
		return (((long)(p[0] & 0x7F) << 24) |
		    ((long)(p[2] & 0xFF) << 8) | (p[3] & 0xFF));
	case LR_WORD:
		return (((long)(p[0] & 0xFF) << 8) | (p[1] & 0xFF));
	}
	return (0L);
}

/* pass 2: apply the relocation stream */
void relocate(m)
struct mod *m;
{
	int fd, op, seg, kind, sn;
	long off, n, at, v, base;
	char r[8];
	struct sym *s;

	fd = open(m->path, 0);
	off = HDRSZ + m->size[S_TEXT] + m->size[S_DATA] + m->size[6] +
	    m->size[S_SYM];
	lseek(fd, off, 0);
	base = segaddr(m->base);
	for (n = m->size[S_REL]; n > 0; ) {
		if (read(fd, r, 5) != 5)
			break;
		n -= 5;
		op = r[0] & 0xFF;
		seg = op & LR_SEG;
		kind = op & LR_OP;
		at = canon(r + 1);
		s = NULL;
		if (seg == S_SYM) {
			if (read(fd, r + 5, 2) != 2)
				break;
			n -= 2;
			sn = le16(r + 5);
			if (sn >= m->nsym || (s = m->local[sn]) == NULL ||
			    s->addr == -1L) {
				printf("segld: %s: undefined symbol %.16s\n",
				    m->path, s ? s->name : "?");
				errors++;
				continue;
			}
		}
		if (op & LR_PCR) {
			printf("segld: %s: pc-relative reloc at %lx\n", m->path, at);
			errors++;
			continue;
		}
		if (kind != LR_LONG && kind != LR_WORD && kind != LR_BYTE) {
			printf("segld: %s: reloc op %o\n", m->path, op);
			errors++;
			continue;
		}
		v = getaddr(m->base + at, kind) & 0xFFFFL;
		if (s != NULL)
			v = s->addr + v;
		else if (seg == S_TEXT || seg == S_DATA || seg == S_BSS)
			v = base + v;
		else {
			printf("segld: %s: reloc to segment %d\n", m->path, seg);
			errors++;
			continue;
		}
		putaddr(m->base + at, v, kind);
	}
	close(fd);
}

main(argc, argv)
int argc;
char *argv[];
{
	FILE *f;
	char line[80], *res;
	int i, k;
	struct sym *s;
	int (*umainp)();

	if (argc > 1 && argv[1][0] == '-' && argv[1][1] == 'v') {
		verbose = 1;
		argc--;
		argv++;
	}
	if (argc < 2) {
		printf("usage: segld [-v] list [args]\n");
		exit(2);
	}
	if ((res = getenv("SEGLD")) == NULL)
		res = "/usr/games/lib/segld";
	resident(res);
	if ((f = fopen(argv[1], "r")) == NULL) {
		printf("segld: cannot open %s\n", argv[1]);
		exit(1);
	}
	while (fgets(line, sizeof line, f) != NULL && nmods < MAXMOD) {
		for (k = 0; line[k] && line[k] != '\n'; k++)
			;
		line[k] = 0;
		if (k == 0 || line[0] == ':')
			continue;
		for (i = 0; i <= k && i < 63; i++)
			mods[nmods].path[i] = line[i];
		nmods++;
	}
	/* a module past the limit is an error, not left out */
	while (fgets(line, sizeof line, f) != NULL)
		if (line[0] != '\n' && line[0] != ':') {
			printf("segld: more than %d modules\n", MAXMOD);
			exit(1);
		}
	fclose(f);
	for (i = 0; i < nmods; i++)
		load(&mods[i]);
	commons();
	for (i = 0; i < nmods; i++)
		relocate(&mods[i]);
	if (errors) {
		printf("segld: %d errors\n", errors);
		exit(1);
	}
	if ((s = lookup("umain_")) == NULL) {
		printf("segld: no umain in the modules\n");
		exit(1);
	}
	umainp = (int (*)())s->addr;
	if (verbose)
		printf("segld: umain at %lx\n", s->addr);
	exit((*umainp)(argc - 1, argv + 1));
}

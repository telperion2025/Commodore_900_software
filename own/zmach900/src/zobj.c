/*
 * zobj.c - zm900 object tree and properties.
 *
 * Copyright (c) 2026 Andrew Christison.  MIT licence (see ../LICENSE).
 */
#include "zm.h"

/* address of object O's entry */
zaddr
oaddr(o)
	int o;
{
	if (o <= 0)
		zfatal("reference to object 0");
	if (zver <= 3)
		return (zobjt + 62L + 9L * (long)(o - 1));
	return (zobjt + 126L + 14L * (long)(o - 1));
}

int
oattr(o, a)
	int o, a;
{
	if (o == 0)
		return (0);
	return ((zgetb(oaddr(o) + (long)(a >> 3)) >> (7 - (a & 7))) & 1);
}

void
oattrs(o, a, on)
	int o, a, on;
{
	zaddr p;
	int b;

	if (o == 0)
		return;
	p = oaddr(o) + (long)(a >> 3);
	b = zgetb(p);
	if (on)
		b |= 0x80 >> (a & 7);
	else
		b &= ~(0x80 >> (a & 7));
	zsetb(p, b);
}

/* tree links: which 0 parent, 1 sibling, 2 child */
static int
olink(o, which)
	int o, which;
{
	if (o == 0)
		return (0);
	if (zver <= 3)
		return (zgetb(oaddr(o) + 4L + (long)which));
	return ((int)zgetw(oaddr(o) + 6L + 2L * (long)which));
}

static void
oslink(o, which, v)
	int o, which, v;
{
	if (zver <= 3)
		zsetb(oaddr(o) + 4L + (long)which, v);
	else
		zsetw(oaddr(o) + 6L + 2L * (long)which, (unsigned)v);
}

int
oparent(o)
	int o;
{
	return (olink(o, 0));
}

int
osibling(o)
	int o;
{
	return (olink(o, 1));
}

int
ochild(o)
	int o;
{
	return (olink(o, 2));
}

void
oremov(o)
	int o;
{
	int p, c, prev;

	if (o == 0)
		return;
	p = olink(o, 0);
	if (p == 0)
		return;
	c = olink(p, 2);
	if (c == o)
		oslink(p, 2, olink(o, 1));
	else {
		prev = 0;
		while (c != 0 && c != o) {
			prev = c;
			c = olink(c, 1);
		}
		if (c == o && prev != 0)
			oslink(prev, 1, olink(o, 1));
	}
	oslink(o, 0, 0);
	oslink(o, 1, 0);
}

void
oinsert(o, d)
	int o, d;
{
	if (o == 0 || d == 0)
		return;
	oremov(o);
	oslink(o, 1, olink(d, 2));
	oslink(d, 2, o);
	oslink(o, 0, d);
}

/* the property table header (object name) */
zaddr
oname(o)
	int o;
{
	if (zver <= 3)
		return ((zaddr)zgetw(oaddr(o) + 7L) + 1L);
	return ((zaddr)zgetw(oaddr(o) + 12L) + 1L);
}

/* first property header address */
static zaddr
ofirst(o)
	int o;
{
	zaddr p;

	if (zver <= 3)
		p = (zaddr)zgetw(oaddr(o) + 7L);
	else
		p = (zaddr)zgetw(oaddr(o) + 12L);
	return (p + 1L + 2L * (long)zgetb(p));
}

/* decode the property header at *P: returns its number, sets *LEN and
   moves *P to the data */
static int
ophdr(p, len)
	zaddr *p;
	int *len;
{
	int b, n;

	b = zgetb(*p);
	*p += 1L;
	if (b == 0) {
		*len = 0;
		return (0);
	}
	if (zver <= 3) {
		*len = (b >> 5) + 1;
		return (b & 31);
	}
	n = b & 63;
	if (b & 0x80) {
		*len = zgetb(*p) & 63;
		if (*len == 0)
			*len = 64;
		*p += 1L;
	} else
		*len = (b & 0x40) ? 2 : 1;
	return (n);
}

/* data address of property N of object O, 0 if it has none */
zaddr
opaddr(o, n)
	int o, n;
{
	zaddr p;
	int m, len;

	if (o == 0)
		return (0L);
	p = ofirst(o);
	for (;;) {
		m = ophdr(&p, &len);
		if (m == 0 || m < n)
			return (0L);
		if (m == n)
			return (p);
		p += (long)len;
	}
}

int
oplen(a)
	zaddr a;
{
	int b;

	if (a == 0L)
		return (0);
	b = zgetb(a - 1L);
	if (zver <= 3)
		return ((b >> 5) + 1);
	if (b & 0x80) {
		b &= 63;
		return (b == 0 ? 64 : b);
	}
	return ((b & 0x40) ? 2 : 1);
}

zword
ogetp(o, n)
	int o, n;
{
	zaddr p;
	int len;

	p = opaddr(o, n);
	if (p == 0L)		/* the default */
		return (zgetw(zobjt + 2L * (long)(n - 1)));
	len = oplen(p);
	if (len == 1)
		return ((zword)zgetb(p));
	return (zgetw(p));
}

int
onextp(o, n)
	int o, n;
{
	zaddr p;
	int len;

	if (o == 0)
		return (0);
	if (n == 0) {
		p = ofirst(o);
		return (ophdr(&p, &len));
	}
	p = opaddr(o, n);
	if (p == 0L)
		zfatal("get_next_prop on a missing property");
	p += (long)oplen(p);
	return (ophdr(&p, &len));
}

void
oputp(o, n, v)
	int o, n;
	unsigned v;
{
	zaddr p;

	p = opaddr(o, n);
	if (p == 0L)
		zfatal("put_prop on a missing property");
	if (oplen(p) == 1)
		zsetb(p, v & 0xFF);
	else
		zsetw(p, v);
}

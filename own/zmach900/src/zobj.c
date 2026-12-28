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
	/* The table starts with the default property values: 31 words up to
	 * version 3, 63 words after. Then come the objects, 9 or 14 bytes each,
	 * numbered from 1.
	 */
	if (o <= 0)
		zfatal("reference to object 0");
	if (zver <= 3)
		return (zobjt + 62L + 9L * (long)(o - 1));
	return (zobjt + 126L + 14L * (long)(o - 1));
}

/* Is attribute a of object o set? Attribute 0 is the highest bit of the
 * first byte. Object 0 means "nothing" and has no attributes.
 */
int
oattr(o, a)
	int o, a;
{
	if (o == 0)
		return (0);
	return ((zgetb(oaddr(o) + (long)(a >> 3)) >> (7 - (a & 7))) & 1);
}

/* Set or clear an attribute. */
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
	/* The links are bytes up to version 3 and words after, because later
	 * stories can have more than 255 objects.
	 */
	if (zver <= 3)
		return (zgetb(oaddr(o) + 4L + (long)which));
	return ((int)zgetw(oaddr(o) + 6L + 2L * (long)which));
}

/* Change a link. */
static void
oslink(o, which, v)
	int o, which, v;
{
	if (zver <= 3)
		zsetb(oaddr(o) + 4L + (long)which, v);
	else
		zsetw(oaddr(o) + 6L + 2L * (long)which, (unsigned)v);
}

/* The object that contains o. */
int
oparent(o)
	int o;
{
	return (olink(o, 0));
}

/* The next object with the same parent. */
int
osibling(o)
	int o;
{
	return (olink(o, 1));
}

/* The first object inside o. */
int
ochild(o)
	int o;
{
	return (olink(o, 2));
}

/* Take o out of the tree. The children of an object form a chain, so either
 * the parent's child link or the sibling link of the one before must be
 * moved past o. What o contains goes with it.
 */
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

/* Move o into d, as its first child. */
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
	/* The property table begins with a length byte; the name follows. */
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

	/* Skip the name. Its length byte counts words. */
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
	/* Versions 1 to 3: the size is in the top three bits, the number in the
	 * other five. Later the number has six bits. Bit 7 then says that a second
	 * byte holds the size, where 0 means 64. Without it, bit 6 chooses between
	 * 2 bytes and 1.
	 */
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
		/* The list is in descending order and ends with a 0, so it can stop
		 * early.
		 */
		if (m == 0 || m < n)
			return (0L);
		if (m == n)
			return (p);
		p += (long)len;
	}
}

/* The size of a property, given the address of its data. The byte before
 * the data is a size byte in every form of the header.
 */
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

/* The value of property n: one or two bytes, or the default from the head
 * of the object table if o does not have it.
 */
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

/* The number of the property after n, or of the first one if n is 0. 0 at
 * the end of the list.
 */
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

/* Store into a property. It must exist: a story cannot add one. */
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

/*
 * d9lib.c - [C900] the C library routines the FreeGEM Desktop takes
 * from Pacific C, for Coherent 0.7.3 cc.
 *
 * They go by d9_ names (d9desk.h): the AES in the same process has a
 * strcpy and strcmp of its own with GEM's meanings, and Coherent's libc
 * predates the ANSI set. Also here: the GEM/3 toolkit's x_mul_div and
 * the Pacific kit's ppd_userdef.
 *
 * Part of the GEM Desktop port to the Commodore 900. GPL-2.0, as FreeGEM.
 */

#include "ppddesk.h"

	BYTE *
d9_strcpy(d, s)
	BYTE		*d, *s;
{
	BYTE		*r;

	r = d;
	while ((*d++ = *s++) != 0)
	  ;
	return(r);
}

	BYTE *
d9_strcat(d, s)
	BYTE		*d, *s;
{
	d9_strcpy(d + d9_strlen(d), s);
	return(d);
}

	BYTE *
d9_strncpy(d, s, n)
	BYTE		*d, *s;
	WORD		n;
{
	BYTE		*r;

	r = d;
	while (n > 0 && *s)
	{
	  *d++ = *s++;
	  n--;
	}
	while (n-- > 0)
	  *d++ = 0;
	return(r);
}

	WORD
d9_strlen(s)
	BYTE		*s;
{
	WORD		n;

	for (n = 0; s[n]; n++)
	  ;
	return(n);
}

	WORD
d9_strcmp(a, b)
	BYTE		*a, *b;
{
	while (*a && *a == *b)
	{
	  a++;
	  b++;
	}
	return((*a & 0xFF) - (*b & 0xFF));
}

	BYTE *
d9_strchr(s, c)
	BYTE		*s;
	WORD		c;
{
	for (; *s; s++)
	  if (*s == (BYTE)c)
	    return(s);
	return(c == 0 ? s : (BYTE *)0);
}

	BYTE *
d9_strrchr(s, c)
	BYTE		*s;
	WORD		c;
{
	BYTE		*r;

	r = (BYTE *)0;
	for (; *s; s++)
	  if (*s == (BYTE)c)
	    r = s;
	return(c == 0 ? s : r);
}

	BYTE *
d9_strstr(s, t)
	BYTE		*s, *t;
{
	WORD		i;

	for (; *s; s++)
	{
	  for (i = 0; t[i] && s[i] == t[i]; i++)
	    ;
	  if (t[i] == 0)
	    return(s);
	}
	return(*t ? (BYTE *)0 : s);
}

	WORD
d9_strspn(s, set)
	BYTE		*s, *set;
{
	WORD		n;

	for (n = 0; s[n] && d9_strchr(set, s[n]); n++)
	  ;
	return(n);
}

	BYTE *
d9_memcpy(d, s, n)
	BYTE		*d, *s;
	WORD		n;
{
	BYTE		*r;

	r = d;
	while (n-- > 0)
	  *d++ = *s++;
	return(r);
}

	BYTE *
d9_memmove(d, s, n)
	BYTE		*d, *s;
	WORD		n;
{
	if (ptol(d) <= ptol(s))
	  return(d9_memcpy(d, s, n));
	while (n-- > 0)
	  d[n] = s[n];
	return(d);
}

	BYTE *
d9_memset(d, c, n)
	BYTE		*d;
	WORD		c, n;
{
	BYTE		*r;

	r = d;
	while (n-- > 0)
	  *d++ = c;
	return(r);
}

	WORD
d9_memcmp(a, b, n)
	BYTE		*a, *b;
	WORD		n;
{
	for (; n > 0; n--, a++, b++)
	  if (*a != *b)
	    return((*a & 0xFF) - (*b & 0xFF));
	return(0);
}

	WORD
d9_abs(n)
	WORD		n;
{
	return(n < 0 ? -n : n);
}

	WORD
d9_toupper(c)
	WORD		c;
{
	return((c >= 'a' && c <= 'z') ? c - 'a' + 'A' : c);
}

/* ------------------------------------------------------- sprintf */

/* %[-][0][width][l]{d,u,x,X,s,c} and %%: what the Desktop's formats use */
	WORD
d9_vsprintf(buf, fmt, ap)
	BYTE		*buf, *fmt;
	va_list		ap;
{
	BYTE		*o, *s, *start;
	BYTE		num[16];
	WORD		left, zero, width, islong, base, upper, neg, n, i;
	LONG		v;
	ULONG		u;

	o = buf;
	while (*fmt)
	{
	  if (*fmt != '%')
	  {
	    *o++ = *fmt++;
	    continue;
	  }
	  fmt++;
	  left = zero = islong = FALSE;
	  width = 0;
	  if (*fmt == '-')
	  {
	    left = TRUE;
	    fmt++;
	  }
	  if (*fmt == '0')
	  {
	    zero = TRUE;
	    fmt++;
	  }
	  while (*fmt >= '0' && *fmt <= '9')
	    width = width * 10 + *fmt++ - '0';
	  if (*fmt == 'l')
	  {
	    islong = TRUE;
	    fmt++;
	  }
	  s = num;
	  n = 0;
	  switch (*fmt)
	  {
	    case 'd':
	    case 'u':
	    case 'x':
	    case 'X':
	      if (islong)
		v = va_arg(ap, LONG);
	      else if (*fmt == 'd')
		v = va_arg(ap, WORD);
	      else
		v = (LONG)va_arg(ap, UWORD);
	      base = (*fmt == 'x' || *fmt == 'X') ? 16 : 10;
	      upper = (*fmt == 'X');
	      neg = (*fmt == 'd' && v < 0L);
	      u = neg ? -v : v;
	      /* digits backwards, unsigned for x and u */
	      do
	      {
		if (base == 16)
		{
		  i = (WORD)(u & 15L);
		  u = (u >> 4) & 0x0FFFFFFFL;
		}
		else if (u < 0L)	/* top bit set: halve first */
		{
		  i = (WORD)((((u >> 1) & 0x7FFFFFFFL) % 5L) * 2L + (u & 1L));
		  u = ((u >> 1) & 0x7FFFFFFFL) / 5L;
		}
		else
		{
		  i = (WORD)(u % 10L);
		  u /= 10L;
		}
		num[n++] = (i < 10) ? '0' + i : (upper ? 'A' : 'a') + i - 10;
	      } while (u != 0L && n < 12);
	      start = o;
	      if (neg)
	      {
		if (zero)
		  *o++ = '-';
		else
		  num[n++] = '-';
	      }
	      if (!left)
		for (i = (WORD)(o - start) + n; i < width; i++)
		  *o++ = zero ? '0' : ' ';
	      while (n > 0)
		*o++ = num[--n];
	      while (left && (WORD)(o - start) < width)
		*o++ = ' ';
	      break;
	    case 's':
	      s = va_arg(ap, BYTE *);
	      if (s == (BYTE *)0)
		s = num, num[0] = 0;
	      n = d9_strlen(s);
	      if (!left)
		for (i = n; i < width; i++)
		  *o++ = ' ';
	      for (i = 0; i < n; i++)
		*o++ = s[i];
	      if (left)
		for (i = n; i < width; i++)
		  *o++ = ' ';
	      break;
	    case 'c':
	      *o++ = va_arg(ap, WORD);
	      break;
	    case 0:
	      fmt--;
	      break;
	    default:
	      *o++ = *fmt;
	      break;
	  }
	  fmt++;
	}
	*o = 0;
	return((WORD)(o - buf));
}

/* K&R: the arguments after fmt follow it on the stack */
	WORD
d9_sprintf(buf, fmt)
	BYTE		*buf, *fmt;
{
	va_list		ap;

	va_start(ap, fmt);
	return(d9_vsprintf(buf, fmt, ap));
}

/* ------------------------------------------------- GEM/3 toolkit */

/* m1 * m2 / d1, rounded, without overflow */
	WORD
x_mul_div(m1, m2, d1)
	WORD		m1, m2, d1;
{
	LONG		p;

	if (d1 == 0)
	  return(0);
	p = (LONG)m1 * (LONG)m2 * 2L / (LONG)d1;
	return((WORD)((p + (p < 0L ? -1L : 1L)) / 2L));
}

/* make an object a user-drawn one. The AES calls ub_code with the
 * PARMBLK's address and reads code and parm from ob_spec, so ob_spec
 * points at the PPDUBLK's ub_code (ub_parm follows it). */
	VOID
ppd_userdef(tree, nobj, ub)
	LPTREE		tree;
	WORD		nobj;
	LPPBLK		ub;
{
	tree[nobj].ob_type = (tree[nobj].ob_type & 0xFF00) | G_USERDEF;
	tree[nobj].ob_spec = (LPVOID)&ub->ub_code;
}

/* the PC Desktop's take-overs of the keyboard, screen and DOS while it
 * runs the ROM's disk formatter (DESKOSIF.AS): nothing to take here */
VOID takekey() { }
VOID givekey() { }
VOID takevid() { }
VOID givevid() { }
VOID takedos() { }
VOID givedos() { }

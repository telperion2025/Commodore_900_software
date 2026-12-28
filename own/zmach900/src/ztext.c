/*
 * ztext.c - zm900 text: Z-string decoding, ZSCII output, encoding and
 * the dictionary / tokeniser.
 *
 * Copyright (c) 2026 Andrew Christison.  MIT licence (see ../LICENSE).
 */
#include "zm.h"

/* Text is packed as 5-bit codes, three to a word. Codes 6 to 31 pick a
 * letter from one of three alphabets: small letters, capitals, and digits
 * with punctuation. The first two places of the last one are never printed:
 * code 6 there starts a character given in full, and 7 is a new line.
 */
static	char	alf[3][27] = {
	"abcdefghijklmnopqrstuvwxyz",
	"ABCDEFGHIJKLMNOPQRSTUVWXYZ",
	" \n0123456789.,!?_#'\"/\\-:()"
};
static	char	alf1[27] = " 0123456789.,!?_#'\"/\\<-:()";	/* v1 A2 */

/* ASCII stand-ins for ZSCII 155..223 (the default extra characters) */
static	char	*xchar[] = {
	"a", "o", "u", "A", "O", "U", "ss", ">>", "<<", "e",
	"i", "y", "E", "I", "a", "e", "i", "o", "u", "y",
	"A", "E", "I", "O", "U", "Y", "a", "e", "i", "o",
	"u", "A", "E", "I", "O", "U", "a", "e", "i", "o",
	"u", "A", "E", "I", "O", "U", "a", "A", "o", "O",
	"a", "n", "o", "A", "N", "O", "ae", "AE", "c", "C",
	"th", "th", "Th", "Th", "L", "oe", "OE", "!", "?"
};

/* the character in alphabet A at position I (I is the Z-char - 6) */
static int
alpha(a, i)
	int a, i;
{
	/* Version 5 stories may bring their own alphabets. */
	if (zalpha != 0L)
		return (zgetb(zalpha + (long)(a * 26 + i)));
	if (a == 2 && zver == 1)
		return (alf1[i]);
	return (alf[a][i]);
}

/* output one ZSCII character */
void
tzchar(c)
	int c;
{
	if (c == 0)
		return;
	/* Output to memory takes the character as it is, without translation. */
	if (iom3 > 0) {
		io3put(c);
		return;
	}
	if (c == 13 || c == 10) {  /* new line is 13 in ZSCII */
		ioputc('\n');
		return;
	}
	if (c >= 32 && c <= 126) {
		ioputc(c);
		return;
	}
	if (c >= 155 && c <= 223)
		ioputs(xchar[c - 155]);
	else if (c == 9)
		ioputc(' ');
}

/* a Unicode character as ZSCII: printable ASCII only, else '?' */
int
tunic(u)
	int u;
{
	if (u >= 32 && u <= 126)
		return (u);
	return ('?');
}

/* print the Z-string at A; returns the address after it */
zaddr
tdecod(a)
	zaddr a;
{
	static int depth;
	zword w;
	int c[3], i, k, al, lock, abbr, esc, hi;

	/* - al: alphabet for the next character
	 * - lock: alphabet to return to after it (versions 1 and 2 can lock one)
	 * - abbr: 1 to 3 when the next code completes an abbreviation number
	 * - esc: 1 or 2 while the two halves of a full character code come in
	 * - hi: the first half
	 */
	al = 0;
	lock = 0;
	abbr = 0;
	esc = 0;
	hi = 0;
	depth++;
	do {
		w = zgetw(a);
		a += 2L;
		c[0] = (w >> 10) & 31;
		c[1] = (w >> 5) & 31;
		c[2] = w & 31;
		for (i = 0; i < 3; i++) {
			k = c[i];
			/* Print an abbreviation. The table has 32 for each code 1 to 3, as word
			 * addresses, hence the 2. They may not be nested; the depth check stops
			 * a damaged story from running away.
			 */
			if (abbr) {
				if (depth < 3)
					tdecod((zaddr)zgetw(zabbr + 2L *
					    (long)(32 * (abbr - 1) + k)) * 2L);
				abbr = 0;
				al = lock;
				continue;
			}
			if (esc == 1) {
				hi = k;
				esc = 2;
				continue;
			}
			if (esc == 2) {
				tzchar((hi << 5) | k);
				esc = 0;
				al = lock;
				continue;
			}
			if (k == 0) {  /* code 0 is always a space */
				tzchar(' ');
				al = lock;
				continue;
			}
			if (k < 4 && (zver >= 3 || (zver == 2 && k == 1))) {
				abbr = k;
				continue;
			}
			if (k == 1 && zver == 1) {
				tzchar(13);
				al = lock;
				continue;
			}
			/* Shift codes. From version 3 on they hold for one character only.
			 * Before that, 2 and 3 hold for one and 4 and 5 lock.
			 */
			if (k < 6) {
				if (zver >= 3) {
					al = (k == 4) ? 1 : 2;
				} else if (k == 2 || k == 3) {
					al = (lock + k - 1) % 3;
				} else {
					lock = (lock + k - 3) % 3;
					al = lock;
				}
				continue;
			}
			if (al == 2 && k == 6) {
				esc = 1;
				continue;
			}
			if (al == 2 && k == 7 && zver >= 2) {
				tzchar(13);
				al = lock;
				continue;
			}
			tzchar(alpha(al, k - 6));
			al = lock;
		}
	} while (!(w & 0x8000));  /* top bit: the last word */
	depth--;
	return (a);
}

/* Small letter for a capital. */
int
tlcase(c)
	int c;
{
	if (c >= 'A' && c <= 'Z')
		return (c + ('a' - 'A'));
	return (c);
}

/* encode LEN characters of text at A into the dictionary form W[] */
static void
tenc(a, len, w)
	zaddr a;
	int len;
	zword *w;
{
	int zc[12], n, max, i, j, k, c, found;

	/* Dictionary words are cut to 6 or 9 codes, or filled up with code 5, so
	 * that all entries have the same size and can be compared as numbers.
	 */
	max = (zver <= 3) ? 6 : 9;
	n = 0;
	for (i = 0; i < len && n < max; i++) {
		c = tlcase(zgetb(a + (long)i));
		found = -1;
		/* Look in the three alphabets. The third one starts at 1, because its
		 * first place is not a character.
		 */
		for (j = 0; j < 3 && found < 0; j++)
			for (k = (j == 2) ? 1 : 0; k < 26; k++)
				if (alpha(j, k) == c) {
					found = j * 26 + k;
					break;
				}
		if (found >= 0 && found < 26)
			zc[n++] = found + 6;
		else if (found >= 26) {
			/* A shift code first, whose number depends on the version. */
			if (found < 52)
				zc[n++] = (zver <= 2) ? 2 : 4;
			else
				zc[n++] = (zver <= 2) ? 3 : 5;
			zc[n++] = found % 26 + 6;
		} else {
			zc[n++] = (zver <= 2) ? 3 : 5;
			/* Not in any alphabet: the escape, then the code in two halves. This can
			 * go past max, and zc has room for that.
			 */
			zc[n++] = 6;
			zc[n++] = (c >> 5) & 31;
			zc[n++] = c & 31;
		}
	}
	while (n < max)
		zc[n++] = 5;
	for (i = 0; i < max / 3; i++)
		w[i] = (zword)((zc[3 * i] << 10) | (zc[3 * i + 1] << 5) |
		    zc[3 * i + 2]);
	w[max / 3 - 1] |= 0x8000;  /* marks the last word */
}

/* encode_text */
void
tencode(a, len, dst)
	zaddr a;
	int len;
	zaddr dst;
{
	zword w[3];
	int i;

	/* The encode_text instruction: the result goes to dst in the story's
	 * memory.
	 */
	tenc(a, len, w);
	for (i = 0; i < ((zver <= 3) ? 2 : 3); i++)
		zsetw(dst + 2L * (long)i, (unsigned)w[i]);
}

/* look a word up in dictionary D; 0 if absent */
static zaddr
tlook(d, a, len)
	zaddr d, a;
	int len;
{
	zword w[3];
	int nw, elen, i, c;
	long n, lo, hi, mid;
	zaddr e, base;

	tenc(a, len, w);
	nw = (zver <= 3) ? 2 : 3;
	/* Dictionary: count and list of separators, entry length, number of
	 * entries, then the entries. A negative number of entries says that they
	 * are not sorted and must be searched one by one.
	 */
	d += 1L + (long)zgetb(d);
	elen = zgetb(d);
	n = SX(zgetw(d + 1L));
	base = d + 3L;
	if (n < 0L) {			/* unsorted */
		n = -n;
		for (lo = 0L; lo < n; lo++) {
			e = base + lo * (long)elen;
			for (i = 0; i < nw; i++)
				if (zgetw(e + 2L * (long)i) != w[i])
					break;
			if (i == nw)
				return (e);
		}
		return (0L);
	}
	lo = 0L;
	hi = n - 1L;
	while (lo <= hi) {  /* binary search */
		mid = (lo + hi) / 2L;
		e = base + mid * (long)elen;
		c = 0;
		for (i = 0; i < nw && c == 0; i++) {
			if (zgetw(e + 2L * (long)i) < w[i])
				c = -1;
			else if (zgetw(e + 2L * (long)i) > w[i])
				c = 1;
		}
		if (c == 0)
			return (e);
		if (c < 0)
			lo = mid + 1L;
		else
			hi = mid - 1L;
	}
	return (0L);
}

/* Is c one of the dictionary's separators? Those, such as a comma, end a
 * word and are words themselves.
 */
static int
tissep(d, c)
	zaddr d;
	int c;
{
	int n, i;

	n = zgetb(d);
	for (i = 1; i <= n; i++)
		if (zgetb(d + (long)i) == c)
			return (1);
	return (0);
}

/* tokenise the text buffer T into the parse buffer P */
void
ttoken(t, p, d, flag)
	zaddr t, p, d;
	int flag;
{
	int start, end, i, c, max, nw, ws;
	zaddr e, slot;

	/* The text begins after the length bytes. Up to version 4 a zero ends it,
	 * later its length is in byte 1.
	 */
	if (d == 0L)
		d = zdict;
	if (zver <= 4) {
		start = 1;
		end = start;
		while (zgetb(t + (long)end) != 0)
			end++;
	} else {
		start = 2;
		end = start + zgetb(t + 1L);
	}
	max = zgetb(p);
	nw = 0;
	i = start;
	/* Each word found gets four bytes in the parse buffer: the address of its
	 * dictionary entry (0 if unknown), its length, and where it starts in the
	 * text buffer. With flag set, unknown words leave their entry as it was,
	 * so that a second dictionary can add to the work of the first.
	 */
	while (i < end && nw < max) {
		c = zgetb(t + (long)i);
		if (c == ' ') {
			i++;
			continue;
		}
		ws = i;
		if (tissep(d, c))
			i++;
		else
			while (i < end) {
				c = zgetb(t + (long)i);
				if (c == ' ' || tissep(d, c))
					break;
				i++;
			}
		e = tlook(d, t + (long)ws, i - ws);
		slot = p + 2L + 4L * (long)nw;
		if (!(flag && e == 0L)) {
			zsetw(slot, (unsigned)e);
			zsetb(slot + 2L, i - ws);
			zsetb(slot + 3L, ws);
		}
		nw++;
	}
	zsetb(p + 1L, nw);
}

/* print a whole Z-string given as a byte address (for the status line) */
void
tprint(a)
	zaddr a;
{
	tdecod(a);
}

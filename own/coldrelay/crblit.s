/	crblit.s - Cold Relay's inner loops in Z8001 segmented assembly for
/	Coherent 0.7.3 as. Calling convention as cc emits it: word and long
/	arguments on the stack above the 4-byte return address; r0-r5 are
/	free, r6/r7 are saved here. The C reference versions of all three
/	are in crrend.c and crplat.c under HOST.
/
/	The shade buffer scr_ is column-major: column x starts at x * 80.

	.shri

/	dline(s, o): one logical row of the view to four output rows.
/	  s: scr_ + row (logical pixel (x, row) is at s + x * 80)
/	  o: four output rows at pitch 128 (64 bytes each, word aligned)
/	Each pixel pair (a, b) makes k = a * 256 + b, and comb_[r][k] (four
/	4113-byte tables, crplat.c) is the dithered output byte for row r.
/	Two pairs per pass, one word store per output row.
	.globl	dline_
dline_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ldl	rr2, rr14(8)
	ldl	rr4, rr14(12)
	ld	r6, $32
L1:
	ldb	rh1, (rr2)
	ldb	rl1, rr2(80)
	ldb	rh7, rr2(160)
	ldb	rl7, rr2(240)
	add	r3, $320
	ldb	rh0, comb_(r1)
	ldb	rl0, comb_(r7)
	ld	(rr4), r0
	ldb	rh0, comb_+4113(r1)
	ldb	rl0, comb_+4113(r7)
	ld	rr4(128), r0
	ldb	rh0, comb_+8226(r1)
	ldb	rl0, comb_+8226(r7)
	ld	rr4(256), r0
	ldb	rh0, comb_+12339(r1)
	ldb	rl0, comb_+12339(r7)
	ld	rr4(384), r0
	inc	r5, $2
	dec	r6, $1
	jr	ne, L1
	ldm	r6, (rr14), $2
	inc	r15, $4
	ret	un

/	vfill(x, y0, y1, v): pixels y0..y1 of column x get shade v.
/	Word stores, with a leading and a trailing byte when needed.
	.globl	vfill_
vfill_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ld	r0, rr14(12)
	ld	r1, rr14(10)
	sub	r0, r1
	inc	r0, $1
	jr	le, V9
	ld	r6, rr14(8)
	sla	r6, $4
	ld	r7, r6
	sla	r6, $2
	add	r6, r7
	add	r6, r1
	ldl	rr2, scr_
	add	r3, r6
	ld	r1, rr14(14)
	ldb	rh1, rl1
	bit	r3, $0
	jr	eq, V2
	ldb	(rr2), rl1
	inc	r3, $1
	dec	r0, $1
	jr	eq, V9
V2:
	ld	r6, r0
	sra	r6, $1
	jr	eq, V3
V1:
	ld	(rr2), r1
	inc	r3, $2
	dec	r6, $1
	jr	ne, V1
V3:
	bit	r0, $0
	jr	eq, V9
	ldb	(rr2), rl1
V9:
	ldm	r6, (rr14), $2
	inc	r15, $4
	ret	un

/	tfill(x, y0, y1, t): pixels y0..y1 of column x get t[y], t a
/	word-aligned per-row shade table (long pointer). Column and table
/	have the same byte parity at y0, so the middle copies by words.
	.globl	tfill_
tfill_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ld	r0, rr14(12)
	ld	r1, rr14(10)
	sub	r0, r1
	inc	r0, $1
	jr	le, T9
	ldl	rr4, rr14(14)
	add	r5, r1
	ld	r6, rr14(8)
	sla	r6, $4
	ld	r7, r6
	sla	r6, $2
	add	r6, r7
	add	r6, r1
	ldl	rr2, scr_
	add	r3, r6
	bit	r3, $0
	jr	eq, T2
	ldb	rl1, (rr4)
	inc	r5, $1
	ldb	(rr2), rl1
	inc	r3, $1
	dec	r0, $1
	jr	eq, T9
T2:
	ld	r6, r0
	sra	r6, $1
	jr	eq, T3
T1:
	ld	r1, (rr4)
	inc	r5, $2
	ld	(rr2), r1
	inc	r3, $2
	dec	r6, $1
	jr	ne, T1
T3:
	bit	r0, $0
	jr	eq, T9
	ldb	rl1, (rr4)
	ldb	(rr2), rl1
T9:
	ldm	r6, (rr14), $2
	inc	r15, $4
	ret	un

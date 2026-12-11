/	crblit.s - Cold Relay's dither inner loop, Z8001 segmented, for
/	Coherent 0.7.3 as. Called from crplat.c as dline(s, o):
/	  s: one row of the shade buffer (128 bytes, word aligned)
/	  o: four output rows at pitch 128 (64 bytes each, word aligned)
/	Every pixel pair (a, b) of s is read as one word k = a * 256 + b,
/	and comb_[r][k] (four 4113-byte tables, crplat.c) is the dithered
/	output byte for row r. Two pairs per pass, one word store per row.
/	Calling convention as cc emits it: arguments on the stack above the
/	4-byte return address, r6/r7 are the callee's to save.

	.shri
	.globl	dline_
dline_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ldl	rr2, rr14(8)
	ldl	rr4, rr14(12)
	ld	r6, $32
L1:
	ld	r1, (rr2)
	ld	r7, rr2(2)
	inc	r3, $4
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

/	vfill(x, y0, y1, v): rows y0..y1 of column x of the shade
/	buffer (scr_, 128 bytes a row) get shade v. Arguments are words
/	at 4, 6, 8, 10 above the stack pointer. Only r0-r3 are used.
	.globl	vfill_
vfill_:
	ld	r0, rr14(8)
	ld	r1, rr14(6)
	sub	r0, r1
	inc	r0, $1
	jr	le, V9
	sla	r1, $7
	ld	r2, rr14(4)
	add	r1, r2
	ldl	rr2, scr_
	add	r3, r1
	ld	r1, rr14(10)
V1:
	ldb	(rr2), rl1
	add	r3, $128
	dec	r0, $1
	jr	ne, V1
V9:
	ret	un

/	tfill(x, y0, y1, t): rows y0..y1 of column x get t[y], t a
/	pointer (long, at 10) to a per-row shade table.
	.globl	tfill_
tfill_:
	ld	r0, rr14(8)
	ld	r1, rr14(6)
	sub	r0, r1
	inc	r0, $1
	jr	le, T9
	ldl	rr4, rr14(10)
	add	r5, r1
	sla	r1, $7
	ld	r2, rr14(4)
	add	r1, r2
	ldl	rr2, scr_
	add	r3, r1
T1:
	ldb	rl1, (rr4)
	inc	r5, $1
	ldb	(rr2), rl1
	add	r3, $128
	dec	r0, $1
	jr	ne, T1
T9:
	ret	un

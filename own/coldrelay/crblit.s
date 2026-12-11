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

/	crwp.s: Cold Relay, the tool in hand from its run cache (Z8000,
/	Coherent as). Kept apart from crblit.s, whose symbol count is at
/	the assembler's limit.

	.shri

/	wpdraw(): the tool's run cache (crthing.c, the C reference) into
/	scr_: wcn_ columns from column wcx0_, row wcy0_. Per column a run
/	count, per run the rows skipped and the length, then the shades,
/	copied by LDIRB (which leaves both pointers past the run).
/	  rr2 the cache, rr4 p, rr8 the column top, r6 columns left
	.globl	wpdraw_
wpdraw_:
	dec	r15, $8
	ldm	(rr14), r6, $4
	ld	r6, wcn_
	test	r6
	jr	eq, WD9
	ld	r1, wcx0_
	sla	r1, $4
	ld	r0, r1
	sla	r1, $2
	add	r1, r0
	ldl	rr8, scr_
	add	r9, r1
	add	r9, wcy0_
	ldl	rr2, $wcbuf_
	clr	r0
	clr	r1
WD1:
	ldl	rr4, rr8
	ldb	rl0, (rr2)
	inc	r3, $1
	test	r0
	jr	eq, WD3
WD2:
	ldb	rl1, (rr2)
	inc	r3, $1
	add	r5, r1
	ldb	rl1, (rr2)
	inc	r3, $1
	ldirb	(rr4), (rr2), r1
	dec	r0, $1
	jr	ne, WD2
WD3:
	add	r9, $80
	dec	r6, $1
	jr	ne, WD1
WD9:
	ldm	r6, (rr14), $4
	inc	r15, $8
	ret	un

/	thxz(th): thing th in view space (crthing.c, the C reference):
/	returns z = (dx * cos + dy * sin) >> 14, thtx_ = (dx * sin - dy *
/	cos) >> 14; dx, dy from the eye, cos/sin the low words of vcs_ and
/	vsn_ (Q14).
	.globl	thxz_
thxz_:
	ld	r1, rr14(4)
	add	r1, r1
	ld	r2, thx_(r1)
	sub	r2, px_
	ld	r3, thy_(r1)
	sub	r3, py_
	ld	r1, r2
	mult	rr0, vcs_+2
	ld	r5, r3
	mult	rr4, vsn_+2
	addl	rr0, rr4
	sral	rr0, $14
	ld	r5, r2
	mult	rr4, vsn_+2
	mult	rr2, vcs_+2
	subl	rr4, rr2
	sral	rr4, $14
	ldl	thtx_, rr4
	ret	un

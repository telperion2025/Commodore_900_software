/ blit.s - blitview(): copy the view's rows from fb to the screen.
/
/ fb rows are FBP bytes, the view at byte FBX of each; scrp_ (plat.c)
/ points at the view's first byte on screen (segment 0x3A, the bitmap
/ Coherent maps into every process).  One LDIR a row.  ('/' starts a
/ comment in as, so no division in operands.)

/ view size: keep in step with ray.h (art/setview.py rewrites both)
VWB	= 24
VH	= 120
SCR_X	= 52
VWBW	= 12
FBX	= 52
FBP	= 128
CARDOFF	= 5172
CARDH	= 200
CARDWW	= 64
CARDSK	= 0

	.shri
	.globl	blitview_
blitview_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ldl	rr2, $fb_
	add	r3, $FBX
	ldl	rr4, scrp_
	ld	r6, $VH
	ld	r7, $FBP-VWB
	ld	r0, $128-VWB
row:
	ld	r1, $VWBW
	ldir	(rr4), (rr2), r1
	add	r3, r7
	add	r5, r0
	dec	r6, $1
	jr	ne, row
	ldm	r6, (rr14), $2
	inc	r15, $4
	ret	un

/ blitfull(): the story card, CARDH rows of fb from its first byte
/ (cards may run wider and taller than the view: CARDOFF backs up to
/ the card's first row and column on screen, CARDSK skips the screen
/ bytes right of a card narrower than the screen)
	.globl	blitfull_
blitfull_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ldl	rr2, $fb_
	ldl	rr4, scrp_
	sub	r5, $CARDOFF
	ld	r6, $CARDH
	ld	r7, $CARDSK
crow:
	ld	r1, $CARDWW
	ldir	(rr4), (rr2), r1
	add	r5, r7
	dec	r6, $1
	jr	ne, crow
	ldm	r6, (rr14), $2
	inc	r15, $4
	ret	un

/ wpnops(n, off, nm, b): the weapon from wpninit()'s byte list:
/ fb[off] = fb[off] & nm | b, n times
	.globl	wpnops_
wpnops_:
	dec	r15, $6
	ldm	(rr14), r6, $3
	ldl	rr4, rr14
	inc	r5, $10
	ld	r1, (rr4)
	inc	r5, $2
	ldl	rr2, (rr4)
	inc	r5, $4
	ldl	rr6, (rr4)
	inc	r5, $4
	ldl	rr4, (rr4)
	test	r1
	jr	eq, wdone
wop:
	ld	r8, (rr2)
	inc	r3, $2
	ldb	rl0, fb_(r8)
	andb	rl0, (rr6)
	inc	r7, $1
	orb	rl0, (rr4)
	inc	r5, $1
	ldb	fb_(r8), rl0
	dec	r1, $1
	jr	ne, wop
wdone:
	ldm	r6, (rr14), $3
	inc	r15, $6
	ret	un

/ muls(a, b): long a * b, signed 16x16 -> 32 (cc uses multl)
	.globl	muls_
muls_:
	ldl	rr4, rr14
	inc	r5, $4
	ld	r1, (rr4)
	inc	r5, $2
	ld	r3, (rr4)
	mult	rr0, r3
	ret	un

/ divs(n, d): int n / d for long n, signed; the quotient must fit an
/ int (cc uses divl)
	.globl	divs_
divs_:
	ldl	rr4, rr14
	inc	r5, $4
	ldl	rr0, (rr4)
	inc	r5, $4
	ld	r3, (rr4)
	div	rr0, r3
	ret	un

/ wpnset(n, off, b): the weapon's opaque bytes: fb[off] = b, n times
	.globl	wpnset_
wpnset_:
	dec	r15, $2
	ld	(rr14), r8
	ldl	rr4, rr14
	inc	r5, $6
	ld	r1, (rr4)
	inc	r5, $2
	ldl	rr2, (rr4)
	inc	r5, $4
	ldl	rr4, (rr4)
	test	r1
	jr	eq, sdone
sop:
	ld	r8, (rr2)
	inc	r3, $2
	ldb	rl0, (rr4)
	inc	r5, $1
	ldb	fb_(r8), rl0
	dec	r1, $1
	jr	ne, sop
sdone:
	ld	r8, (rr14)
	inc	r15, $2
	ret	un

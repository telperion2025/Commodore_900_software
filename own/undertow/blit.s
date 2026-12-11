/ blit.s - blitview(): copy the view's rows from fb to the screen.
/
/ fb holds whole 128-byte rows; scrp_ (plat.c) points at the view's
/ first byte on screen (segment 0x3A, the bitmap Coherent maps into
/ every process).  One LDIR a row.  ('/' starts a comment in as,
/ so no division in operands.)

/ view size: keep in step with ray.h (art/setview.py rewrites both)
VWB	= 32
VH	= 160
SCR_X	= 48
VWBW	= 16
FBW	= 10240

	.shri
	.globl	blitview_
blitview_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ldl	rr2, $fb_
	add	r3, $SCR_X
	ldl	rr4, scrp_
	ld	r6, $VH
	ld	r7, $128-VWB
row:
	ld	r1, $VWBW
	ldir	(rr4), (rr2), r1
	add	r3, r7
	add	r5, r7
	dec	r6, $1
	jr	ne, row
	ldm	r6, (rr14), $2
	inc	r15, $4
	ret	un

/ blitfull(): whole rows (the story cards run wider than the view)
	.globl	blitfull_
blitfull_:
	ldl	rr2, $fb_
	ldl	rr4, scrp_
	sub	r5, $SCR_X
	ld	r1, $FBW
	ldir	(rr4), (rr2), r1
	ret	un

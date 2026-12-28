/ gfx.s - Farhaul: drawing on the C900 hi-res bitmap.
/
/ The bitmap (1024x800, 1 bit a pixel, 128 bytes a row, bit 7 = left)
/ is mapped by the Coherent kernel as segments 0x3A (rows 0-511) and
/ 0x3B (rows 512-799) without the system-only attribute, so a normal
/ program writes it directly: no /dev/mem copy.
/
/ Register convention for every Farhaul asm routine: arguments in
/ r0-r7, which the routine may clobber; r8-r13 are preserved.

	.shri
	.globl	font_

/ ------------------------------------------------------------------
/ rowaddr: r0 = y (0..799), r1 = x  ->  rr2 = address of the byte.
/ clobbers r4.
	.globl	rowaddr
/ Offset = y * 128 (from the table) + x / 8.
rowaddr:
	ld	r3, r0
	add	r3, r3
	ld	r3, rowtab(r3)
	ld	r4, r1
	sra	r4, $3
	add	r3, r4
	/ Rows 0-511 fill the 64 KB of segment 0x3A exactly; the rest is in 0x3B.
	/ Neither ld nor ret changes the flags, so the compare can be made here.
	ld	r2, $0x3A00
	cp	r0, $512
	ret	ult
	ld	r2, $0x3B00
	ret

/ ginit: build the row table; draw mode
	.globl	ginit
ginit:
	clr	r5
	clr	r1
	ld	r2, $800
/ The offset starts again from 0 at row 512, hence the mask.
gi1:
	ld	r3, r1
	and	r3, $511
	sll	r3, $7
	ld	rowtab(r5), r3
	inc	r5, $2
	inc	r1, $1
	djnz	r2, gi1
	clr	r0
	jr	gmode

/ ------------------------------------------------------------------
/ gcls: clear the whole screen.
	.globl	gcls
gcls:
	ldl	rr2, $0x3A000000
	ld	r1, $32768
	calr	zfill
	ldl	rr2, $0x3B000000
	ld	r1, $18432
/ zfill: clear r1 words from rr2 (r1 >= 2, no segment crossing)
/ Clear the first word by hand. ldir then copies each word to the next, so
/ the zero runs through the whole block.
zfill:
	clr	(rr2)
	ldl	rr4, rr2
	inc	r3, $2
	dec	r1, $1
	ldir	(rr2), (rr4), r1
	ret

/ gclrows: r0 = first row, r1 = number of rows (all within one
/ segment half: 0-511 or 512-799).
	.globl	gclrows
/ 64 words to a row, hence the shift by 6.
gclrows:
	push	(rr14), r1
	clr	r1
	calr	rowaddr
	pop	r1, (rr14)
	sll	r1, $6
	jr	zfill

/ gfill: r0 = y, r1 = byte column, r2 = width in bytes, r3 = height,
/ rl4 = pattern byte.  Fills a byte-aligned box.
	.globl	gfill
/ r5 = width, r6 = rows left and rh7 = pattern, out of rowaddr's way.
gfill:
	ld	r5, r2
	ld	r6, r3
	ldb	rh7, rl4
	sll	r1, $3
	calr	rowaddr
/ One row; r1 keeps where it starts.
gf1:
	ld	r1, r3
	ld	r4, r5
gf2:
	ldb	(rr2), rh7
	inc	r3, $1
	djnz	r4, gf2
	ld	r3, r1
	add	r3, $128
	djnz	r6, gf1
	ret

/ ------------------------------------------------------------------
/ gtext: r0 = y (a multiple of 16), r1 = byte column (0..127),
/ rr4 = string (0-terminated).  Opaque; txtinv_ = 0xFF draws inverse.
	.globl	gtext
gtext:
	pushl	(rr14), rr4
	sll	r1, $3
	calr	rowaddr
	popl	rr4, (rr14)
/ One character after another, 8 pixels apart.
gt1:
	ldb	rl0, (rr4)
	testb	rl0
	ret	z
	inc	r5, $1
	calr	gchar
	inc	r3, $1
	jr	gt1

/ gchar: rl0 = character, rr2 = screen address (left byte of the top
/ row).  rr2 is preserved; clobbers r0, r1, r6, r7.
	.globl	gchar
gchar:
	ldb	rh0, $0
	sub	r0, $32
	cp	r0, $94
	jr	ule, gc1
	ld	r0, $31
/ The font has 16 bytes for each character, starting with the space (32).
/ Anything outside 32-126 is shown as a question mark.
gc1:
	ld	r6, r0
	sll	r6, $4
	ld	r7, $16
	push	(rr14), r3
/ The pixel rows are 128 bytes apart. txtinv_ turns the bits over.
gc2:
	ldb	rl1, font_(r6)
	xorb	rl1, txtinv_
	ldb	(rr2), rl1
	inc	r6, $1
	add	r3, $128
	djnz	r7, gc2
	pop	r3, (rr14)
	ret

/ gnum: r0 = y, r1 = byte column, r2 = unsigned value, r3 = field
/ width (right-aligned, padded with spaces; 1..6).
	.globl	gnum
gnum:
	push	(rr14), r0
	push	(rr14), r1
	ld	r6, r3
	ldl	rr4, $numbuf+6
	clrb	numbuf+6
	ld	r7, r2
/ Digits from the right, by dividing by 10. rr0 is the dividend; div leaves
/ the quotient in r1 and the remainder in r0.
gn1:
	dec	r5, $1
	ld	r1, r7
	clr	r0
	div	rr0, $10
	ld	r7, r1
	addb	rl0, $48
	ldb	(rr4), rl0
	dec	r6, $1
	test	r7
	jr	nz, gn1
/ Spaces up to the field width.
gn2:
	test	r6
	jr	le, gn3
	dec	r5, $1
	ldb	(rr4), $32
	dec	r6, $1
	jr	gn2
gn3:
	pop	r1, (rr14)
	pop	r0, (rr14)
	jr	gtext

/ ------------------------------------------------------------------
/ gline: XOR a line from (r0,r1) to (r2,r3).  Coordinates are signed
/ and must stay within +-16000; the line is clipped to the window
/ [clx0_,clx1_] x [cly0_,cly1_], which must lie inside one segment half.
	.globl	gline
/ The name says XOR from an early version. The pixels are now set or
/ cleared, depending on gmode.
gline:
/ both ends inside the window (the usual case): straight to drawing
	ld	r4, r0
	sub	r4, clx0_
	cp	r4, clw
	jr	ugt, gls
	ld	r4, r2
	sub	r4, clx0_
	cp	r4, clw
	jr	ugt, gls
	ld	r4, r1
	sub	r4, cly0_
	cp	r4, clh
	jr	ugt, gls
	ld	r4, r3
	sub	r4, cly0_
	cp	r4, clh
	jr	ugt, gls
	push	(rr14), r8
	push	(rr14), r9
	push	(rr14), r10
	jp	glacc
/ At least one end is outside: Cohen-Sutherland clipping. r8 and r9 are the
/ outcodes of the two ends.
gls:
	push	(rr14), r8
	push	(rr14), r9
	push	(rr14), r10
	calr	outc
	ld	r8, r5
	ex	r0, r2
	ex	r1, r3
	calr	outc
	ld	r9, r5
/ Both codes 0: the line is inside. A bit common to both: it lies
/ completely beyond one edge, so there is nothing to draw.
gl1:
	ld	r10, r8
	or	r10, r9
	jr	z, glacc
	ld	r10, r8
	and	r10, r9
	jp	nz, glout
	test	r9
	jr	nz, gl2
	ex	r0, r2
	ex	r1, r3
	ex	r8, r9
gl2:
/ (r2,r3) is outside with code r9; move it onto the window edge
	bit	r9, $0
	jr	z, gl3
	ld	r4, clx0_
	jr	glvx
gl3:
	bit	r9, $1
	jr	z, gl4
	ld	r4, clx1_
glvx:
/ x edge r4: y = y1 + (y0-y1)*(r4-x1)/(x0-x1)
	ld	r7, r1
	sub	r7, r3
	ld	r5, r4
	sub	r5, r2
	mult	rr6, r5
	ld	r5, r0
	sub	r5, r2
	div	rr6, r5
	add	r3, r7
	ld	r2, r4
	jr	gl6
gl4:
	bit	r9, $2
	jr	z, gl5
	ld	r4, cly0_
	jr	glvy
gl5:
	ld	r4, cly1_
glvy:
/ y edge r4: x = x1 + (x0-x1)*(r4-y1)/(y0-y1)
	ld	r7, r0
	sub	r7, r2
	ld	r5, r4
	sub	r5, r3
	mult	rr6, r5
	ld	r5, r1
	sub	r5, r3
	div	rr6, r5
	add	r2, r7
	ld	r3, r4
gl6:
	calr	outc
	ld	r9, r5
	jr	gl1

/ outc: outcode of (r2,r3) in r5 (1 left, 2 right, 4 top, 8 bottom)
outc:
	clr	r5
	cp	r2, clx0_
	jr	ge, oc1
	set	r5, $0
oc1:
	cp	r2, clx1_
	jr	le, oc2
	set	r5, $1
oc2:
	cp	r3, cly0_
	jr	ge, oc3
	set	r5, $2
oc3:
	cp	r3, cly1_
	ret	le
	set	r5, $3
	ret

glacc:
/ both ends inside: rasterise from (r0,r1) to (r2,r3)
	ld	r4, r2
	sub	r4, r0
	ld	r5, r3
	sub	r5, r1
	ld	r6, r4
	test	r6
	jr	pl, gla1
	neg	r6
gla1:
	ld	r7, r5
	test	r7
	jr	pl, gla2
	neg	r7
gla2:
	cp	r6, r7
	jp	lt, glym
/ x-major: go left to right
	test	r4
	jr	pl, glx1
	ex	r0, r2
	ex	r1, r3
	neg	r4
	neg	r5
/ Bresenham along x. The error in r4 starts at -dx, grows by 2|dy| for each
/ pixel and drops by 2dx when the line steps to the next row.
glx1:
/ (r0,r1) the left end, r4 = dx >= 0, r5 = dy, r7 = |dy|
	ld	r8, $128
	test	r5
	jr	pl, glx2
	ld	r8, $-128
/ r8 is the distance to the next row: 128 bytes down or up.
glx2:
	ld	r6, r4
	add	r6, r6
	ld	r5, r7
	add	r5, r5
	ld	r7, r4
	inc	r7, $1
	neg	r4
	ld	r9, r5
	sll	r9, $3
	ld	r3, r1
	add	r3, r3
	ld	r3, rowtab(r3)
	ld	r10, r0
	sra	r10, $3
	add	r3, r10
	ld	r2, $0x3A00
	cp	r1, $512
	jr	ult, glx3
	ld	r2, $0x3B00
/ rh0 is the bit of the current pixel, moving right with the line. Bits of
/ the same byte are collected in rl0 and written together. A line starting
/ on a byte boundary may begin with whole bytes.
glx3:
	ld	r10, r0
	and	r10, $7
	ldb	rh0, bitmask(r10)
	clrb	rl0
	cpb	rh0, $0x80
	jr	z, xf
/ rr2 address, rh0 bit, rl0 accumulated bits, r4 error, r5 2ady,
/ r6 2dx, r7 count, r8 row step, r9 16 ady
xl:
	orb	rl0, rh0
	add	r4, r5
	jr	gt, xy
xx:
	rrb	rh0, $1
	jr	c, xb
	djnz	r7, xl
	jr	xdone
/ The line changes row: write what is collected, then go on in the next.
xy:
	sub	r4, r6
	ldb	rl1, (rr2)
	orb	rl1, rl0
/ Drawing or clearing: gmode writes one of two instructions here and at the
/ other p.. labels. The bits were set just before by orb; xorb then clears
/ them, while the other instruction leaves them set.
px1:
	xorb	rl1, rl0
	ldb	(rr2), rl1
	clrb	rl0
	add	r3, r8
	jr	xx
/ rrb brought the bit round to the left again: the byte is complete.
xb:
	ldb	rl1, (rr2)
	orb	rl1, rl0
px2:
	xorb	rl1, rl0
	ldb	(rr2), rl1
	clrb	rl0
	inc	r3, $1
	dec	r7, $1
	jr	z, glout
/ at a byte boundary: whole bytes while no row step falls inside them
/ r9 = 8 * 2|dy| is what the error grows by over a whole byte. If it stays
/ at or below 0 there is no row step, so all 8 pixels are in this byte.
xf:
	cp	r7, $8
	jr	ult, xl
	ld	r1, r4
	add	r1, r9
	jr	gt, xl
	ld	r4, r1
px4:
	comb	(rr2)
	inc	r3, $1
	sub	r7, $8
	jr	nz, xf
	jr	glout
xdone:
	ldb	rl1, (rr2)
	orb	rl1, rl0
px3:
	xorb	rl1, rl0
	ldb	(rr2), rl1
	jr	glout

glym:
/ y-major: go top to bottom
	test	r5
	jr	pl, gly1
	ex	r0, r2
	ex	r1, r3
	neg	r4
	neg	r5
/ Bresenham along y, one byte access for each pixel. rl0 is the opposite of
/ the bit in rh0, for clearing. r10 = dx tells right from left.
gly1:
/ (r0,r1) the top end, r4 = dx, r5 = dy >= 0, r6 = |dx|
	ld	r10, r4
	ld	r7, r5
	inc	r7, $1
	ld	r4, r5
	neg	r4
	add	r6, r6
	ld	r9, r5
	add	r9, r9
	ld	r5, r6
	ld	r6, r9
	ld	r3, r1
	add	r3, r3
	ld	r3, rowtab(r3)
	ld	r9, r0
	sra	r9, $3
	add	r3, r9
	ld	r2, $0x3A00
	cp	r1, $512
	jr	ult, gly2
	ld	r2, $0x3B00
gly2:
	ld	r9, r0
	and	r9, $7
	ldb	rh0, bitmask(r9)
	ldb	rl0, rh0
	comb	rl0
	ld	r8, $128
	test	r10
	jr	mi, yll
/ rr2 address, rh0 bit, r4 error, r5 2adx, r6 2dy, r7 count
ylr:
	ldb	rl1, (rr2)
py1:
	orb	rl1, rh0
	ldb	(rr2), rl1
	add	r3, r8
	add	r4, r5
	jr	gt, ylrx
	djnz	r7, ylr
	jr	glout
/ Step right: turn both masks, and go to the next byte when the bit falls
/ out at the end.
ylrx:
	sub	r4, r6
	rrb	rl0, $1
	rrb	rh0, $1
	jr	nc, ylr1
	inc	r3, $1
ylr1:
	djnz	r7, ylr
	jr	glout
yll:
	ldb	rl1, (rr2)
py2:
	orb	rl1, rh0
	ldb	(rr2), rl1
	add	r3, r8
	add	r4, r5
	jr	gt, yllx
	djnz	r7, yll
	jr	glout
/ Step left, the same way.
yllx:
	sub	r4, r6
	rlb	rl0, $1
	rlb	rh0, $1
	jr	nc, yll1
	dec	r3, $1
yll1:
	djnz	r7, yll
/ Also the way out of a line that is not visible.
glout:
	pop	r10, (rr14)
	pop	r9, (rr14)
	pop	r8, (rr14)
	ret

/ gplot: XOR the pixel (r0,r1) if it is inside the window.
	.globl	gplot
gplot:
	cp	r0, clx0_
	ret	lt
	cp	r0, clx1_
	ret	gt
	cp	r1, cly0_
	ret	lt
	cp	r1, cly1_
	ret	gt
	ex	r0, r1  / rowaddr wants y in r0
	calr	rowaddr
	and	r1, $7
	ldb	rh0, bitmask(r1)
	ldb	rl1, (rr2)
	orb	rl1, rh0
py3:
	xorb	rl1, rh0
	ldb	(rr2), rl1
	ret

/ gmode: r0 = 0 to draw (set pixels), 1 to clear them.  gline, gplot
/ patch their own pixel operation (the code segment is writable).
	.globl	gmode
gmode:
	test	r0
	jr	nz, gm1
/ y-major lines: orb rl1,rh0 to draw, andb rl1,rl0 (rl0 = ~rh0) to clear
	ld	r1, $0xA099  / ldb rl1, rl1: does nothing
	ld	r2, $0x8409  / orb rl1, rh0
	/ For a whole byte of a horizontal line: tsetb (rr2) stores ones. Its
	/ counterpart below is clrb (rr2).
	ld	r3, $0x0C26
	ld	r4, $0xA099
	jr	gm2
gm1:
	ld	r1, $0x8889  / xorb rl1, rl0
	ld	r2, $0x8689  / andb rl1, rl0
	ld	r3, $0x0C28
	ld	r4, $0x8809  / xorb rl1, rh0
/ Write the instruction words into the drawing loops.
gm2:
	ld	px1, r1
	ld	px2, r1
	ld	px3, r1
	ld	py1, r2
	ld	py2, r2
	ld	py3, r4
	ld	px4, r3
	ret

/ gbox: clear the box r0..r2 (x), r1..r3 (y), inclusive, already inside
/ one segment half.
	.globl	gbox
/ From here r5 = bytes in a row and r6 = rows. The bytes at the ends are
/ cleared whole, so the box grows to byte boundaries.
gbox:
	sra	r0, $3
	sra	r2, $3
	sub	r2, r0
	inc	r2, $1
	sub	r3, r1
	inc	r3, $1
	ld	r5, r2
	ld	r6, r3
	ld	r4, r1
	ld	r1, r0
	ld	r0, r4
	sll	r1, $3
	calr	rowaddr
/ One row: a single byte up to an even address, then words, which are
/ faster, and a single byte at the end.
gb1:
	ld	r1, r3
	ld	r4, r5
	bit	r3, $0
	jr	z, gb2
	clrb	(rr2)
	inc	r3, $1
	dec	r4, $1
	jr	z, gb4
gb2:
	ld	r7, r4
	srl	r7, $1
	jr	z, gb3
gb2a:
	clr	(rr2)
	inc	r3, $2
	djnz	r7, gb2a
gb3:
	bit	r4, $0
	jr	z, gb4
	clrb	(rr2)
gb4:
	ld	r3, r1
	add	r3, $128
	djnz	r6, gb1
	ret

/ gview / gdash: select the clip window
	.globl	gview
/ gv3d: the window of the space view.
gv3d:
	ld	clx0_, $VX0
	ld	clx1_, $VX1
	ld	cly0_, $VY0
	ld	cly1_, $VY1
	ld	clw, $VW
	ld	clh, $VH
	ret
	.globl	gv3d
/ gview: the whole top half (the chart page)
gview:
	clr	clx0_
	ld	clx1_, $1023
	clr	cly0_
	ld	cly1_, $511
	ld	clw, $1023
	ld	clh, $511
	ret
	.globl	gwin
/ gwin: any window; clw and clh are its width and height less one, for the
/ quick test at the start of gline.
gwin:
/ r0..r3 = x0, y0, x1, y1
	ld	clx0_, r0
	ld	cly0_, r1
	ld	clx1_, r2
	ld	cly1_, r3
	sub	r2, r0
	ld	clw, r2
	sub	r3, r1
	ld	clh, r3
	ret

/ C entry points for testing: gline_(x0, y0, x1, y1) etc.
	.globl	cline_
/ C passes arguments on the stack, after the 4-byte return address.
cline_:
	ld	r0, 4(r15)
	ld	r1, 6(r15)
	ld	r2, 8(r15)
	ld	r3, 10(r15)
	calr	gline
	ret
	.globl	ccls_
ccls_:
	calr	gcls
	calr	gview
	ret

/ The bit of pixel x & 7 in its byte.
bitmask:
	.byte	0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01

	.prvd
	.globl	clx0_, clx1_, cly0_, cly1_, txtinv_
clx0_:	.word	0  / the clip window
clx1_:	.word	1023
cly0_:	.word	0
cly1_:	.word	511
clw:	.word	1023
clh:	.word	511
txtinv_: .byte	0  / 0xFF for inverse text
numbuf:	.blkb	8  / gnum's digits
	.even
rowtab:	.blkw	800  / offset of each row in its segment

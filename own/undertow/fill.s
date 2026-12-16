/ fill.s - fillall(): merge each byte column's two run lists into fb;
/ fillall1(): low detail, one run list a byte column.
/
/ Hand-written Z8000 for Coherent as, using the calling convention
/ Coherent cc emits (r6-r13 callee-saved, r0-r5 scratch, rr14 the
/ stack).  Same result as render.c's fillall() (the -DNOASM C).
/
/ Run shades are bytes holding the shade (0..15) in both nibbles, so
/ the pattern index of a byte is (left & 0xF0) | (right & 0x0F).
/ Rows go four a turn, a store and a register add each.
/
/ Must match ray.h: VWB 48, SCR_X 40, FBP 128, VH 240, MAXRUN 20
/ (run lists are bytes: 20 per ray), pat2[256][4].
/ Registers: r6/r7 left/right run index, r8 columns left, rr10 the
/ fb pointer, r12 the current row, r13 = FBP; dray_ holds the
/ column's left run index.

/ view size: keep in step with ray.h (art/setview.py rewrites both)
VWB	= 24
VH	= 120
SCR_X	= 52
FBBACK	= 15359
FBX	= 52
FBP	= 128

	.shri
	.globl	fillall_
fillall_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, $fb_
	add	r11, $FBX
	ld	r13, $FBP
	clr	dray_
	ld	r8, $VWB
	clr	r1
	clr	r2
col:
	ld	r6, dray_
	ld	r7, r6
	add	r7, $20
	clr	r12
seg:
	ldb	rl1, rend_(r6)
	ldb	rl2, rend_(r7)
	cpb	rl1, rl2
	jr	ule, s1
	ldb	rl1, rl2
s1:
	ld	r3, r1
	sub	r3, r12
	jr	le, adv
	clr	r0
	ldb	rl0, rsh_(r6)
	andb	rl0, $240
	ldb	rl2, rsh_(r7)
	andb	rl2, $15
	orb	rl0, rl2
	ld	r9, r0
	add	r9, r9
	add	r9, r9
	ld	r4, pat2_(r9)
	ld	r5, pat2_+2(r9)
	ld	r2, r12
	ld	r12, r1
	and	r2, $3
	jr	eq, blk
	cp	r2, $2
	jr	lt, q1
	jr	eq, q2
	jr	un, q3
/ rows up to the next multiple of four, one at a time
q1:
	ldb	(rr10), rl4
	add	r11, r13
	dec	r3, $1
	jr	eq, adv
q2:
	ldb	(rr10), rh5
	add	r11, r13
	dec	r3, $1
	jr	eq, adv
q3:
	ldb	(rr10), rl5
	add	r11, r13
	dec	r3, $1
	jr	eq, adv
/ then four rows a turn
blk:
	ld	r2, r3
	sra	r2, $2
	jr	eq, tail
b4:
	ldb	(rr10), rh4
	add	r11, r13
	ldb	(rr10), rl4
	add	r11, r13
	ldb	(rr10), rh5
	add	r11, r13
	ldb	(rr10), rl5
	add	r11, r13
	dec	r2, $1
	jr	ne, b4
/ and the last one to three
tail:
	and	r3, $3
	jr	eq, adv
	ldb	(rr10), rh4
	add	r11, r13
	dec	r3, $1
	jr	eq, adv
	ldb	(rr10), rl4
	add	r11, r13
	dec	r3, $1
	jr	eq, adv
	ldb	(rr10), rh5
	add	r11, r13
/ step past every run that ends here (r2's high byte is clear again)
adv:
	clr	r2
	cpb	rl1, rend_(r6)
	jr	ne, a1
	inc	r6, $1
a1:
	cpb	rl1, rend_(r7)
	jr	ne, a2
	inc	r7, $1
a2:
	cp	r12, $VH
	jp	lt, seg
/ next byte column: back up 240 rows, one byte right
	sub	r11, $FBBACK
	ld	r2, dray_
	add	r2, $40
	ld	dray_, r2
	clr	r2
	dec	r8, $1
	jp	ne, col
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

/ fillall1: low detail.  Ray b's run list fills byte column b, and the
/ shade byte (shade in both nibbles) is the pattern index itself;
/ pat4_ holds each pattern rotated to start at row phase 0..3.
/ Registers as above, r6 the run index.
	.globl	fillall1_
fillall1_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, $fb_
	add	r11, $FBX
	ld	r13, $FBP
	clr	dray_
	ld	r8, $VWB
	clr	r0
	clr	r1
lcol:
	ld	r6, dray_
	clr	r12
lseg:
	ldb	rl1, rend_(r6)
	ld	r3, r1
	sub	r3, r12
	jr	le, ladv
/ pattern rotated to start at this row's phase: pat4_[r&3][shade]
	ldb	rl0, rsh_(r6)
	ld	r9, r0
	add	r9, r9
	add	r9, r9
	ld	r2, r12
	and	r2, $3
	ldb	rh2, rl2
	clrb	rl2
	add	r2, r2
	add	r2, r2
	add	r9, r2
	ld	r4, pat4_(r9)
	ld	r5, pat4_+2(r9)
	ld	r12, r1
/ eight rows a turn, then four, then the last one to three
	ld	r2, r3
	sra	r2, $3
	jr	eq, l4
lb8:
	ldb	(rr10), rh4
	add	r11, r13
	ldb	(rr10), rl4
	add	r11, r13
	ldb	(rr10), rh5
	add	r11, r13
	ldb	(rr10), rl5
	add	r11, r13
	ldb	(rr10), rh4
	add	r11, r13
	ldb	(rr10), rl4
	add	r11, r13
	ldb	(rr10), rh5
	add	r11, r13
	ldb	(rr10), rl5
	add	r11, r13
	dec	r2, $1
	jr	ne, lb8
l4:
	bit	r3, $2
	jr	eq, ltail
	ldb	(rr10), rh4
	add	r11, r13
	ldb	(rr10), rl4
	add	r11, r13
	ldb	(rr10), rh5
	add	r11, r13
	ldb	(rr10), rl5
	add	r11, r13
ltail:
	and	r3, $3
	jr	eq, ladv
	ldb	(rr10), rh4
	add	r11, r13
	dec	r3, $1
	jr	eq, ladv
	ldb	(rr10), rl4
	add	r11, r13
	dec	r3, $1
	jr	eq, ladv
	ldb	(rr10), rh5
	add	r11, r13
ladv:
	inc	r6, $1
	cp	r12, $VH
	jp	lt, lseg
/ next byte column: the next ray's list, back up the rows
	sub	r11, $FBBACK
	ld	r2, dray_
	add	r2, $20
	ld	dray_, r2
	dec	r8, $1
	jp	ne, lcol
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

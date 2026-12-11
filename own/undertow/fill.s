/ fill.s - fillall(): merge each byte column's two run lists into fb.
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
/ fb pointer, r12 the current row, r13 = 128; dray_ holds the
/ column's left run index.

	.shri
	.globl	fillall_
fillall_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, $fb_
	add	r11, $40
	ld	r13, $128
	clr	dray_
	ld	r8, $48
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
	cp	r12, $240
	jp	lt, seg
/ next byte column: back up 240 rows, one byte right
	sub	r11, $30719
	ld	r2, dray_
	add	r2, $40
	ld	dray_, r2
	clr	r2
	dec	r8, $1
	jp	ne, col
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

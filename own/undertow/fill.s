/ fill.s - fillall(): merge each byte column's two run lists into fb.
/
/ Hand-written Z8000 for Coherent as, using the calling convention
/ Coherent cc emits (r6-r13 callee-saved, r0-r5 scratch, rr14 the
/ stack).  This is
/ render.c's fillall() (the -DNOASM C version) without the frame
/ traffic: rows go four a turn, a store and an add each.
/
/ Must match ray.h: VWB 48, SCR_X 40, FBP 128, VH 240, MAXRUN 20
/ (run lists are bytes: 20 per ray), pat2[17*17][4].

	.shri
	.globl	fillall_
fillall_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, $fb_
	add	r11, $40
	clr	r0
	ld	r8, $48
col:
	ld	r13, r11
	ld	r6, r0
	ld	r7, r0
	add	r7, $20
	clr	r12
seg:
	clr	r1
	ldb	rl1, rend_(r6)
	clr	r2
	ldb	rl2, rend_(r7)
	ld	r9, r1
	cp	r1, r2
	jr	le, s1
	ld	r9, r2
s1:
	ld	r1, r9
	sub	r1, r12
	jr	le, adv
	clr	r2
	ldb	rl2, rsh_(r6)
	ld	r3, r2
	sla	r2, $4
	add	r2, r3
	clr	r3
	ldb	rl3, rsh_(r7)
	add	r2, r3
	sla	r2, $2
	ld	r4, pat2_(r2)
	ld	r5, pat2_+2(r2)
	ld	r3, r12
	ld	r12, r9
	and	r3, $3
	jr	eq, blk
	cp	r3, $2
	jr	lt, q1
	jr	eq, q2
	jr	un, q3
/ rows up to the next multiple of four, one at a time
q1:
	ldb	(rr10), rl4
	add	r11, $128
	dec	r1, $1
	jr	eq, adv
q2:
	ldb	(rr10), rh5
	add	r11, $128
	dec	r1, $1
	jr	eq, adv
q3:
	ldb	(rr10), rl5
	add	r11, $128
	dec	r1, $1
	jr	eq, adv
/ then four rows a turn
blk:
	ld	r2, r1
	sra	r2, $2
	jr	eq, tail
b4:
	ldb	(rr10), rh4
	add	r11, $128
	ldb	(rr10), rl4
	add	r11, $128
	ldb	(rr10), rh5
	add	r11, $128
	ldb	(rr10), rl5
	add	r11, $128
	dec	r2, $1
	jr	ne, b4
/ and the last one to three
tail:
	and	r1, $3
	jr	eq, adv
	ldb	(rr10), rh4
	add	r11, $128
	dec	r1, $1
	jr	eq, adv
	ldb	(rr10), rl4
	add	r11, $128
	dec	r1, $1
	jr	eq, adv
	ldb	(rr10), rh5
	add	r11, $128
adv:
	clr	r2
	ldb	rl2, rend_(r6)
	cp	r9, r2
	jr	ne, a1
	inc	r6, $1
a1:
	ldb	rl2, rend_(r7)
	cp	r9, r2
	jr	ne, a2
	inc	r7, $1
a2:
	cp	r12, $240
	jr	lt, seg
	add	r0, $40
	ld	r11, r13
	inc	r11, $1
	dec	r8, $1
	jp	ne, col
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

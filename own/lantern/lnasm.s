/ lnasm.s - Lantern Line's inner drawing loops in Z8000 assembly for
/ Coherent's as. Called from C with no arguments: the parameters are in
/ globals (see lantern.c, which also has the same loops in C for the
/ host build). Each routine saves and restores r6-r13 like cc's code.
/ Coherent as writes based-indexed addressing as index(base), e.g.
/ r1(rr6); the other order assembles silently and faults (found by the
/ Firebreak port). Every buffer is word aligned.

/ blrows: bl_n_ rows of a sprite into the band buffer, shifted right by
/ 1-7 bits. bl_sp_ walks the sprite rows: 4 bytes to OR, then 4 bytes
/ to clear. bl_row_ is the first of the 5 screen bytes of the first
/ row. bl_tab_ is the 512-byte table for this shift: [b] = b >> sh,
/ [256 + b] = b << (8 - sh) (low byte), so rh1 picks the half.
/ Byte registers exist only in r0-r7: the table base is rr12 and r6, r7
/ are the byte temporaries.
	.globl	blrows_
blrows_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, bl_sp_
	ldl	rr8, bl_row_
	ldl	rr12, bl_tab_
	ld	r0, bl_n_
B1:
	ldl	rr2, (rr10)
	ldl	rr4, rr10(4)
/ byte 0: right parts of A0, B0
	clr	r1
	ldb	rl1, rh2
	ldb	rh6, r1(rr12)
	ldb	rl1, rh4
	ldb	rh7, r1(rr12)
	comb	rh7
	ldb	rl6, (rr8)
	orb	rl6, rh6
	andb	rl6, rh7
	ldb	(rr8), rl6
/ byte 1: left parts of A0, B0 and right parts of A1, B1
	ldb	rh1, $1
	ldb	rl1, rh2
	ldb	rh6, r1(rr12)
	ldb	rl1, rh4
	ldb	rh7, r1(rr12)
	clrb	rh1
	ldb	rl1, rl2
	ldb	rl6, r1(rr12)
	orb	rh6, rl6
	ldb	rl1, rl4
	ldb	rl6, r1(rr12)
	orb	rh7, rl6
	comb	rh7
	ldb	rl6, rr8(1)
	orb	rl6, rh6
	andb	rl6, rh7
	ldb	rr8(1), rl6
/ byte 2: A1, B1 left; A2, B2 right
	ldb	rh1, $1
	ldb	rl1, rl2
	ldb	rh6, r1(rr12)
	ldb	rl1, rl4
	ldb	rh7, r1(rr12)
	clrb	rh1
	ldb	rl1, rh3
	ldb	rl6, r1(rr12)
	orb	rh6, rl6
	ldb	rl1, rh5
	ldb	rl6, r1(rr12)
	orb	rh7, rl6
	comb	rh7
	ldb	rl6, rr8(2)
	orb	rl6, rh6
	andb	rl6, rh7
	ldb	rr8(2), rl6
/ byte 3: A2, B2 left; A3, B3 right
	ldb	rh1, $1
	ldb	rl1, rh3
	ldb	rh6, r1(rr12)
	ldb	rl1, rh5
	ldb	rh7, r1(rr12)
	clrb	rh1
	ldb	rl1, rl3
	ldb	rl6, r1(rr12)
	orb	rh6, rl6
	ldb	rl1, rl5
	ldb	rl6, r1(rr12)
	orb	rh7, rl6
	comb	rh7
	ldb	rl6, rr8(3)
	orb	rl6, rh6
	andb	rl6, rh7
	ldb	rr8(3), rl6
/ byte 4: A3, B3 left
	ldb	rh1, $1
	ldb	rl1, rl3
	ldb	rh6, r1(rr12)
	ldb	rl1, rl5
	ldb	rh7, r1(rr12)
	comb	rh7
	ldb	rl6, rr8(4)
	orb	rl6, rh6
	andb	rl6, rh7
	ldb	rr8(4), rl6
	inc	r11, $8
	add	r9, $128
	djnz	r0, B1
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/ btile: bt_n_ rows of bt_k_ words of background into the band buffer
/ at bt_d_ (rows 128 bytes apart). bt_p_ is the array of tile pointers
/ for the words; bt_ty_ is 4 * the first tile line.
	.globl	btile_
btile_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr8, bt_d_
	ld	r1, bt_ty_
	ld	r13, bt_n_
T1:
	ldl	rr10, bt_p_
	ldl	rr6, rr8
	ld	r0, bt_k_
T2:
	ldl	rr2, (rr10)
	inc	r11, $4
	ldl	rr4, r1(rr2)
	ldl	(rr6), rr4
	inc	r7, $4
	djnz	r0, T2
	add	r9, $128
	inc	r1, $4
	djnz	r13, T1
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/ bcopy: bc_n_ rows of bc_k_ words from bc_s_ to bc_d_ (both with
/ rows 128 bytes apart: the band buffer to the screen).
	.globl	bcopy_
bcopy_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr8, bc_d_
	ldl	rr10, bc_s_
	ld	r13, bc_n_
C1:
	ldl	rr6, rr8
	ldl	rr4, rr10
	ld	r0, bc_k_
C2:
	ldl	rr2, (rr4)
	inc	r5, $4
	ldl	(rr6), rr2
	inc	r7, $4
	djnz	r0, C2
	add	r9, $128
	add	r11, $128
	djnz	r13, C1
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

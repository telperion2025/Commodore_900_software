/ lnasm.s - Lantern Line's inner drawing loops in Z8000 assembly for
/ Coherent's as. Called from C with no arguments: the parameters are in
/ globals (see lantern.c, which also has the same loops in C for the
/ host build). Each routine saves and restores r6-r13 like cc's code.
/ Coherent as writes based-indexed addressing as index(base), e.g.
/ r1(rr6); the other order assembles silently and faults (found by the
/ Firebreak port). Every buffer is word aligned.

/ blpair: bl_n_ pairs of sprite rows into the band buffer. Sprites are
/ 16x16 art doubled, so both rows of a pair are the same: each pair is
/ looked up once and written twice (bl_row_ and 128 bytes below).
/ bl_sp_ walks the sprite in word-index form: per row 4 words 2*A (bytes
/ to OR) then 4 words 2*B (bytes to clear); bl_tab_ is the 256-word
/ table for this shift: high byte b >> sh, low byte b << (8 - sh).
/ Byte registers exist only in r0-r7: r4-r7 hold the looked-up words,
/ merged into the 5 screen bytes rh4 rl4 rl5 rl6 rl7; rh5 is the temp.
	.globl	blpair_
blpair_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, bl_sp_
	ldl	rr8, bl_row_
	ldl	rr12, bl_tab_
	ld	r0, bl_n_
P1:
	ld	r1, (rr10)
	ld	r4, r1(rr12)
	ld	r1, rr10(2)
	ld	r5, r1(rr12)
	ld	r1, rr10(4)
	ld	r6, r1(rr12)
	ld	r1, rr10(6)
	ld	r7, r1(rr12)
	orb	rl4, rh5
	orb	rl5, rh6
	orb	rl6, rh7
/ OR the sprite in
	ldb	rh5, (rr8)
	orb	rh5, rh4
	ldb	(rr8), rh5
	ldb	rh5, rr8(128)
	orb	rh5, rh4
	ldb	rr8(128), rh5
	ldb	rh5, rr8(1)
	orb	rh5, rl4
	ldb	rr8(1), rh5
	ldb	rh5, rr8(129)
	orb	rh5, rl4
	ldb	rr8(129), rh5
	ldb	rh5, rr8(2)
	orb	rh5, rl5
	ldb	rr8(2), rh5
	ldb	rh5, rr8(130)
	orb	rh5, rl5
	ldb	rr8(130), rh5
	ldb	rh5, rr8(3)
	orb	rh5, rl6
	ldb	rr8(3), rh5
	ldb	rh5, rr8(131)
	orb	rh5, rl6
	ldb	rr8(131), rh5
	ldb	rh5, rr8(4)
	orb	rh5, rl7
	ldb	rr8(4), rh5
	ldb	rh5, rr8(132)
	orb	rh5, rl7
	ldb	rr8(132), rh5
	ld	r1, rr10(8)
	ld	r4, r1(rr12)
	ld	r1, rr10(10)
	ld	r5, r1(rr12)
	ld	r1, rr10(12)
	ld	r6, r1(rr12)
	ld	r1, rr10(14)
	ld	r7, r1(rr12)
	orb	rl4, rh5
	orb	rl5, rh6
	orb	rl6, rh7
	comb	rh4
	comb	rl4
	comb	rl5
	comb	rl6
	comb	rl7
/ clear under the mask
	ldb	rh5, (rr8)
	andb	rh5, rh4
	ldb	(rr8), rh5
	ldb	rh5, rr8(128)
	andb	rh5, rh4
	ldb	rr8(128), rh5
	ldb	rh5, rr8(1)
	andb	rh5, rl4
	ldb	rr8(1), rh5
	ldb	rh5, rr8(129)
	andb	rh5, rl4
	ldb	rr8(129), rh5
	ldb	rh5, rr8(2)
	andb	rh5, rl5
	ldb	rr8(2), rh5
	ldb	rh5, rr8(130)
	andb	rh5, rl5
	ldb	rr8(130), rh5
	ldb	rh5, rr8(3)
	andb	rh5, rl6
	ldb	rr8(3), rh5
	ldb	rh5, rr8(131)
	andb	rh5, rl6
	ldb	rr8(131), rh5
	ldb	rh5, rr8(4)
	andb	rh5, rl7
	ldb	rr8(4), rh5
	ldb	rh5, rr8(132)
	andb	rh5, rl7
	ldb	rr8(132), rh5
	add	r11, $32
	add	r9, $256
	dec	r0, $1		/ the body is too long for djnz's reach
	jp	ne, P1
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/ blone: one sprite row (a band edge cuts a pair in two).
	.globl	blone_
blone_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, bl_sp_
	ldl	rr8, bl_row_
	ldl	rr12, bl_tab_
	ld	r1, (rr10)
	ld	r4, r1(rr12)
	ld	r1, rr10(2)
	ld	r5, r1(rr12)
	ld	r1, rr10(4)
	ld	r6, r1(rr12)
	ld	r1, rr10(6)
	ld	r7, r1(rr12)
	orb	rl4, rh5
	orb	rl5, rh6
	orb	rl6, rh7
/ OR the sprite in
	ldb	rh5, (rr8)
	orb	rh5, rh4
	ldb	(rr8), rh5
	ldb	rh5, rr8(1)
	orb	rh5, rl4
	ldb	rr8(1), rh5
	ldb	rh5, rr8(2)
	orb	rh5, rl5
	ldb	rr8(2), rh5
	ldb	rh5, rr8(3)
	orb	rh5, rl6
	ldb	rr8(3), rh5
	ldb	rh5, rr8(4)
	orb	rh5, rl7
	ldb	rr8(4), rh5
	ld	r1, rr10(8)
	ld	r4, r1(rr12)
	ld	r1, rr10(10)
	ld	r5, r1(rr12)
	ld	r1, rr10(12)
	ld	r6, r1(rr12)
	ld	r1, rr10(14)
	ld	r7, r1(rr12)
	orb	rl4, rh5
	orb	rl5, rh6
	orb	rl6, rh7
	comb	rh4
	comb	rl4
	comb	rl5
	comb	rl6
	comb	rl7
/ clear under the mask
	ldb	rh5, (rr8)
	andb	rh5, rh4
	ldb	(rr8), rh5
	ldb	rh5, rr8(1)
	andb	rh5, rl4
	ldb	rr8(1), rh5
	ldb	rh5, rr8(2)
	andb	rh5, rl5
	ldb	rr8(2), rh5
	ldb	rh5, rr8(3)
	andb	rh5, rl6
	ldb	rr8(3), rh5
	ldb	rh5, rr8(4)
	andb	rh5, rl7
	ldb	rr8(4), rh5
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

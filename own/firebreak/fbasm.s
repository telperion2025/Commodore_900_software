/ fbasm.s - Firebreak inner loops in Z8000 assembly for Coherent's as.
/ Called from C with no arguments; parameters are passed in globals.
/ Saves and restores r6-r13 like the code cc generates.
/ Each loop reads four source bytes with one ldl, looks each byte up
/ with a based-indexed load and stores four or eight bytes at a time.
/ Coherent as writes based-indexed as index(base), e.g. r1(rr6): the
/ other order assembles silently and faults (checked with a probe).
/ r1 is the lookup index: only rl1 is ever loaded, so rh1 stays 0.
/ Every buffer is word aligned (the C side declares them as UW arrays).

/ ncnt_ is the number of 4-byte groups to do (1-16 per row).
/
/ dblit: pixel-double ncnt_*4 playfield bytes from dbsrc_ into two
/ screen rows at dbdst_ (the second 128 bytes below the first).
/ dbhi_/dblo_ give the high and low byte of each doubled source byte.
	.globl	dblit_
dblit_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, dbsrc_
	ldl	rr8, dbdst_
	ldl	rr6, $dbhi_
	ldl	rr12, $dblo_
	clr	r1
	ld	r0, ncnt_
L101:
	ldl	rr2, (rr10)
	inc	r11, $4
	ldb	rl1, rh2
	ldb	rh4, r1(rr6)
	ldb	rl4, r1(rr12)
	ldb	rl1, rl2
	ldb	rh5, r1(rr6)
	ldb	rl5, r1(rr12)
	ldl	(rr8), rr4
	ldl	rr8(128), rr4
	ldb	rl1, rh3
	ldb	rh4, r1(rr6)
	ldb	rl4, r1(rr12)
	ldb	rl1, rl3
	ldb	rh5, r1(rr6)
	ldb	rl5, r1(rr12)
	ldl	rr8(4), rr4
	ldl	rr8(132), rr4
	inc	r9, $8
	djnz	r0, L101
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/ trow: ncnt_*4 playfield bytes from the tile ids at trsrc_, through
/ the 32-entry byte table for this tile line at trlut_, into trdst_.
	.globl	trow_
trow_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, trsrc_
	ldl	rr8, trdst_
	ldl	rr6, trlut_
	clr	r1
	ld	r0, ncnt_
L201:
	ldl	rr2, (rr10)
	inc	r11, $4
	ldb	rl1, rh2
	ldb	rh4, r1(rr6)
	ldb	rl1, rl2
	ldb	rl4, r1(rr6)
	ldb	rl1, rh3
	ldb	rh5, r1(rr6)
	ldb	rl1, rl3
	ldb	rl5, r1(rr6)
	ldl	(rr8), rr4
	inc	r9, $4
	djnz	r0, L201
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/ frow1: frow for the doubled 8x8 terrain (no turbo): both screen
/ rows are the same, so one table, frlut_ (index = 2 * id), and long
/ stores of two words.
	.globl	frow1_
frow1_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, frsrc_
	ldl	rr8, frdst_
	ldl	rr6, frlut_
	clr	r1
	ld	r0, ncnt_
L311:
	ldl	rr2, (rr10)
	inc	r11, $4
	ldb	rl1, rh2
	add	r1, r1
	ld	r4, r1(rr6)
	ldb	rl1, rl2
	add	r1, r1
	ld	r5, r1(rr6)
	ldl	(rr8), rr4
	ldl	rr8(128), rr4
	ldb	rl1, rh3
	add	r1, r1
	ld	r4, r1(rr6)
	ldb	rl1, rl3
	add	r1, r1
	ld	r5, r1(rr6)
	ldl	rr8(4), rr4
	ldl	rr8(132), rr4
	inc	r9, $8
	djnz	r0, L311
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/ frow: part of a tile row straight from the tile ids at frsrc_ to two
/ screen rows at frdst_, at full resolution: each id indexes the word
/ tables of the two screen lines, frlut_ and frlut2_ (index = 2 * id;
/ ids are under 32, so rh1 stays 0).
	.globl	frow_
frow_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, frsrc_
	ldl	rr8, frdst_
	ldl	rr6, frlut_
	ldl	rr12, frlut2_
	clr	r1
	ld	r0, ncnt_
L301:
	ldl	rr2, (rr10)
	inc	r11, $4
	ldb	rl1, rh2
	add	r1, r1
	ld	r4, r1(rr6)
	ld	r5, r1(rr12)
	ld	(rr8), r4
	ld	rr8(128), r5
	ldb	rl1, rl2
	add	r1, r1
	ld	r4, r1(rr6)
	ld	r5, r1(rr12)
	ld	rr8(2), r4
	ld	rr8(130), r5
	ldb	rl1, rh3
	add	r1, r1
	ld	r4, r1(rr6)
	ld	r5, r1(rr12)
	ld	rr8(4), r4
	ld	rr8(132), r5
	ldb	rl1, rl3
	add	r1, r1
	ld	r4, r1(rr6)
	ld	r5, r1(rr12)
	ld	rr8(6), r4
	ld	rr8(134), r5
	inc	r9, $8
	djnz	r0, L301
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/ ntrow: a tile row at full resolution with the sprites and text on
/ it, in one pass, two bytes a loop. For each of ncnt_*4 tile ids at
/ frsrc_ and playfield bytes at dbsrc_: if the byte is the bare tile's
/ (tlut_[trlin_ + id]), the two screen words come from frlut_ and
/ frlut_+64 bytes (index = 2 * id); otherwise a sprite or text is there
/ and the byte is drawn doubled through dblt_. r4 holds trlin_ (under
/ 256, so rh1 stays 0 after ld r1, r4).
	.globl	ntrow_
ntrow_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, frsrc_
	ldl	rr12, dbsrc_
	ldl	rr8, frdst_
	ldl	rr6, frlut_
	ld	r4, trlin_
	ld	r0, ncnt_
	add	r0, r0
L501:
	ld	r2, (rr10)
	inc	r11, $2
	ld	r3, (rr12)
	inc	r13, $2
	ld	r1, r4
	addb	rl1, rh2
	cpb	rh3, tlut_(r1)
	jr	ne, L511
	ldb	rl1, rh2
	add	r1, r1
	ld	r5, r1(rr6)
	ld	(rr8), r5
	add	r1, $64
	ld	r5, r1(rr6)
	ld	rr8(128), r5
L502:
	ld	r1, r4
	addb	rl1, rl2
	cpb	rl3, tlut_(r1)
	jr	ne, L512
	ldb	rl1, rl2
	add	r1, r1
	ld	r5, r1(rr6)
	ld	rr8(2), r5
	add	r1, $64
	ld	r5, r1(rr6)
	ld	rr8(130), r5
L503:
	inc	r9, $4
	djnz	r0, L501
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un
L511:
	clr	r1
	ldb	rl1, rh3
	add	r1, r1
	ld	r5, dblt_(r1)
	ld	(rr8), r5
	ld	rr8(128), r5
	jr	un, L502
L512:
	clr	r1
	ldb	rl1, rl3
	add	r1, r1
	ld	r5, dblt_(r1)
	ld	rr8(2), r5
	ld	rr8(130), r5
	jr	un, L503

/ sprows: masked sprite rows into the playfield. spsrc_ walks the
/ sprite's (mask, gfx) word pairs; each word lands on three playfield
/ bytes from spdst_ on, shifted right by the sprite's x & 7 through the
/ byte tables spshr_ (b >> sh) and spshl_ (b << 8 - sh): byte = (byte
/ & ~mask) | gfx. spnw_ words a row, then spskip_ bytes to the next
/ row; done when the source offset reaches spend_.
	.globl	sprows_
sprows_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr10, spsrc_
	ldl	rr8, spdst_
	ldl	rr6, spshr_
	ldl	rr12, spshl_
	clr	r1
L401:
	ld	r0, spnw_
L402:
	ldl	rr2, (rr10)
	inc	r11, $4
	ldb	rl1, rh2
	ldb	rh4, r1(rr6)
	ldb	rl1, rh3
	ldb	rl4, r1(rr6)
	ldb	rl5, (rr8)
	comb	rh4
	andb	rl5, rh4
	orb	rl5, rl4
	ldb	(rr8), rl5
	ldb	rl1, rh2
	ldb	rh4, r1(rr12)
	ldb	rl1, rl2
	ldb	rh5, r1(rr6)
	orb	rh4, rh5
	ldb	rl1, rh3
	ldb	rl4, r1(rr12)
	ldb	rl1, rl3
	ldb	rh5, r1(rr6)
	orb	rl4, rh5
	ldb	rl5, rr8(1)
	comb	rh4
	andb	rl5, rh4
	orb	rl5, rl4
	ldb	rr8(1), rl5
	ldb	rl1, rl2
	ldb	rh4, r1(rr12)
	ldb	rl1, rl3
	ldb	rl4, r1(rr12)
	ldb	rl5, rr8(2)
	comb	rh4
	andb	rl5, rh4
	orb	rl5, rl4
	ldb	rr8(2), rl5
	inc	r9, $2
	djnz	r0, L402
	add	r9, spskip_
	cp	r11, spend_
	jr	ne, L401
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

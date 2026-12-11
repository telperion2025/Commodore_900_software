/	crblit.s - Cold Relay's inner loops in Z8001 segmented assembly for
/	Coherent 0.7.3 as. Calling convention as cc emits it: word and long
/	arguments on the stack above the 4-byte return address; r0-r5 are
/	free, r6/r7 are saved here. The C reference versions of all three
/	are in crrend.c and crplat.c under HOST.
/
/	The shade buffer scr_ is column-major: column x starts at x * 80.

	.shri

/	dline(s, o, n): one logical row of the view to four output rows,
/	n passes of two pixel pairs (n = view width / 4).
/	  s: scr_ + row (logical pixel (x, row) is at s + x * 80)
/	  o: four output rows at pitch 128 (64 bytes each, word aligned)
/	Each pixel pair (a, b) makes k = a * 256 + b, and comb_[r][k] (four
/	4113-byte tables, crplat.c) is the dithered output byte for row r.
/	Two pairs per pass, one word store per output row. Most passes
/	repeat the last one's pairs (a floor row, a wall's flat shade), so
/	the eight table reads happen only when the pairs change.
/	  rr2 source, rr12 output, r11 count, r4 pair being built,
/	  r8/r4 this pass's pairs, r10/r5 the last pass's, r0 r1 r6 r7 out
	.globl	dline_
dline_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr2, rr14(20)
	ldl	rr12, rr14(24)
	ld	r11, rr14(28)
	clr	r10
	com	r10
L1:
	ldb	rh4, (rr2)
	ldb	rl4, rr2(80)
	ld	r8, r4
	ldb	rh4, rr2(160)
	ldb	rl4, rr2(240)
	add	r3, $320
	cp	r4, r5
	jr	ne, L2
	cp	r8, r10
	jr	eq, L3
L2:
	ld	r5, r4
	ld	r10, r8
	ldb	rh0, comb_(r8)
	ldb	rl0, comb_(r4)
	ldb	rh1, comb_+4113(r8)
	ldb	rl1, comb_+4113(r4)
	ldb	rh6, comb_+8226(r8)
	ldb	rl6, comb_+8226(r4)
	ldb	rh7, comb_+12339(r8)
	ldb	rl7, comb_+12339(r4)
L3:
	ld	(rr12), r0
	ld	rr12(128), r1
	ld	rr12(256), r6
	ld	rr12(384), r7
	inc	r13, $2
	dec	r11, $1
	jr	ne, L1
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

/	vfill(x, y0, y1, v): pixels y0..y1 of column x get shade v.
/	Word stores, with a leading and a trailing byte when needed.
	.globl	vfill_
vfill_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ld	r0, rr14(12)
	ld	r1, rr14(10)
	sub	r0, r1
	inc	r0, $1
	jr	le, V9
	ld	r6, rr14(8)
	sla	r6, $4
	ld	r7, r6
	sla	r6, $2
	add	r6, r7
	add	r6, r1
	ldl	rr2, scr_
	add	r3, r6
	ld	r1, rr14(14)
	ldb	rh1, rl1
	bit	r3, $0
	jr	eq, V2
	ldb	(rr2), rl1
	inc	r3, $1
	dec	r0, $1
	jr	eq, V9
V2:
	ld	r6, r0
	sra	r6, $1
	jr	eq, V3
V1:
	ld	(rr2), r1
	inc	r3, $2
	dec	r6, $1
	jr	ne, V1
V3:
	bit	r0, $0
	jr	eq, V9
	ldb	(rr2), rl1
V9:
	ldm	r6, (rr14), $2
	inc	r15, $4
	ret	un

/	tfill(x, y0, y1, t): pixels y0..y1 of column x get t[y], t a
/	word-aligned per-row shade table (long pointer). Column and table
/	have the same byte parity at y0, so the middle copies by words.
	.globl	tfill_
tfill_:
	dec	r15, $4
	ldm	(rr14), r6, $2
	ld	r0, rr14(12)
	ld	r1, rr14(10)
	sub	r0, r1
	inc	r0, $1
	jr	le, T9
	ldl	rr4, rr14(14)
	add	r5, r1
	ld	r6, rr14(8)
	sla	r6, $4
	ld	r7, r6
	sla	r6, $2
	add	r6, r7
	add	r6, r1
	ldl	rr2, scr_
	add	r3, r6
	bit	r3, $0
	jr	eq, T2
	ldb	rl1, (rr4)
	inc	r5, $1
	ldb	(rr2), rl1
	inc	r3, $1
	dec	r0, $1
	jr	eq, T9
T2:
	ld	r6, r0
	sra	r6, $1
	jr	eq, T3
T1:
	ld	r1, (rr4)
	inc	r5, $2
	ld	(rr2), r1
	inc	r3, $2
	dec	r6, $1
	jr	ne, T1
T3:
	bit	r0, $0
	jr	eq, T9
	ldb	rl1, (rr4)
	ldb	(rr2), rl1
T9:
	ldm	r6, (rr14), $2
	inc	r15, $4
	ret	un

/	wcol(): one wall's column loop (the C original is the HOST branch
/	of wall() in crrend.c). Parameters in the globals set by wall():
/	wyc/wyf/wnyc/wnyf/wiz (8.8 longs) and their steps, wuz (u/z, for
/	panel seams, wpmsk 0 = none), wtl/wth (trim lines, wtle/wthe),
/	wca..wcb, wn (portal sector or -1), wlt (light), we1/we2 (edges).
/	Registers: r13 x, r12 xb, rr10 column base (scr_ + x * 80),
/	r9/r8 window top/bottom (later the portal's opening), r7 cy, r6 fy.
	.globl	wcol_
wcol_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ld	r13, wca_
	ld	r12, wcb_
	ld	r1, r13
	sla	r1, $4
	ld	r0, r1
	sla	r1, $2
	add	r1, r0
	ldl	rr10, scr_
	add	r11, r1
C1:
	cp	r13, r12
	jp	gt, C99
	ld	r1, r13
	add	r1, r1
	ld	r9, ytop_(r1)
	ld	r8, ybot_(r1)
	cp	r9, r8
	jp	gt, CNEXT
	ldl	rr0, wyc_
	sral	rr0, $8
	ld	r7, r1
	ldl	rr0, wyf_
	sral	rr0, $8
	ld	r6, r1
/	ceiling rows yt .. min(cy, yb + 1) - 1
	cp	r7, r9
	jr	le, C2
	ld	r4, r9
	ld	r5, r8
	inc	r5, $1
	cp	r7, r5
	jr	gt, C1A
	ld	r5, r7
C1A:
	dec	r5, $1
	ldl	rr0, wtabc_
	ldl	wtab_, rr0
	calr	FILLT
C2:
/	floor rows max(fy, yt - 1) + 1 .. yb
	cp	r6, r8
	jr	ge, C3
	ld	r4, r9
	dec	r4, $1
	cp	r6, r4
	jr	lt, C2A
	ld	r4, r6
C2A:
	inc	r4, $1
	ld	r5, r8
	ldl	rr0, wtabf_
	ldl	wtab_, rr0
	calr	FILLT
C3:
	cp	r7, r9
	jr	ge, C3A
	ld	r7, r9
C3A:
	cp	r6, r8
	jr	le, C3B
	ld	r6, r8
C3B:
/	panel seam: u = (u/z) / (1/z) masked to its panel; a change from
/	the last visible column draws this column as an edge
	clr	wseam_
	test	wpmsk_
	jr	eq, PN9
	ldl	rr0, wiz_
	sral	rr0, $8
	ld	r4, r1
	ldl	rr0, wuz_
	div	rr0, r4
	and	r1, wpmsk_
	cp	r13, wca_
	jr	eq, PN8
	cp	r1, wprev_
	jr	eq, PN8
	ld	r0, $1
	ld	wseam_, r0
PN8:
	ld	wprev_, r1
PN9:
/	wall shade: light less the fade at this 1/z, 0 on edge columns
	ldl	rr0, wiz_
	sral	rr0, $13
	cp	r1, $255
	jr	le, SH1
	ld	r1, $255
SH1:
	ldb	rl0, fogtab_(r1)
	extsb	r0
	ld	r1, wlt_
	sub	r1, r0
	cp	r1, $0
	jr	ge, SH2
	clr	r1
SH2:
	cp	r1, $16
	jr	le, SH3
	ld	r1, $16
SH3:
	clr	wedg_
	cp	r13, we1_
	jr	eq, SH4
	cp	r13, we2_
	jr	eq, SH4
	test	wseam_
	jr	eq, SH5
SH4:
	clr	r1
	ld	r0, $1
	ld	wedg_, r0
SH5:
	ld	wsh_, r1
	test	wn_
	jp	pl, CPORT
/	solid wall: cy..fy, black edge pixels top and bottom
	cp	r7, r6
	jp	gt, CS2
	ld	r4, r7
	ld	r5, r6
	ld	r1, wsh_
	calr	FILLV
	test	wedg_
	jp	ne, CS2
	ldl	rr0, wyc_
	sral	rr0, $8
	cp	r1, r7
	jr	ne, CS1
	ldl	rr2, rr10
	add	r3, r7
	clrb	(rr2)
CS1:
	ldl	rr0, wyf_
	sral	rr0, $8
	cp	r1, r6
	jr	ne, CS1B
	ldl	rr2, rr10
	add	r3, r6
	clrb	(rr2)
CS1B:
/	trim lines, where they cross this column's wall span
	test	wtle_
	jr	eq, TR1
	ldl	rr0, wtl_
	sral	rr0, $8
	cp	r1, r7
	jr	lt, TR1
	cp	r1, r6
	jr	gt, TR1
	ldl	rr2, rr10
	add	r3, r1
	clrb	(rr2)
TR1:
	test	wthe_
	jr	eq, CS2
	ldl	rr0, wth_
	sral	rr0, $8
	cp	r1, r7
	jr	lt, CS2
	cp	r1, r6
	jr	gt, CS2
	ldl	rr2, rr10
	add	r3, r1
	clrb	(rr2)
CS2:
	ld	r1, r13
	add	r1, r1
	ld	r0, $80
	ld	ytop_(r1), r0
	clr	r0
	dec	r0, $1
	ld	ybot_(r1), r0
	jp	un, CNEXT
CPORT:
/	portal: upper step cy..ncy-1, lower step nfy+1..fy, then the
/	window narrows to the opening ncy..nfy
	ldl	rr0, wnyc_
	sral	rr0, $8
	ld	r9, r1
	ldl	rr0, wnyf_
	sral	rr0, $8
	ld	r8, r1
	cp	r9, r7
	jr	gt, CP1
	ld	r9, r7
	jr	un, CP2
CP1:
	ld	r0, r6
	inc	r0, $1
	cp	r9, r0
	jr	le, CP1A
	ld	r9, r0
CP1A:
	ld	r4, r7
	ld	r5, r9
	dec	r5, $1
	ld	r1, wsh_
	calr	FILLV
	ld	r0, r9
	dec	r0, $1
	cp	r0, r7
	jr	lt, CP2
	ldl	rr2, rr10
	add	r3, r0
	clrb	(rr2)
CP2:
	cp	r8, r6
	jr	lt, CP3
	ld	r8, r6
	jr	un, CP4
CP3:
	ld	r0, r9
	dec	r0, $1
	cp	r8, r0
	jr	ge, CP3A
	ld	r8, r0
CP3A:
	ld	r4, r8
	inc	r4, $1
	ld	r5, r6
	ld	r1, wsh_
	calr	FILLV
	ld	r0, r8
	inc	r0, $1
	cp	r0, r6
	jr	gt, CP4
	ldl	rr2, rr10
	add	r3, r0
	clrb	(rr2)
CP4:
	ld	r1, r13
	add	r1, r1
	ld	ytop_(r1), r9
	ld	ybot_(r1), r8
CNEXT:
	ldl	rr0, wyc_
	addl	rr0, wycs_
	ldl	wyc_, rr0
	ldl	rr0, wyf_
	addl	rr0, wyfs_
	ldl	wyf_, rr0
	ldl	rr0, wnyc_
	addl	rr0, wnycs_
	ldl	wnyc_, rr0
	ldl	rr0, wnyf_
	addl	rr0, wnyfs_
	ldl	wnyf_, rr0
	ldl	rr0, wiz_
	addl	rr0, wizs_
	ldl	wiz_, rr0
	ldl	rr0, wuz_
	addl	rr0, wuzs_
	ldl	wuz_, rr0
	ldl	rr0, wtl_
	addl	rr0, wtls_
	ldl	wtl_, rr0
	ldl	rr0, wth_
	addl	rr0, wths_
	ldl	wth_, rr0
	inc	r13, $1
	add	r11, $80
	jp	un, C1
C99:
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/	FILLV: rows r4..r5 of the column at rr10 get the byte in rl1.
/	Clobbers r0-r5.
FILLV:
	ld	r0, r5
	sub	r0, r4
	inc	r0, $1
	jr	le, FV9
	ldl	rr2, rr10
	add	r3, r4
	ldb	rh1, rl1
	bit	r3, $0
	jr	eq, FV2
	ldb	(rr2), rl1
	inc	r3, $1
	dec	r0, $1
	jr	eq, FV9
FV2:
	bit	r0, $0
	jr	eq, FV4
	ldl	rr4, rr2
	add	r5, r0
	dec	r5, $1
	ldb	(rr4), rl1
FV4:
	sra	r0, $1
	jr	eq, FV9
	ld	(rr2), r1
	ld	r1, r0
	dec	r1, $1
	jr	eq, FV9
/	the block move copies each word onto the next: a word fill
	ldl	rr4, rr2
	inc	r5, $2
	ldir	(rr4), (rr2), r1
FV9:
	ret	un

/	FILLT: rows r4..r5 of the column at rr10 get wtab_[y] (a word-
/	aligned row table, so column and table share byte parity).
/	Clobbers r0-r5.
FILLT:
	ld	r0, r5
	sub	r0, r4
	inc	r0, $1
	jr	le, FT9
	push	(rr14), r6
	ldl	rr2, rr10
	add	r3, r4
	ld	r1, r4
	ldl	rr4, wtab_
	add	r5, r1
	bit	r3, $0
	jr	eq, FT2
	ldb	rl1, (rr4)
	inc	r5, $1
	ldb	(rr2), rl1
	inc	r3, $1
	dec	r0, $1
	jr	eq, FT8
FT2:
	ld	r6, r0
	sra	r6, $1
	jr	eq, FT3
	ldir	(rr2), (rr4), r6
FT3:
	bit	r0, $0
	jr	eq, FT8
	ldb	rl1, (rr4)
	ldb	(rr2), rl1
FT8:
	pop	r6, (rr14)
FT9:
	ret	un

/	lstep(q1, q2, dxw) = ((q2 - q1) << 8) / dxw and ldv(n, d) = n / d,
/	longs, d > 0 (C references in crrend.c under HOST). The 32/16 DIV
/	when the quotient fits in 16 bits, else the 64/32 DIVL; both
/	truncate toward zero as C does.
	.globl	lstep_
lstep_:
	ldl	rr2, rr14(8)
	ldl	rr4, rr14(4)
	subl	rr2, rr4
	slal	rr2, $8
	ldl	rr4, rr14(12)
	jr	un, LDV
	.globl	ldv_
ldv_:
	ldl	rr2, rr14(4)
	ldl	rr4, rr14(8)
LDV:
	test	r4
	jr	ne, LD2
	test	r5
	jr	mi, LD2
	ldl	rr0, rr2
	test	r0
	jr	pl, LD1
	subl	rr0, rr0
	subl	rr0, rr2
LD1:
	sral	rr0, $15
	cpl	rr0, rr4
	jr	ge, LD2
	div	rr2, r5
	ld	r1, r3
	exts	rr0
	ret	un
LD2:
	extsl	rq0
	divl	rr0, rr4
	ldl	rr0, rr2
	ret	un

/	rinit(): every column's window open, rows 0..vh-1.
	.globl	rinit_
rinit_:
	ld	r0, vw_
	ldl	rr2, $ytop_
	ldl	rr4, $ybot_
	ld	r1, vh_
	dec	r1, $1
RI1:
	clr	(rr2)
	ld	(rr4), r1
	inc	r3, $2
	inc	r5, $2
	dec	r0, $1
	jr	ne, RI1
	ret	un

/	rfin(): columns still open after the walls (a visit cap hit) go
/	black.
	.globl	rfin_
rfin_:
	dec	r15, $12
	ldm	(rr14), r6, $6
	ld	r7, vw_
	ldl	rr10, scr_
	clr	r8
RF1:
	ld	r4, ytop_(r8)
	ld	r5, ybot_(r8)
	cp	r4, r5
	jr	gt, RF2
	clr	r1
	calr	FILLV
RF2:
	add	r11, $80
	inc	r8, $2
	dec	r7, $1
	jr	ne, RF1
	ldm	r6, (rr14), $6
	inc	r15, $12
	ret	un

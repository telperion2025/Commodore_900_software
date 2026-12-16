/	crblit.s - Cold Relay's inner loops in Z8001 segmented assembly for
/	Coherent 0.7.3 as. Calling convention as cc emits it: word and long
/	arguments on the stack above the 4-byte return address; r0-r5 are
/	free, r6/r7 are saved here. The C reference versions of all three
/	are in crrend.c and crplat.c under HOST.
/
/	The shade buffer scr_ is column-major: column x starts at x * 80.
/	(v >> 8) of an 8.8 long that fits 16 bits after the shift is taken
/	as two byte moves, ldb rl1, rh1 / ldb rh1, rl0 (8 cycles), not
/	sral rr0, $8 (37 cycles).

	.shri

/	dline(s, o, n): one logical row of the view to four output rows,
/	n passes of two pixel pairs (n = view width / 4).
/	  s: scr_ + row (logical pixel (x, row) is at s + x * 80)
/	  o: four output rows at pitch 128 (64 bytes each, word aligned)
/	Each pixel pair (a, b) makes k = a * 256 + b, and comb_[k + 17 * r] (four
/	4113-byte tables, crplat.c) is the dithered output byte for row r.
/	Two pairs per pass, one word store per output row. Most passes
/	repeat the last one's pairs (a floor row, a wall's flat shade), so
/	each pair's four table reads happen only when that pair changes.
/	  rr2 source, rr12 output, r11 count, r4 pair being built,
/	  r8/r4 this pass's pairs, r10/r5 the last pass's, r0 r1 r6 r7 out
	.globl	dline_
dline_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	ldl	rr2, rr14(20)
	ldl	rr12, rr14(24)
	ld	r11, rr14(28)
	calr	DLC
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

/	dframe(s, o, n, rows): the whole view, one group of four columns
/	at a time, top to bottom: down a column a wall keeps its shades,
/	so far more passes reuse the last pass's pixel pairs than along a
/	row. s and o step one group (320 bytes, 2 output bytes) per group.
	.globl	dframe_
dframe_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	ld	r9, rr14(28)
DF1:
	ldl	rr2, rr14(20)
	ldl	rr12, rr14(24)
	ld	r11, rr14(30)
	calr	DCC
	ldl	rr2, rr14(20)
	add	r3, $320
	ldl	rr14(20), rr2
	ldl	rr2, rr14(24)
	inc	r3, $2
	ldl	rr14(24), rr2
	dec	r9, $1
	jr	ne, DF1
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

/	dframh(s, o, n, rows): the HD build's view (crplat.c, CRHD): columns
/	half as wide, so four columns make an output byte and a group of
/	eight a word. Down each group: two four-column keys a logical row
/	(rr4), and only when a key changes from the row above its four
/	output bytes, each a high-nibble read (comb_ + 17 * r) ORed with a
/	low-nibble one (comb_ + 68 + 17 * r). s steps 640 bytes a group, o
/	2. dhend_: the source offset where the group's column ends.
	.globl	dframh_
dframh_:
	dec	r15, $16
	ldm	(rr14), r6, $8
DH1:
	ldl	rr2, rr14(20)
	ldl	rr12, rr14(24)
	ld	r0, r3
	ld	r1, rr14(30)
	add	r0, r1
	ld	dhend_, r0
	calr	HCC
	ldl	rr2, rr14(20)
	add	r3, $640
	ldl	rr14(20), rr2
	ldl	rr2, rr14(24)
	inc	r3, $2
	ldl	rr14(24), rr2
	ld	r0, rr14(28)
	dec	r0, $1
	ld	rr14(28), r0
	jr	ne, DH1
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

/	HCC: one eight-column group, top to bottom: rr2 source, rr12
/	output; rr8 and rr10 the last row's keys (none to start).
HCC:
	clr	r8
	com	r8
	ld	r9, r8
	ldl	rr10, rr8
H1:
	ldb	rh4, rr2(0)
	ldb	rl4, rr2(80)
	ldb	rh5, rr2(160)
	ldb	rl5, rr2(240)
	cpl	rr4, rr8
	jr	eq, H2
	ldl	rr8, rr4
	ldb	rh0, comb_(r4)
	orb	rh0, comb_+68(r5)
	ldb	rh1, comb_+17(r4)
	orb	rh1, comb_+85(r5)
	ldb	rh6, comb_+34(r4)
	orb	rh6, comb_+102(r5)
	ldb	rh7, comb_+51(r4)
	orb	rh7, comb_+119(r5)
H2:
	ldb	rh4, rr2(320)
	ldb	rl4, rr2(400)
	ldb	rh5, rr2(480)
	ldb	rl5, rr2(560)
	cpl	rr4, rr10
	jr	eq, H3
	ldl	rr10, rr4
	ldb	rl0, comb_(r4)
	orb	rl0, comb_+68(r5)
	ldb	rl1, comb_+17(r4)
	orb	rl1, comb_+85(r5)
	ldb	rl6, comb_+34(r4)
	orb	rl6, comb_+102(r5)
	ldb	rl7, comb_+51(r4)
	orb	rl7, comb_+119(r5)
H3:
	ld	rr12(0), r0
	ld	rr12(128), r1
	ld	rr12(256), r6
	ld	rr12(384), r7
	inc	r3, $1
	add	r13, $512
	cp	r3, dhend_
	jr	ne, H1
	ret	un

/	DCC: DLC down a column group: rr2 source (column x, row 0), rr12
/	output, r11 rows (even); each pass two logical rows, so eight
/	output rows, with fixed offsets and one pointer step a pass.
DCC:
	clr	r10
	com	r10
	ld	r5, r10
	sra	r11, $1
D1:
	ldb	rh4, rr2(0)
	ldb	rl4, rr2(80)
	ld	r8, r4
	ldb	rh4, rr2(160)
	ldb	rl4, rr2(240)
	cp	r8, r10
	jr	eq, D2A
	ld	r10, r8
	ldb	rh0, comb_(r8)
	ldb	rh1, comb_+17(r8)
	ldb	rh6, comb_+34(r8)
	ldb	rh7, comb_+51(r8)
D2A:
	cp	r4, r5
	jr	eq, D2B
	ld	r5, r4
	ldb	rl0, comb_(r4)
	ldb	rl1, comb_+17(r4)
	ldb	rl6, comb_+34(r4)
	ldb	rl7, comb_+51(r4)
D2B:
	ld	rr12(0), r0
	ld	rr12(128), r1
	ld	rr12(256), r6
	ld	rr12(384), r7
	ldb	rh4, rr2(1)
	ldb	rl4, rr2(81)
	ld	r8, r4
	ldb	rh4, rr2(161)
	ldb	rl4, rr2(241)
	cp	r8, r10
	jr	eq, D3A
	ld	r10, r8
	ldb	rh0, comb_(r8)
	ldb	rh1, comb_+17(r8)
	ldb	rh6, comb_+34(r8)
	ldb	rh7, comb_+51(r8)
D3A:
	cp	r4, r5
	jr	eq, D3B
	ld	r5, r4
	ldb	rl0, comb_(r4)
	ldb	rl1, comb_+17(r4)
	ldb	rl6, comb_+34(r4)
	ldb	rl7, comb_+51(r4)
D3B:
	ld	rr12(512), r0
	ld	rr12(640), r1
	ld	rr12(768), r6
	ld	rr12(896), r7
	inc	r3, $2
	add	r13, $1024
	dec	r11, $1
	jr	ne, D1
	ret	un

/	DLC: the dline loop; rr2 source, rr12 output, r11 passes.
/	Clobbers r0, r1, r4-r8, r10-r13, rr2.
DLC:
	clr	r10
	com	r10
	ld	r5, r10
L1:
	ldb	rh4, (rr2)
	ldb	rl4, rr2(80)
	ld	r8, r4
	ldb	rh4, rr2(160)
	ldb	rl4, rr2(240)
	add	r3, $320
	cp	r8, r10
	jr	eq, L2
	ld	r10, r8
	ldb	rh0, comb_(r8)
	ldb	rh1, comb_+17(r8)
	ldb	rh6, comb_+34(r8)
	ldb	rh7, comb_+51(r8)
L2:
	cp	r4, r5
	jr	eq, L3
	ld	r5, r4
	ldb	rl0, comb_(r4)
	ldb	rl1, comb_+17(r4)
	ldb	rl6, comb_+34(r4)
	ldb	rl7, comb_+51(r4)
L3:
	ld	(rr12), r0
	ld	rr12(128), r1
	ld	rr12(256), r6
	ld	rr12(384), r7
	inc	r13, $2
	dec	r11, $1
	jr	ne, L1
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
/	Registers: r13 x, r12 shade, rr10 column base (scr_ + x * 80),
/	r9/r8 window top/bottom (later the portal's opening), r7 cy, r6 fy.
	.globl	wcol_
wcol_:
	sub	r15, $16
	ldm	(rr14), r6, $8
	ld	r13, wca_
	clr	wnbv_
/	what this wall steps per column besides yc, yf, 1/z: bit 0 the
/	portal's edges, 1 u/z (panels), 2 and 3 the trim lines
	clr	r0
	test	wn_
	jr	mi, WF1
	or	r0, $1
WF1:
	test	wpmsk_
	jr	eq, WF2
	or	r0, $2
WF2:
	test	wtle_
	jr	eq, WF3
	or	r0, $4
WF3:
	test	wthe_
	jr	eq, WF4
	or	r0, $8
WF4:
/	bits 4 and 5: the ceiling or floor table is the one rinit_ laid
/	down (pfc_, pff_ above and below the horizon), so a fill on its
/	side of the horizon would change nothing
	ldl	rr2, wtabc_
	cpl	rr2, pfc_
	jr	ne, WF5
	or	r0, $16
WF5:
	ldl	rr2, wtabf_
	cpl	rr2, pff_
	jr	ne, WF6
	or	r0, $32
WF6:
	ld	wcf_, r0
/	pass 1: step every 8.8 value this wall uses across wca..wcb in
/	registers, storing (v >> 8) per column (SW; SWL keeps wuz whole):
/	the column loop then reads one word where it used to load, shift
/	and step three to seven longs in memory
	ldl	rr0, wyc_
	ldl	rr2, wycs_
	ldl	rr6, $wcy_
	calr	SW
	ldl	rr0, wyf_
	ldl	rr2, wyfs_
	ldl	rr6, $wfy_
	calr	SW
	ldl	rr0, wiz_
	ldl	rr2, wizs_
	ldl	rr6, $wizr_
	calr	SW
	bit	wcf_, $0
	jr	eq, P1A
	ldl	rr0, wnyc_
	ldl	rr2, wnycs_
	ldl	rr6, $wncy_
	calr	SW
	ldl	rr0, wnyf_
	ldl	rr2, wnyfs_
	ldl	rr6, $wnfy_
	calr	SW
P1A:
	bit	wcf_, $1
	jr	eq, P1B
	ldl	rr0, wuz_
	ldl	rr2, wuzs_
	ldl	rr6, $wuzv_
	calr	SWL
P1B:
	bit	wcf_, $2
	jr	eq, P1C
	ldl	rr0, wtl_
	ldl	rr2, wtls_
	ldl	rr6, $wtly_
	calr	SW
P1C:
	bit	wcf_, $3
	jr	eq, P1D
	ldl	rr0, wth_
	ldl	rr2, wths_
	ldl	rr6, $wthy_
	calr	SW
P1D:
	ld	r1, r13
	sla	r1, $4
	ld	r0, r1
	sla	r1, $2
	add	r1, r0
	ldl	rr10, scr_
	add	r11, r1
C1:
	cp	r13, wcb_
	jp	gt, C99
	ld	r1, r13
	add	r1, r1
	ld	r9, ytop_(r1)
	ld	r8, ybot_(r1)
	cp	r9, r8
	jp	gt, CNEXT
	ld	r7, wcy_(r1)
	ld	r6, wfy_(r1)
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
	bit	wcf_, $4
	jr	eq, C1B
	cp	r5, hh_
	jr	lt, C2
C1B:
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
	bit	wcf_, $5
	jr	eq, C2B
	cp	r4, hh_
	jr	ge, C3
C2B:
	ldl	rr0, wtabf_
	ldl	wtab_, rr0
	calr	FILLT
/	clamp cy, fy to the window; r12 bit 8 / bit 9 records that the
/	top / bottom was clamped (no edge pixel there), the shade goes in
/	its low bits below
C3:
	clr	r12
	cp	r7, r9
	jr	ge, C3A
	ld	r7, r9
	or	r12, $256
C3A:
	cp	r6, r8
	jr	le, C3B
	ld	r6, r8
	or	r12, $512
C3B:
/	panel seam: u = (u/z) / (1/z) masked to its panel; a change from
/	the last visible column draws this column as an edge (shade 0, as
/	are the wall's end columns: an edge column needs no edge pixels,
/	and a wall that fades to 0 looks the same either way)
	test	wpmsk_
	jr	eq, PN9
	ld	r2, r13
	add	r2, r2
	ld	r4, wizr_(r2)
	add	r2, r2
	ldl	rr0, wuzv_(r2)
/	u only grows along a wall: once the next boundary wnb_ is known, a
/	multiply says whether u reached it, and only then the divide
	test	wnbv_
	jr	eq, SM1
	ld	r3, wnb_
	mult	rr2, r4
	cpl	rr0, rr2
	jr	lt, PN9
SM1:
	div	rr0, r4
	and	r1, wpmsk_
	ld	r0, r1
	sub	r0, wpmsk_
	ld	wnb_, r0
	ld	r0, wnbv_
	ld	r2, $1
	ld	wnbv_, r2
	cp	r1, wprev_
	ld	wprev_, r1
	jr	eq, PN9
	test	r0
	jr	ne, SH0
	cp	r13, wca_
	jr	ne, SH0
PN9:
	cp	r13, we1_
	jr	eq, SH0
	cp	r13, we2_
	jr	eq, SH0
/	wall shade (r12): light less the fade at this 1/z
	ld	r1, r13
	add	r1, r1
	ld	r1, wizr_(r1)
	sra	r1, $5
	cp	r1, $255
	jr	le, SH1
	ld	r1, $255
SH1:
	ldb	rl0, fogtab_(r1)
	extsb	r0
	ld	r1, wlt_
	sub	r1, r0
	jr	ge, SH2
SH0:
	clr	r1
SH2:
	cp	r1, $16
	jr	le, SH3
	ld	r1, $16
SH3:
	or	r12, r1
	test	wn_
	jp	pl, CPORT
/	solid wall: cy..fy, black edge pixels top and bottom
	cp	r7, r6
	jp	gt, CS2
	ld	r4, r7
	ld	r5, r6
	ld	r1, r12
	calr	FILLV
	ld	r0, r12
	and	r0, $31
	jp	eq, CS2
	bit	r12, $8
	jr	ne, CS1
	ldl	rr2, rr10
	add	r3, r7
	clrb	(rr2)
CS1:
	bit	r12, $9
	jr	ne, CS1B
	ldl	rr2, rr10
	add	r3, r6
	clrb	(rr2)
CS1B:
/	trim lines, where they cross this column's wall span
	test	wtle_
	jr	eq, TR1
	ld	r1, r13
	add	r1, r1
	ld	r1, wtly_(r1)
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
	ld	r1, r13
	add	r1, r1
	ld	r1, wthy_(r1)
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
	ld	r1, r13
	add	r1, r1
	ld	r9, wncy_(r1)
	ld	r8, wnfy_(r1)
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
	ld	r1, r12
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
	ld	r1, r12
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
	inc	r13, $1
	add	r11, $80
	jp	un, C1
C99:
	ldm	r6, (rr14), $8
	add	r15, $16
	ret	un

/	SW: (v >> 8) of the 8.8 long rr0, stepping by rr2, into the words
/	at rr6 + wca * 2 .. for columns wca..wcb (the high byte of the low
/	word and the low byte of the high word). SWL: the long itself, at
/	rr6 + wca * 4. Clobber r0-r7.
SW:
	ld	r5, wca_
	add	r5, r5
	add	r7, r5
	ld	r4, wcb_
	sub	r4, wca_
	inc	r4, $1
/	two columns a pass (an odd count does one first)
	bit	r4, $0
	jr	eq, SW0
	ldb	(rr6), rl0
	ldb	rr6(1), rh1
	addl	rr0, rr2
	inc	r7, $2
	dec	r4, $1
	jr	eq, SW9
SW0:
	sra	r4, $1
SW1:
	ldb	(rr6), rl0
	ldb	rr6(1), rh1
	addl	rr0, rr2
	ldb	rr6(2), rl0
	ldb	rr6(3), rh1
	addl	rr0, rr2
	inc	r7, $4
	dec	r4, $1
	jr	ne, SW1
SW9:
	ret	un
SWL:
	ld	r5, wca_
	add	r5, r5
	add	r5, r5
	add	r7, r5
	ld	r4, wcb_
	sub	r4, wca_
	inc	r4, $1
SWL1:
	ldl	(rr6), rr0
	addl	rr0, rr2
	inc	r7, $4
	dec	r4, $1
	jr	ne, SWL1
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
/	|n| >> 15 < d, without the 15-place shift: below 2^30, |n| << 1
/	has |n| >> 15 in its high word (and from 2^30 up it is >= d)
	cp	r0, $16384
	jr	ge, LD2
	slal	rr0, $1
	cp	r0, r5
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

/	smul(a, b): the 32-bit product of two ints, one MULT (the C
/	compiler takes a long multiply for (long)a * b).
	.globl	smul_
smul_:
	ld	r1, rr14(4)
	ld	r3, rr14(6)
	mult	rr0, r3
	ret	un

/	sprrun(): the picture columns spxa_..spxb_ from the parameter block
/	in crthing.c (the C reference). Per column: rows clipped to spy0_..
/	spy1_-1 and spt_[x]..spb_[x], texel column (spu_ >> 8, at most
/	spw_-1) * sph_, v from (ya - spy0_) * spvs_. Per pixel col[v >> 8]:
/	0 see-through, 1 black, else shade + 1 moved by spadj_ within 0..16.
/	  r10 x, rr8 the column in scr_; pixels: r0 count, r1 texel (rh1
/	  stays 0), r2:r3 col (r12 = r2), r4 v, r5 vs, rr6 p, r11 drawn
	.globl	sprrun_
sprrun_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	clr	sphit_
	ld	r10, spxa_
	ld	r1, r10
	sla	r1, $4
	ld	r0, r1
	sla	r1, $2
	add	r1, r0
	ldl	rr8, scr_
	add	r9, r1
SR1:
	cp	r10, spxb_
	jp	gt, SR9
	ld	r4, spy0_
	ld	r5, spy1_
	ldl	rr12, spt_
	testl	rr12
	jr	eq, SR2
	ld	r1, r10
	add	r1, r1
	add	r13, r1
	ld	r0, (rr12)
	cp	r0, r4
	jr	le, SR3
	ld	r4, r0
SR3:
	ldl	rr12, spb_
	add	r13, r1
	ld	r0, (rr12)
	inc	r0, $1
	cp	r0, r5
	jr	ge, SR2
	ld	r5, r0
SR2:
	sub	r5, r4
	jp	le, SRN
	ld	r1, spu_
	ldb	rl1, rh1
	clrb	rh1
	cp	r1, spw_
	jr	lt, SR4
	ld	r1, spw_
	dec	r1, $1
SR4:
	mult	rr0, sph_
	ldl	rr2, spd_
	add	r3, r1
	ld	r0, r5
	ldl	rr6, rr8
	add	r7, r4
	sub	r4, spy0_
	ld	r13, r4
	mult	rr12, spvs_
	ld	r4, r13
	ld	r5, spvs_
	ld	r12, r2
	clr	r11
	clr	r1
SP1:
	ldb	rl1, rh4
	ld	r13, r3
	add	r13, r1
	ldb	rl1, (rr12)
	testb	rl1
	jr	eq, SP2
	inc	r11, $1
	dec	r1, $1
	jr	eq, SP3
	add	r1, spadj_
	jr	pl, SP4
	clr	r1
	jr	un, SP3
SP4:
	cp	r1, $16
	jr	le, SP3
	ld	r1, $16
SP3:
	ldb	(rr6), rl1
SP2:
	inc	r7, $1
	add	r4, r5
	dec	r0, $1
	jr	ne, SP1
	test	r11
	jr	eq, SRN
	cp	r10, hw_
	jr	ne, SRN
	ld	r0, $1
	ld	sphit_, r0
SRN:
	ld	r1, spu_
	add	r1, spus_
	ld	spu_, r1
	inc	r10, $1
	add	r9, $80
	jp	un, SR1
SR9:
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

/	snap(s, xa, xb): keep the window of this sector visit (crthing.c,
/	the C reference): ytop_/ybot_ over xa..xb into row snn_ of snt_ and
/	snb_ (VW ints a row: 128, or 256 when vsh_ is 1) by block moves,
/	at most 6 visits.
	.globl	snap_
snap_:
	dec	r15, $8
	ldm	(rr14), r6, $4
	ld	r0, snn_
	cp	r0, $6
	jr	ge, SNX
	ld	r1, r0
	add	r1, r1
	ld	r2, rr14(12)
	ld	snsec_(r1), r2
	ld	r6, rr14(14)
	ld	snxa_(r1), r6
	ld	r7, rr14(16)
	ld	snxb_(r1), r7
	inc	r0, $1
	ld	snn_, r0
	dec	r0, $1
	sla	r0, $8
	ld	r2, vsh_
	test	r2
	jr	eq, SN1
	add	r0, r0
SN1:
	ld	r8, r6
	add	r8, r8
	add	r0, r8
	sub	r7, r6
	inc	r7, $1
	ld	r9, r7
	ldl	rr2, $ytop_
	add	r3, r8
	ldl	rr4, $snt_
	add	r5, r0
	ldir	(rr4), (rr2), r7
	ld	r7, r9
	ldl	rr2, $ybot_
	add	r3, r8
	ldl	rr4, $snb_
	add	r5, r0
	ldir	(rr4), (rr2), r7
SNX:
	ldm	r6, (rr14), $4
	inc	r15, $8
	ret	un

/	rinit(): every column's window open, rows 0..vh-1, and every
/	column starts as the flats template pfcol_ (vh bytes). The copy
/	goes ten words at a time through r0-r9 with LDM (3 cycles a word,
/	where LDIR takes 9): each 20-byte slice of the template is loaded
/	once and stored down every column. vh is a multiple of 10 but not
/	always of 20, so the last slice starts at vh - 20 and may overlap.
/	  r12 slice offset, r13 columns left, rr10 store address
	.globl	rinit_
rinit_:
	dec	r15, $16
	ldm	(rr14), r6, $8
/	ytop_ all 0 and ybot_ all vh - 1: the first word set, then a
/	block move copies each word onto the next
	ldl	rr2, $ytop_
	clr	(rr2)
	ldl	rr4, rr2
	inc	r5, $2
	ld	r1, vw_
	dec	r1, $1
	ldir	(rr4), (rr2), r1
	ldl	rr2, $ybot_
	ld	r0, vh_
	dec	r0, $1
	ld	(rr2), r0
	ldl	rr4, rr2
	inc	r5, $2
	ld	r1, vw_
	dec	r1, $1
	ldir	(rr4), (rr2), r1
	clr	r12
RI2:
	ld	r13, vh_
	sub	r13, $20
	cp	r12, r13
	jr	le, RI3
	ld	r12, r13
RI3:
	ldl	rr10, $pfcol_
	add	r11, r12
	ldm	r0, (rr10), $10
	ldl	rr10, scr_
	add	r11, r12
	ld	r13, vw_
	sra	r13, $2
/	four columns a pass (every view width is a multiple of 16)
RI4:
	ldm	(rr10), r0, $10
	add	r11, $80
	ldm	(rr10), r0, $10
	add	r11, $80
	ldm	(rr10), r0, $10
	add	r11, $80
	ldm	(rr10), r0, $10
	add	r11, $80
	dec	r13, $1
	jr	ne, RI4
	ld	r13, vh_
	sub	r13, $20
	cp	r12, r13
	jr	ge, RI9
	add	r12, $20
	jr	un, RI2
RI9:
	ldm	r6, (rr14), $8
	inc	r15, $16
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

/	wall(s, w, wxa, wxb, qtail): one wall seen from sector s, clipped
/	to columns wxa..wxb: project it, set wcol's parameter block, draw,
/	and queue the sector behind a portal. The C reference is wall() in
/	crrend.c (HOST); the two must draw the same pixels.
/	  r13 s*2, r12 w*2, r10/r11 the ends' vertex*2 then xa/xb,
/	  r8/r9 the ends' 1/z scales (16 bits), r6/r7 sx1/sx2, r6 n*2.
/	  Arguments above the saved r6-r13: s 20, w 22, wxa 24, wxb 26,
/	  qtail 28.
	.globl	wall_
wall_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	ld	r13, rr14(20)
	add	r13, r13
	ld	r12, rr14(22)
	add	r12, r12
	ld	r10, wv1_(r12)
	add	r10, r10
	ld	r11, wv2_(r12)
	add	r11, r11
/	back face: (px - ax)(by - ay) - (py - ay)(bx - ax) <= 0
	ld	r1, px_
	sub	r1, vx_(r10)
	ld	r3, vy_(r11)
	sub	r3, vy_(r10)
	mult	rr0, r3
	ld	r3, py_
	sub	r3, vy_(r10)
	ld	r5, vx_(r11)
	sub	r5, vx_(r10)
	mult	rr2, r5
	subl	rr0, rr2
	cpl	rr0, $0
	jp	le, WRET
/	view space, through the per-frame vertex cache
	ld	r5, r10
	calr	VXF
	ld	r5, r11
	calr	VXF
	ld	r1, r10
	add	r1, r1
	ldl	rr2, vtz_(r1)
	ldl	tz1_, rr2
	ldl	rr2, vtx_(r1)
	ldl	tx1_, rr2
	ld	r1, r11
	add	r1, r1
	ldl	rr2, vtz_(r1)
	ldl	tz2_, rr2
	ldl	rr2, vtx_(r1)
	ldl	tx2_, rr2
/	near clip: both ends in front is the common case, both behind
/	(nothing to draw) the next; else C's nclip
	ldl	rr0, tz1_
	cpl	rr0, $8
	jr	ge, NC0
	ldl	rr0, tz2_
	cpl	rr0, $8
	jp	lt, WRET
	jr	un, NC1
NC0:
	ldl	rr0, tz2_
	cpl	rr0, $8
	jr	lt, NC1
	subl	rr0, rr0
	ldl	u1_, rr0
	ld	r1, wlen_(r12)
	exts	rr0
	ldl	u2_, rr0
	jr	un, NC2
NC1:
	ld	r1, wlen_(r12)
	push	(rr14), r1
	calr	nclip_
	inc	r15, $2
	test	r1
	jp	eq, WRET
NC2:
/	1/z scales: r = (foc << 12) / z, at most 32767
	ldl	rr2, foc_
	slal	rr2, $12
	ldl	rr4, tz1_
	calr	LDV
	calr	RCAP
	ld	r8, r1
	ldl	rr2, foc_
	slal	rr2, $12
	ldl	rr4, tz2_
	calr	LDV
	calr	RCAP
	ld	r9, r1
/	screen columns of the ends
	ldl	rr2, tx1_
	ld	r5, r8
	calr	MLR
	calr	SXS
	calr	LCL
	ld	r6, r3
	add	r6, hw_
	ldl	rr2, tx2_
	ld	r5, r9
	calr	MLR
	calr	SXS
	calr	LCL
	ld	r7, r3
	add	r7, hw_
	cp	r6, r7
	jp	ge, WRET
	ld	r10, rr14(24)
	cp	r6, r10
	jr	lt, XA1
	ld	r10, r6
XA1:
	ld	r11, r7
	dec	r11, $1
	ld	r0, rr14(26)
	cp	r11, r0
	jr	le, XB1
	ld	r11, r0
XB1:
	cp	r10, r11
	jp	gt, WRET
	ld	r0, r6
	calr	WEDG
	ld	we1_, r0
	ld	r0, r7
	dec	r0, $1
	calr	WEDG
	ld	we2_, r0
	ld	r0, r7
	sub	r0, r6
	ld	wdx_, r0
	ld	r0, r10
	sub	r0, r6
	ld	wt_, r0
/	ceiling and floor edges
	ld	r1, sceil_(r13)
	sub	r1, pz_
	calr	EDGE
	ldl	wyc_, rr2
	ldl	rr2, wst_
	ldl	wycs_, rr2
	ld	r1, sfloor_(r13)
	sub	r1, pz_
	calr	EDGE
	ldl	wyf_, rr2
	ldl	rr2, wst_
	ldl	wyfs_, rr2
/	1/z: iz = r1 << 6, step ((r2 >> 2) - (r1 >> 2)) << 8 / dxw
	ld	r3, r9
	sra	r3, $2
	ld	r1, r8
	sra	r1, $2
	sub	r3, r1
	exts	rr2
	ldb	rl2, rh3
	ldb	rh3, rl3
	clrb	rl3
	ld	r5, wdx_
	clr	r4
	calr	LDV
	ldl	wizs_, rr0
	ldl	rr2, rr0
	calr	MLT
	ld	r5, r8
	exts	rr4
	slal	rr4, $6
	addl	rr2, rr4
	ldl	wiz_, rr2
/	the portal's edges, or none
	ld	r0, wnext_(r12)
	ld	wn_, r0
	test	r0
	jr	mi, NP
	add	r0, r0
	ld	r6, r0
	ld	r1, sceil_(r6)
	sub	r1, pz_
	calr	EDGE
	ldl	wnyc_, rr2
	ldl	rr2, wst_
	ldl	wnycs_, rr2
	ld	r1, sfloor_(r6)
	sub	r1, pz_
	calr	EDGE
	ldl	wnyf_, rr2
	ldl	rr2, wst_
	ldl	wnyfs_, rr2
	jr	un, NP9
NP:
	subl	rr2, rr2
	ldl	wnyc_, rr2
	ldl	wnycs_, rr2
	ldl	wnyf_, rr2
	ldl	wnyfs_, rr2
NP9:
	ld	r0, slight_(r13)
	add	r0, wtone_(r12)
	ld	wlt_, r0
/	panel seams: u/z = (u << 2) * (r >> 2), linear in screen x
	ld	r0, spanel_(r13)
	sla	r0, $2
	neg	r0
	ld	wpmsk_, r0
	test	r0
	jp	eq, PNX
	ldl	rr2, u1_
	slal	rr2, $2
	ld	r5, r8
	sra	r5, $2
	calr	MLR
	ldl	wp1_, rr2
	ldl	rr2, u2_
	slal	rr2, $2
	ld	r5, r9
	sra	r5, $2
	calr	MLR
	ldl	rr4, wp1_
	subl	rr2, rr4
	ld	r5, wdx_
	clr	r4
	calr	LDV
	ldl	wuzs_, rr0
	ldl	rr2, rr0
	calr	MLT
	ldl	rr4, wp1_
	addl	rr2, rr4
	ldl	wuz_, rr2
PNX:
/	trim lines on solid walls: above the floor, below the ceiling
	clr	wtle_
	ld	r0, strl_(r13)
	test	r0
	jr	eq, TL9
	ld	r1, wn_
	test	r1
	jr	pl, TL9
	ld	r1, sfloor_(r13)
	add	r1, r0
	sub	r1, pz_
	calr	EDGE
	ldl	wtl_, rr2
	ldl	rr2, wst_
	ldl	wtls_, rr2
	ld	r0, $1
	ld	wtle_, r0
TL9:
	clr	wthe_
	ld	r0, strh_(r13)
	test	r0
	jr	eq, TH9
	ld	r1, wn_
	test	r1
	jr	pl, TH9
	ld	r1, sceil_(r13)
	sub	r1, r0
	sub	r1, pz_
	calr	EDGE
	ldl	wth_, rr2
	ldl	rr2, wst_
	ldl	wths_, rr2
	ld	r0, $1
	ld	wthe_, r0
TH9:
	ld	wca_, r10
	ld	wcb_, r11
	test	wdbgon_
	jr	eq, WD1
	calr	wdbg_
WD1:
	calr	wcol_
/	queue the sector behind a portal
	ld	r0, wn_
	test	r0
	jr	mi, WRET
	ldl	rr2, rr14(28)
	ld	r1, (rr2)
	cp	r1, $32
	jr	ge, WQF
	ld	r4, r1
	inc	r4, $1
	ld	(rr2), r4
	add	r1, r1
	ld	qsec_(r1), r0
	ld	qxa_(r1), r10
	ld	qxb_(r1), r11
	jr	un, WRET
/	queue full: this portal's columns stay open, rfin_ must close them
WQF:
	ld	r0, $1
	ld	qdrop_, r0
WRET:
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

/	VXF: vertex r5 (index * 2) into view space once per frame (vfr_,
/	fno_, vtz_, vtx_ in crrend.c). Clobbers r1-r4, r6, r7.
VXF:
	ld	r1, vfr_(r5)
	cp	r1, fno_
	jr	eq, VX9
	ld	r1, fno_
	ld	vfr_(r5), r1
	ld	r6, vx_(r5)
	sub	r6, px_
	ld	r7, vy_(r5)
	sub	r7, py_
	ld	r4, r5
	add	r4, r4
	ld	r3, r6
	mult	rr2, vcs_+2
	ld	r1, r7
	mult	rr0, vsn_+2
	addl	rr2, rr0
	slal	rr2, $2
	ld	r3, r2
	exts	rr2
	ldl	vtz_(r4), rr2
	ld	r3, r6
	mult	rr2, vsn_+2
	ld	r1, r7
	mult	rr0, vcs_+2
	subl	rr2, rr0
	slal	rr2, $2
	ld	r3, r2
	exts	rr2
	ldl	vtx_(r4), rr2
VX9:
	ret	un

/	RCAP: r1 = min(rr0, 32767)
RCAP:
	cpl	rr0, $32767
	jr	le, RC9
	ld	r1, $32767
RC9:
	ret	un

/	WEDG: r0 = x if 0 <= x < vw, else -1
WEDG:
	test	r0
	jr	mi, WE1
	cp	r0, vw_
	jr	lt, WE9
WE1:
	clr	r0
	dec	r0, $1
WE9:
	ret	un

/	EDGE: a height z (r1) across the wall: rr2 = its row at column xa
/	(8.8), wst_ = the step per column. Clobbers r0-r5.
EDGE:
	ld	wz_, r1
	ld	r5, r8
	calr	PROJ
	ldl	wp1_, rr2
	ld	r1, wz_
	ld	r5, r9
	calr	PROJ
	ldl	rr4, wp1_
	subl	rr2, rr4
/	(both PROJ results fit 16 bits, so << 8 is byte moves)
	ldb	rl2, rh3
	ldb	rh3, rl3
	clrb	rl3
	ld	r5, wdx_
	clr	r4
	calr	LDV
	ldl	wst_, rr0
	ldl	rr2, rr0
	calr	MLT
	ldl	rr4, wp1_
	ldb	rl4, rh5
	ldb	rh5, rl5
	clrb	rl5
	addl	rr2, rr4
	ret	un

/	MLT: rr2 = rr2 * wt_ (0 when wt_ is 0). Clobbers r0-r5.
MLT:
	ld	r5, wt_
	test	r5
	jr	ne, MLR
	subl	rr2, rr2
	ret	un

/	MLR: rr2 = rr2 * r5 (r5 signed 16 bits): MULT when rr2 fits 16
/	bits, else MULTL. Clobbers r0, r1, r4.
MLR:
	ld	r1, r3
	exts	rr0
	cp	r0, r2
	jr	ne, ML2
	mult	rr0, r5
	ldl	rr2, rr0
	ret	un
ML2:
	exts	rr4
	multl	rq0, rq4
	ret	un

/	PROJ: rr2 = lclamp(hh - ((z * r) >> 12)), z in r1, r in r5.
/	|z| < 2048 and r < 32768, so the product shifted left 4 leaves the
/	>> 12 in r0, and hh less it is far inside the clamp.
PROJ:
	mult	rr0, r5
	slal	rr0, $4
	ld	r3, hh_
	sub	r3, r0
	exts	rr2
	ret	un

/	SXS: a screen x from (x * r) in rr2: >> 12, or >> 11 in the HD
/	build (vsh_ 1, columns half as wide). Clobbers r5.
SXS:
	sral	rr2, $11
	ld	r5, vsh_
	test	r5
	jr	ne, SXS1
	sral	rr2, $1
SXS1:
	ret	un

/	LCL: rr2 clamped to -16000..16000. Clobber r0, r1.
LCL:
	cpl	rr2, $16000
	jr	le, LC1
	ldl	rr2, $16000
	ret	un
LC1:
	ldl	rr0, rr2
	addl	rr0, $16000
	jr	pl, LC2
	subl	rr2, rr2
	subl	rr2, $16000
LC2:
	ret	un

/	rloop(): the portal walk (C reference in crrend.c): each queued
/	sector's walls in its column range, at most 48 visits (MAXVIS).
/	  r6 head, r7 visits, r8 head*2, r9 s, r11 wall, r12 walls left
	.globl	rloop_
rloop_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	clr	r6
	clr	r7
RL1:
	cp	r6, qtl_
	jp	ge, RL9
	cp	r7, $48
	jp	ge, RL9
	ld	r8, r6
	add	r8, r8
	ld	r9, qsec_(r8)
/	the sector's ceiling and floor row tables: rowtabs_ (C) when
/	they need building, else lrow_[clamp(slight[s], 0, 16)] here
	test	lrowok_
	jr	ne, RT1
	push	(rr14), r9
	calr	rowtabs_
	inc	r15, $2
	jr	un, RT9
RT1:
	ld	r1, r9
	add	r1, r1
	ld	r1, slight_(r1)
	test	r1
	jr	pl, RT2
	clr	r1
RT2:
	cp	r1, $16
	jr	le, RT3
	ld	r1, $16
RT3:
	ld	r0, r1
	sla	r0, $7
	sla	r1, $5
	add	r1, r0
	ldl	rr2, $lrow_
	add	r3, r1
	ldl	wtabc_, rr2
	add	r3, $80
	ldl	wtabf_, rr2
RT9:
	ld	r10, r9
	add	r10, r10
/	a sector holding things: keep this visit's window (snap, crthing.c)
	ld	r0, shead_(r10)
	test	r0
	jr	mi, SN9
	push	(rr14), qxb_(r8)
	push	(rr14), qxa_(r8)
	push	(rr14), r9
	calr	snap_
	inc	r15, $6
SN9:
	ld	r11, swall0_(r10)
	ld	r12, snwall_(r10)
	test	r12
	jr	eq, RL3
RL2:
	ldl	rr0, $qtl_
	pushl	(rr14), rr0
	push	(rr14), qxb_(r8)
	push	(rr14), qxa_(r8)
	push	(rr14), r11
	push	(rr14), r9
	calr	wall_
	inc	r15, $12
	inc	r11, $1
	dec	r12, $1
	jr	ne, RL2
RL3:
	inc	r6, $1
	inc	r7, $1
	jp	un, RL1
RL9:
	ld	qhd_, r6
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

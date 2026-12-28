/ trade.s - Farhaul: the galaxy, markets, the docked screens and docking.
/
/ Each chart holds 64 systems made from a seed: a position, an economy,
/ a government, a tech level and a name built from two or three
/ syllables.  Prices follow the economy, with a little chance on top.

	.shri
	.globl	tinit, genchart, mkmarket, docked, dockchk, hypchk, sysname
	.globl	tclr, tstr, tch, tnum, tpad, tout, tfuel
	.globl	key_, gcls, gview, gline, gmode, gtext, gplot, rnd, objs
	.globl	cursys, selsys, fuel, credits, stslot, pspeed
	.globl	sysg, held, cargo, holdcap, eqflags, galjump, cload
	.globl	legal, kills, nmiss, fsave_, fload_

NSYS	= 64  / systems on a chart
NGOODS	= 12  / kinds of goods
HOLD	= 20  / tonnes the ship holds
MAXFUEL	= 70  / full tank, tenths of a light year

/ ------------------------------------------------------------------
/ text builder: a line is built in tbuf, then drawn with tout
tclr:
	clr	tbp
	clrb	tbuf
	ret

/ tch: append the character rl0
tch:
	ld	r1, tbp
	cp	r1, $126
	ret	uge
	ldb	tbuf(r1), rl0
	inc	r1, $1
	clrb	tbuf(r1)
	ld	tbp, r1
	ret

/ tstr: append the string at rr4 (clobbers r0, r1, r5)
tstr:
	ldb	rl0, (rr4)
	testb	rl0
	ret	z
	calr	tch
	inc	r5, $1
	jr	tstr

/ tpad: append spaces up to column r2
tpad:
	ld	r1, tbp
	cp	r1, r2
	ret	uge
	ldb	rl0, $32
	calr	tch
	jr	tpad

/ tnum: append the unsigned word r2 in decimal (clobbers r0-r3)
tnum:
	clr	r3
/ The digits come out last first, so put them on the stack and count them.
tn1:
	clr	r0
	ld	r1, r2
	div	rr0, $10
	ld	r2, r1
	add	r0, $48
	push	(rr14), r0
	inc	r3, $1
	test	r2
	jr	nz, tn1
tn2:
	pop	r0, (rr14)
	calr	tch
	djnz	r3, tn2
	ret

/ tlnum: append the unsigned long rr2 in decimal (clobbers r0-r7)
tlnum:
	clr	r7
/ divl leaves the quotient in rr2 and the remainder in rr0.
tl1:
	clr	r0
	clr	r1
	ldl	rr4, $10
	divl	rq0, rr4
	add	r1, $48
	push	(rr14), r1
	inc	r7, $1
	testl	rr2
	jr	nz, tl1
tl2:
	pop	r0, (rr14)
	calr	tch
	djnz	r7, tl2
	ret

/ tfuel: append r2 tenths as "n.n"
tfuel:
	clr	r0
	ld	r1, r2
	div	rr0, $10
	push	(rr14), r0
	ld	r2, r1
	calr	tnum
	ldb	rl0, $46
	calr	tch
	pop	r0, (rr14)
	add	r0, $48
	calr	tch
	ret

/ tout: draw tbuf at pixel row r0, byte column r1
tout:
	ldl	rr4, $tbuf
	jp	gtext

/ ------------------------------------------------------------------
/ grnd: the galaxy's own xorshift, so a chart is the same every time
grnd:
	ld	r0, gseed
	ld	r1, r0
	sll	r1, $7
	xor	r0, r1
	ld	r1, r0
	srl	r1, $9
	xor	r0, r1
	ld	r1, r0
	sll	r1, $8
	xor	r0, r1
	ld	gseed, r0
	ret

/ tinit: a new commander, docked at system 0 of chart 0
tinit:
	clr	chartno
	calr	genchart
	clr	cursys
	clr	selsys
	ldl	rr0, $100
	ldl	credits, rr0
	ld	fuel, $MAXFUEL
	clr	cargo
	ld	holdcap, $20
	clr	eqflags
	clr	note
	clr	note+2
	ld	r1, $NGOODS
	clr	r2
ti1:
	clrb	held(r2)
	inc	r2, $1
	djnz	r1, ti1
	ret

/ genchart: make the 64 systems of chart chartno
genchart:
	pushl	(rr14), rr8
	ld	r1, chartno
	/ A different seed for each chart number.
	mult	rr0, $0x3C91
	add	r1, $0x5A17
	ld	gseed, r1
	clr	r9
/ One system. The random bits give the position (x 0-255, y 0-127), then
/ economy (0-7, from industry to farming), government and tech level.
gn1:
	calr	grnd
	ldb	sysx(r9), rl0
	ldb	rl1, rh0
	andb	rl1, $127
	ldb	sysy(r9), rl1
	calr	grnd
	ld	r2, r0
	and	r2, $7
	ldb	syse(r9), rl2
	ld	r3, r0
	srl	r3, $3
	and	r3, $7
	ldb	sysg(r9), rl3
/ tech: 1-8 by chance, more where industry is
	ld	r3, r0
	srl	r3, $6
	and	r3, $7
	inc	r3, $1
	ld	r4, $7
	sub	r4, r2
	srl	r4, $1
	add	r3, r4
	ldb	syst(r9), rl3
/ name: two syllables, or three when bit 9 is set
	ld	r8, r0
	calr	grnd
	ld	r1, r9
	sll	r1, $2
	ld	r2, r0
	and	r2, $31
	ldb	sysn(r1), rl2
	ld	r2, r0
	srl	r2, $5
	and	r2, $31
	ldb	sysn+1(r1), rl2
	ld	r2, r0
	srl	r2, $10
	and	r2, $31
	bit	r8, $9
	jr	nz, gn2
	ld	r2, $0xFF
/ Each syllable is a number 0-31; 0xFF means there is no third one.
gn2:
	ldb	sysn+2(r1), rl2
	inc	r9, $1
	cp	r9, $NSYS
	jp	ult, gn1
	popl	rr8, (rr14)
	ret

/ sysname: append system r9's name (capitalised); keeps r9
sysname:
	ld	r2, r9
	sll	r2, $2
	ld	r3, $3
	clr	r6
/ A syllable is two letters in sylt. The first letter of the name is made a
/ capital by taking 32 from it.
sn1:
	ldb	rl4, sysn(r2)
	cpb	rl4, $0xFF
	ret	z
	ldb	rh4, $0
	sll	r4, $1
	ldb	rl0, sylt(r4)
	test	r6
	jr	nz, sn2
	subb	rl0, $32
sn2:
	push	(rr14), r4
	calr	tch
	pop	r4, (rr14)
	ldb	rl0, sylt+1(r4)
	calr	tch
	inc	r6, $1
	inc	r2, $1
	djnz	r3, sn1
	ret

/ sdist: distance in tenths of a light year from cursys to r9 -> r0
/ (chart units are 0.2 ly; max + 3/8 min is within 7% of the truth)
sdist:
	ld	r2, cursys
	ldb	rl0, sysx(r2)
	ldb	rh0, $0
	ldb	rl1, sysx(r9)
	ldb	rh1, $0
	sub	r0, r1
	jr	pl, sd1
	neg	r0
sd1:
	ldb	rl3, sysy(r2)
	ldb	rh3, $0
	ldb	rl1, sysy(r9)
	ldb	rh1, $0
	sub	r3, r1
	jr	pl, sd2
	neg	r3
sd2:
	cp	r0, r3
	jr	ge, sd3
	ex	r0, r3
/ r0 = the larger difference, r3 = the smaller: r0 + 3/8 r3, then doubled
/ to give tenths of a light year.
sd3:
	ld	r1, r3
	add	r3, r3
	add	r3, r1
	srl	r3, $3
	add	r0, r3
	add	r0, r0
	ret

/ ------------------------------------------------------------------
/ mkmarket: today's prices and stock at cursys
mkmarket:
	pushl	(rr14), rr8
	ld	r8, cursys
	ldb	rl2, syse(r8)
	ldb	rh2, $0
	ld	r8, r2
	clr	r9
	clr	r10
/ price = base + economy * step + a random part, at least 1.
mk1:
	ld	r1, gtab+2(r10)
	mult	rr0, r8
	add	r1, gtab(r10)
	push	(rr14), r1
	call	rnd
	pop	r1, (rr14)
	and	r0, gtab+4(r10)
	add	r1, r0
	cp	r1, $1
	jr	ge, mk2
	ld	r1, $1
/ Stock is 2 to 17 tonnes, and 12 more where the goods are cheaper than the
/ base price.
mk2:
	ld	r2, r9
	add	r2, r2
	ld	price(r2), r1
	push	(rr14), r1
	call	rnd
	pop	r1, (rr14)
	and	r0, $15
	cp	r1, gtab(r10)
	jr	ge, mk3
	add	r0, $12
mk3:
	add	r0, $2
	ldb	stock(r9), rl0
	add	r10, $6
	inc	r9, $1
	cp	r9, $NGOODS
	jr	ult, mk1
	popl	rr8, (rr14)
	ret

/ ------------------------------------------------------------------
/ docked: the station's screens.  Returns r0 = 0 to launch, 1 to quit.
docked:
	pushl	(rr14), rr8
	pushl	(rr14), rr10
	clr	page
	clr	gsel
	ld	r0, selsys
	cp	r0, cursys
	jr	nz, dk1
/ nothing chosen yet: choose the nearest other system
	ld	r11, $-1
	clr	r9
dk0:
	cp	r9, cursys
	jr	z, dk0a
	calr	sdist
	cp	r0, r11
	jr	uge, dk0a
	ld	r11, r0
	ld	selsys, r9
dk0a:
	inc	r9, $1
	cp	r9, $NSYS
	jr	ult, dk0
/ Draw the current page: 0 status, 1 market, 2 chart, 3 equipment. A note
/ left by the last key is shown at the bottom.
dk1:
	call	gcls
	ldl	rr4, note
	test	r5
	jr	z, dk1n
	ld	r0, $680
	ld	r1, $4
	call	gtext
dk1n:
	ld	r0, page
	test	r0
	jr	nz, dk2
	calr	pstatus
	jr	dk4
dk2:
	cp	r0, $1
	jr	nz, dk3
	calr	pmarket
	jr	dk4
dk3:
	cp	r0, $2
	jr	nz, dk3a
	calr	pchart
	jr	dk4
dk3a:
	calr	pequip
	jr	dk4
dk3b:
/ Keys 1 to 4 change the page.
dk4:
	calr	waitkey
	clr	note
	clr	note+2
	ldb	rh1, $0
	ld	r0, r1
	sub	r0, $49
	cp	r0, $3
	jr	ugt, dk7
	ld	page, r0
	clr	gsel
	jr	dk1
dk7:
	cpb	rl1, $108  / l: launch
	jr	nz, dk8
	clr	r0
	jr	dk9
dk8:
	cpb	rl1, $113  / q: quit
	jr	nz, dk10
	ld	r0, $1
dk9:
	popl	rr10, (rr14)
	popl	rr8, (rr14)
	ret
/ Other keys go to the page: f and s belong to the status page.
dk10:
	ld	r0, page
	test	r0
	jr	nz, dk11
	cpb	rl1, $102  / f: refuel
	jr	nz, dk10a
	calr	refuel
	jp	dk1
dk10a:
	cpb	rl1, $115
	jp	nz, dk4
	calr	csave
	jp	dk1
dk11:
	cp	r0, $1
	jr	nz, dk12
	calr	mkey
	jp	dk1
dk12:
	cp	r0, $2
	jr	nz, dk13
	calr	ckey
	jp	dk1
dk13:
	calr	ekey
	jp	dk1

/ waitkey: -> rl1 = the next key
waitkey:
	call	key_
	cp	r1, $-1
	jr	z, waitkey
	ret

/ ------------------------------------------------------------------
/ status page
pstatus:
	calr	tclr
	ldl	rr4, $s_dock
	calr	tstr
	ld	r9, cursys
	calr	sysname
	ld	r0, $16
	ld	r1, $4
	calr	tout
	ld	r9, cursys
	ld	r10, $64
	calr	sysinfo
	calr	tclr
	ldl	rr4, $s_cred
	calr	tstr
	ldl	rr2, credits
	calr	tlnum
	ldl	rr4, $s_cr
	calr	tstr
	ld	r0, $144
	ld	r1, $4
	calr	tout
	calr	tclr
	ldl	rr4, $s_fuel
	calr	tstr
	ld	r2, fuel
	calr	tfuel
	ldl	rr4, $s_ly
	calr	tstr
	ld	r0, $160
	ld	r1, $4
	calr	tout
	calr	tclr
	ldl	rr4, $s_cargo
	calr	tstr
	calr	tcargo
	ld	r0, $176
	ld	r1, $4
	calr	tout
/ rank, missiles, equipment
	calr	tclr
	ldl	rr4, $s_rank
	calr	tstr
	ld	r0, kills
	clr	r2
	ld	r3, $5
/ The rank is the number of limits in rkmin that the kills have reached.
rk1:
	cp	r0, rkmin(r2)
	jr	ult, rk2
	add	r2, $2
	djnz	r3, rk1
rk2:
	sll	r2, $2
	ldl	rr4, $ranks
	add	r5, r2
	calr	tstr
	ldl	rr4, $s_kills
	calr	tstr
	ld	r2, kills
	calr	tnum
	ldb	rl0, $41
	calr	tch
	ld	r0, $208
	ld	r1, $4
	calr	tout
	calr	tclr
	ldl	rr4, $s_miss
	calr	tstr
	ld	r2, nmiss
	calr	tnum
	ld	r0, $224
	ld	r1, $4
	calr	tout
	calr	tclr
	ldl	rr4, $s_equip
	calr	tstr
	ld	r9, $1
	clr	r10
/ The names of the items fitted: bit n-1 of eqflags is item n. Item 0, the
/ missiles, is counted instead.
ps1:
	ld	r0, eqflags
	ld	r2, r9
	add	r2, r2
	and	r0, bitm-2(r2)
	jr	z, ps2
	ld	r7, r9
	sll	r7, $4
	ldl	rr4, $eqnames
	add	r5, r7
	calr	tstr
	ldb	rl0, $32
	calr	tch
	calr	tch
	inc	r10, $1
ps2:
	inc	r9, $1
	cp	r9, $6
	jr	ult, ps1
	test	r10
	jr	nz, ps3
	ldl	rr4, $s_none
	calr	tstr
ps3:
	ld	r0, $240
	ld	r1, $4
	calr	tout
	ldl	rr4, $s_khelp
	ld	r0, $288
	ld	r1, $4
	jp	gtext

/ tcargo: append "n of cap t"
tcargo:
	ld	r2, cargo
	calr	tnum
	ldl	rr4, $s_of
	calr	tstr
	ld	r2, holdcap
	calr	tnum
	ldl	rr4, $s_t
	jp	tstr

/ ------------------------------------------------------------------
/ equipment page: what this station sells, by its tech level
pequip:
	calr	tclr
	ldl	rr4, $s_eqat
	calr	tstr
	ld	r9, cursys
	calr	sysname
	ldl	rr4, $s_tl
	calr	tstr
	ld	r9, cursys
	ldb	rl2, syst(r9)
	ldb	rh2, $0
	calr	tnum
	ldb	rl0, $41
	calr	tch
	ld	r0, $16
	ld	r1, $4
	calr	tout
	clr	r9
	ld	r10, $56
/ One line for each item: a mark at the selected one, name, price, and
/ whether it is fitted or can be bought here.
pe1:
	calr	tclr
	ldb	rl0, $32
	cp	r9, gsel
	jr	nz, pe2
	ldb	rl0, $62
pe2:
	calr	tch
	ldb	rl0, $32
	calr	tch
	ld	r7, r9
	sll	r7, $4
	ldl	rr4, $eqnames
	add	r5, r7
	calr	tstr
	ld	r2, $22
	calr	tpad
	ld	r3, r9
	sll	r3, $2
	ld	r2, eqtab(r3)
	calr	tnum
	ldl	rr4, $s_cr
	calr	tstr
	ld	r2, $34
	calr	tpad
/ fitted?  sold here?
	test	r9
	jr	nz, pe3
	ldl	rr4, $s_have
	calr	tstr
	ld	r2, nmiss
	calr	tnum
	jr	pe5
pe3:
	ld	r0, eqflags
	ld	r2, r9
	add	r2, r2
	and	r0, bitm-2(r2)
	jr	z, pe4
	ldl	rr4, $s_fitted
	calr	tstr
	jr	pe5
pe4:
	ld	r3, r9
	sll	r3, $2
	ld	r0, eqtab+2(r3)
	ld	r2, cursys
	ldb	rl1, syst(r2)
	ldb	rh1, $0
	cp	r1, r0
	jr	uge, pe5
	ldl	rr4, $s_needs
	calr	tstr
	ld	r3, r9
	sll	r3, $2
	ld	r2, eqtab+2(r3)
	calr	tnum
pe5:
	ld	r0, r10
	ld	r1, $4
	calr	tout
	add	r10, $16
	inc	r9, $1
	cp	r9, $NEQ
	jp	ult, pe1
	calr	tclr
	ldl	rr4, $s_cred
	calr	tstr
	ldl	rr2, credits
	calr	tlnum
	ldl	rr4, $s_cr
	calr	tstr
	ld	r0, $176
	ld	r1, $4
	calr	tout
	ldl	rr4, $s_ehelp
	ld	r0, $224
	ld	r1, $4
	jp	gtext

/ ekey: equipment keys in rl1 (s/x choose, b buy)
ekey:
	ld	r9, gsel
	cpb	rl1, $115  / s: up
	jr	nz, ek1
	test	r9
	ret	z
	dec	gsel, $1
	ret
ek1:
	cpb	rl1, $120  / x: down
	jr	nz, ek2
	cp	r9, $NEQ-1
	ret	uge
	inc	gsel, $1
	ret
ek2:
	cpb	rl1, $98  / b: buy
	ret	nz
	ld	r3, r9
	sll	r3, $2
	ld	r0, eqtab+2(r3)
	ld	r2, cursys
	ldb	rl1, syst(r2)
	ldb	rh1, $0
	cp	r1, r0
	jr	uge, ek3
	ldl	rr4, $n_tech
	jr	eknote
/ Item 0 is a missile: at most four. The others are fitted once.
ek3:
	test	r9
	jr	nz, ek4
	ld	r0, nmiss
	cp	r0, $4
	jr	ult, ek5
	ldl	rr4, $n_rack
	jr	eknote
ek4:
	ld	r0, eqflags
	ld	r2, r9
	add	r2, r2
	and	r0, bitm-2(r2)
	jr	z, ek5
	ldl	rr4, $n_have
	jr	eknote
/ Enough money? The price has 16 bits and the credits 32.
ek5:
	ld	r7, eqtab(r3)
	clr	r6
	ldl	rr4, credits
	cpl	rr4, rr6
	jr	uge, ek6
	ldl	rr4, $n_cash
	jr	eknote
ek6:
	subl	rr4, rr6
	ldl	credits, rr4
	test	r9
	jr	nz, ek7
	inc	nmiss, $1
	jr	ek9
/ Set the item's bit. The cargo bay (item 1) also raises the hold to 35.
ek7:
	ld	r2, r9
	add	r2, r2
	ld	r0, eqflags
	or	r0, bitm-2(r2)
	ld	eqflags, r0
	cp	r9, $1
	jr	nz, ek9
	ld	holdcap, $35
ek9:
	ldl	rr4, $n_fit
/ The message is shown when the page is drawn again.
eknote:
	ldl	note, rr4
	ret

/ ------------------------------------------------------------------
/ the save file: the commander packed into savebuf
SAVLEN	= 38  / bytes in the file

/ Copy the commander's values into savebuf. The first word marks the file
/ as a commander.
gather:
	ld	savebuf, $0xFA01
	ldl	rr2, credits
	ldl	savebuf+2, rr2
	ld	r0, chartno
	ld	savebuf+6, r0
	ld	r0, cursys
	ld	savebuf+8, r0
	ld	r0, selsys
	ld	savebuf+10, r0
	ld	r0, fuel
	ld	savebuf+12, r0
	ld	r0, cargo
	ld	savebuf+14, r0
	ld	r0, holdcap
	ld	savebuf+16, r0
	ld	r0, eqflags
	ld	savebuf+18, r0
	ld	r0, legal
	ld	savebuf+20, r0
	ld	r0, kills
	ld	savebuf+22, r0
	ld	r0, nmiss
	ld	savebuf+24, r0
	clr	r2
	ld	r3, $NGOODS
ga1:
	ldb	rl0, held(r2)
	ldb	savebuf+26(r2), rl0
	inc	r2, $1
	djnz	r3, ga1
	ret

/ The reverse. The numbers of the chart and the systems are cut to their
/ range, as a damaged file could make them point anywhere.
scatter:
	ldl	rr2, savebuf+2
	ldl	credits, rr2
	ld	r0, savebuf+6
	and	r0, $3
	ld	chartno, r0
	ld	r0, savebuf+8
	and	r0, $NSYS-1
	ld	cursys, r0
	ld	r0, savebuf+10
	and	r0, $NSYS-1
	ld	selsys, r0
	ld	r0, savebuf+12
	ld	fuel, r0
	ld	r0, savebuf+14
	ld	cargo, r0
	ld	r0, savebuf+16
	ld	holdcap, r0
	ld	r0, savebuf+18
	ld	eqflags, r0
	ld	r0, savebuf+20
	ld	legal, r0
	ld	r0, savebuf+22
	ld	kills, r0
	ld	r0, savebuf+24
	ld	nmiss, r0
	clr	r2
	ld	r3, $NGOODS
sc1:
	ldb	rl0, savebuf+26(r2)
	ldb	held(r2), rl0
	inc	r2, $1
	djnz	r3, sc1
	jp	genchart

/ csave: write the commander to farhaul.sav (through fh.c)
csave:
	calr	gather
	pushl	(rr14), rr8
	ld	r0, $SAVLEN
	push	(rr14), r0
	ldl	rr2, $savebuf
	pushl	(rr14), rr2
	/ A C call: arguments on the stack, last one first, and the result in r1.
	call	fsave_
	inc	r15, $6
	popl	rr8, (rr14)
	ldl	rr4, $n_saved
	test	r1
	jr	z, cs1
	ldl	rr4, $n_nosave
cs1:
	ldl	note, rr4
	ret

/ cload: read farhaul.sav if there is one.  r0 = 0 when loaded.
cload:
	pushl	(rr14), rr8
	ld	r0, $SAVLEN
	push	(rr14), r0
	ldl	rr2, $savebuf
	pushl	(rr14), rr2
	call	fload_
	inc	r15, $6
	popl	rr8, (rr14)
	ld	r0, $1
	test	r1
	ret	nz
	cp	savebuf, $0xFA01
	ret	nz
	calr	scatter
	ldl	rr4, $n_loaded
	ldl	note, rr4
	clr	r0
	ret

/ galjump: use the galactic drive: the next chart, arriving at the
/ system nearest the same place.  r0 = 0 when jumped.
galjump:
	ld	r0, eqflags
	and	r0, $16  / is it fitted?
	jr	nz, gj1
	ld	r0, $1
	ret
/ The drive works once: take it away.
gj1:
	ld	r0, eqflags
	and	r0, $0xFFEF
	ld	eqflags, r0
	ld	r9, cursys
	ldb	rl0, sysx(r9)
	ldb	rh0, $0
	ld	gjx, r0
	ldb	rl0, sysy(r9)
	ld	gjy, r0
	ld	r0, chartno
	inc	r0, $1
	and	r0, $3
	ld	chartno, r0
	pushl	(rr14), rr8
	pushl	(rr14), rr10
	call	genchart
/ nearest system to (gjx, gjy)
	ld	r11, $-1
	clr	r9
/ Difference in x plus difference in y is good enough to find the nearest.
gj2:
	ldb	rl0, sysx(r9)
	ldb	rh0, $0
	sub	r0, gjx
	jr	pl, gj3
	neg	r0
gj3:
	ldb	rl1, sysy(r9)
	ldb	rh1, $0
	sub	r1, gjy
	jr	pl, gj4
	neg	r1
gj4:
	add	r0, r1
	cp	r0, r11
	jr	uge, gj5
	ld	r11, r0
	ld	cursys, r9
gj5:
	inc	r9, $1
	cp	r9, $NSYS
	jr	ult, gj2
	ld	r0, cursys
	ld	selsys, r0
	popl	rr10, (rr14)
	popl	rr8, (rr14)
	clr	r0
	ret

/ sysinfo: economy, government and tech of system r9 at row r10
sysinfo:
	calr	tclr
	ldl	rr4, $s_econ
	calr	tstr
	ldb	rl2, syse(r9)
	calr	listr
	calr	tstr
	ld	r0, r10
	ld	r1, $4
	calr	tout
	calr	tclr
	ldl	rr4, $s_gov
	calr	tstr
	ldb	rl2, sysg(r9)
	add	r2, $8
	calr	listr
	calr	tstr
	ld	r0, r10
	add	r0, $16
	ld	r1, $4
	calr	tout
	calr	tclr
	ldl	rr4, $s_tech
	calr	tstr
	ldb	rl2, syst(r9)
	ldb	rh2, $0
	calr	tnum
	ld	r0, r10
	add	r0, $32
	ld	r1, $4
	jp	tout

/ listr: rl2 = index into the name list -> rr4 = its string
listr:
	ldb	rh2, $0
	ld	r6, r2
	sll	r6, $4
	ldl	rr4, $names
	add	r5, r6
	ret

/ refuel: fill the tank at 1 credit a tenth of a light year
refuel:
	ld	r2, $MAXFUEL
	sub	r2, fuel
	ret	z
	ldl	rr4, credits
	test	r4
	jr	nz, rf1
	cp	r5, r2
	jr	uge, rf1
	ld	r2, r5
/ r2 = what is missing, or as much as the player can pay for.
rf1:
	ld	r3, r2
	clr	r2
	subl	rr4, rr2
	ldl	credits, rr4
	ld	r0, fuel
	add	r0, r3
	ld	fuel, r0
	ret

/ ------------------------------------------------------------------
/ market page
pmarket:
	calr	tclr
	ldl	rr4, $s_mkt
	calr	tstr
	ld	r9, cursys
	calr	sysname
	ld	r0, $16
	ld	r1, $4
	calr	tout
	ldl	rr4, $s_mhead
	ld	r0, $48
	ld	r1, $4
	call	gtext
	clr	r9
	ld	r10, $72
/ One line for each kind of goods: mark, name, price, stock, tonnes held.
pm1:
	calr	tclr
	ldb	rl0, $32
	cp	r9, gsel
	jr	nz, pm2
	ldb	rl0, $62
pm2:
	calr	tch
	ldb	rl0, $32
	calr	tch
	ld	r7, r9
	mult	rr6, $14
	ldl	rr4, $gnames
	add	r5, r7
	calr	tstr
	ld	r2, $18
	calr	tpad
	ld	r2, r9
	add	r2, r2
	ld	r2, price(r2)
	calr	tnum
	ld	r2, $28
	calr	tpad
	ldb	rl2, stock(r9)
	ldb	rh2, $0
	calr	tnum
	ld	r2, $38
	calr	tpad
	ldb	rl2, held(r9)
	ldb	rh2, $0
	calr	tnum
	ld	r0, r10
	ld	r1, $4
	calr	tout
	add	r10, $16
	inc	r9, $1
	cp	r9, $NGOODS
	jr	ult, pm1
	calr	tclr
	ldl	rr4, $s_cred
	calr	tstr
	ldl	rr2, credits
	calr	tlnum
	ldl	rr4, $s_cr
	calr	tstr
	ld	r2, $30
	calr	tpad
	ldl	rr4, $s_cargo
	calr	tstr
	calr	tcargo
	ld	r0, $288
	ld	r1, $4
	calr	tout
	ldl	rr4, $s_mhelp
	ld	r0, $336
	ld	r1, $4
	jp	gtext

/ mkey: market keys in rl1 (s/x choose, b buy, n sell)
mkey:
	ld	r9, gsel
	cpb	rl1, $115
	jr	nz, mk4
	test	r9
	ret	z
	dec	gsel, $1
	ret
mk4:
	cpb	rl1, $120
	jr	nz, mk5
	cp	r9, $NGOODS-1
	ret	uge
	inc	gsel, $1
	ret
/ rr2 = price, rr4 = credits.
mk5:
	ld	r2, r9
	add	r2, r2
	ld	r3, price(r2)
	clr	r2
	ldl	rr4, credits
	cpb	rl1, $98
	jr	nz, mk6
/ buy one tonne
	cpl	rr4, rr2
	ret	ult
	testb	stock(r9)
	ret	z
	ld	r0, cargo
	cp	r0, holdcap
	ret	uge
	subl	rr4, rr2
	ldl	credits, rr4
	decb	stock(r9), $1
	incb	held(r9), $1
	inc	cargo, $1
	ret
mk6:
	cpb	rl1, $110  / n: sell
	ret	nz
/ sell one tonne
	testb	held(r9)
	ret	z
	addl	rr4, rr2
	ldl	credits, rr4
	incb	stock(r9), $1
	decb	held(r9), $1
	dec	cargo, $1
	ret

/ ------------------------------------------------------------------
/ chart page: 4 pixels a chart unit; the circle shows the fuel range
pchart:
	call	gview
	clr	r0
	call	gmode
	clr	r9
/ A small cross for each system.
pc1:
	ldb	rl0, sysx(r9)
	ldb	rh0, $0
	sll	r0, $2
	ldb	rl1, sysy(r9)
	ldb	rh1, $0
	sll	r1, $2
	ld	r2, r0
	ld	r3, r1
	dec	r0, $1
	inc	r2, $1
	push	(rr14), r1
	push	(rr14), r0
	call	gline
	pop	r0, (rr14)
	pop	r1, (rr14)
	inc	r0, $1
	ld	r2, r0
	ld	r3, r1
	dec	r1, $1
	inc	r3, $1
	call	gline
	inc	r9, $1
	cp	r9, $NSYS
	jr	ult, pc1
/ fuel circle around cursys: radius fuel*2 pixels, 16 sides
	ld	r9, cursys
	ldb	rl0, sysx(r9)
	ldb	rh0, $0
	sll	r0, $2
	ld	ccx, r0
	ldb	rl1, sysy(r9)
	ldb	rh1, $0
	sll	r1, $2
	ld	ccy, r1
	ld	r10, fuel
	add	r10, r10
	ld	r6, $15
	call	cpt16
	ld	lx, r0
	ld	ly, r1
	clr	r6
/ A line from the last point to the next, all the way round.
pc2:
	call	cpt16
	push	(rr14), r6
	push	(rr14), r0
	push	(rr14), r1
	ld	r2, lx
	ld	r3, ly
	call	gline
	pop	ly, (rr14)
	pop	lx, (rr14)
	pop	r6, (rr14)
	inc	r6, $1
	cp	r6, $16
	jr	ult, pc2
/ the cursor: a box around the selected system
	ld	r9, selsys
	ldb	rl0, sysx(r9)
	ldb	rh0, $0
	sll	r0, $2
	ldb	rl1, sysy(r9)
	ldb	rh1, $0
	sll	r1, $2
	ld	r2, r0
	ld	r3, r1
	sub	r0, $6
	sub	r1, $6
	add	r2, $6
	add	r3, $6
	calr	gbox4
/ text under the chart
	calr	tclr
	ldl	rr4, $s_sel
	calr	tstr
	ld	r9, selsys
	calr	sysname
	ld	r2, $30
	calr	tpad
	ldl	rr4, $s_dist
	calr	tstr
	ld	r9, selsys
	calr	sdist
	ld	r2, r0
	calr	tfuel
	ldl	rr4, $s_ly
	calr	tstr
	ld	r0, $528
	ld	r1, $4
	calr	tout
	ld	r9, selsys
	ld	r10, $552
	calr	sysinfo
	ldl	rr4, $s_chelp
	ld	r0, $616
	ld	r1, $4
	jp	gtext

/ gbox4: outline the box r0,r1 - r2,r3
gbox4:
	ld	bx0, r0
	ld	by0, r1
	ld	bx1, r2
	ld	by1, r3
	ld	r3, r1
	call	gline
	ld	r0, bx1
	ld	r1, by0
	ld	r2, r0
	ld	r3, by1
	call	gline
	ld	r0, bx1
	ld	r1, by1
	ld	r2, bx0
	ld	r3, r1
	call	gline
	ld	r0, bx0
	ld	r1, by1
	ld	r2, r0
	ld	r3, by0
	jp	gline

/ cpt16: point r6 (0-15) of the circle radius r10 round ccx,ccy
/ -> r0, r1.  Keeps r6, r9, r10.
/ The table holds a quarter of the usual 1.14 values, hence the shift by 4
/ instead of 2.
cpt16:
	ld	r2, r6
	and	r2, $15
	add	r2, r2
	ld	r5, c16(r2)
	mult	rr4, r10
	slal	rr4, $4
	ld	r0, ccx
	add	r0, r4
	ld	r3, r6
	add	r3, $12  / sin a = cos (a - 90 degrees)
	and	r3, $15
	add	r3, r3
	ld	r5, c16(r3)
	mult	rr4, r10
	slal	rr4, $4
	ld	r1, ccy
	sub	r1, r4
	ret

/ ckey: chart keys in rl1 move the cursor to the nearest system that
/ way ( , and . left and right, s and x up and down)
ckey:
	clr	r6
	clr	r7
	cpb	rl1, $44  / ,
	jr	nz, ck1
	ld	r6, $-1
ck1:
	cpb	rl1, $46  / .
	jr	nz, ck2
	ld	r6, $1
ck2:
	cpb	rl1, $115
	jr	nz, ck3
	ld	r7, $-1
ck3:
	cpb	rl1, $120
	jr	nz, ck4
	ld	r7, $1
ck4:
	ld	r0, r6
	or	r0, r7
	ret	z
/ score each system ahead in that direction: along + 2 * across
	ld	r8, selsys
	ldb	rl2, sysx(r8)
	ldb	rh2, $0
	ldb	rl3, sysy(r8)
	ldb	rh3, $0
	ld	r11, $32767
	ld	r10, r8
	clr	r9
/ r0 and r1 = the distance to system r9 in x and y.
ck5:
	ldb	rl0, sysx(r9)
	ldb	rh0, $0
	sub	r0, r2
	ldb	rl1, sysy(r9)
	ldb	rh1, $0
	sub	r1, r3
	test	r6
	jr	z, ck6
	test	r6
	jr	pl, ck5a
	neg	r0
ck5a:
	ex	r0, r1
	jr	ck7
ck6:
	test	r7
	jr	pl, ck7
	neg	r1
ck7:
/ r1 = distance along the way, r0 = across
	test	r1
	jr	le, ck9
	test	r0
	jr	pl, ck8
	neg	r0
ck8:
	add	r0, r0
	add	r0, r1
	cp	r0, r11
	jr	ge, ck9
	ld	r11, r0
	ld	r10, r9
ck9:
	inc	r9, $1
	cp	r9, $NSYS
	jr	ult, ck5
	ld	r0, r10
/ cursel: select system r0
cursel:
	ld	selsys, r0
	ret

/ ------------------------------------------------------------------
/ hypchk: jump to selsys if it is in range.  r0 = 0 when jumped,
/ 1 when it is the system we are in, 2 when out of range.
hypchk:
	ld	r9, selsys
	cp	r9, cursys
	jr	nz, hy1
	ld	r0, $1
	ret
hy1:
	calr	sdist
	cp	r0, fuel
	jr	ule, hy2
	ld	r0, $2
	ret
hy2:
	ld	r1, fuel
	sub	r1, r0
	ld	fuel, r1
	ld	cursys, r9
	clr	r0
	ret

/ ------------------------------------------------------------------
/ dockchk: test the station against the player.  r0 = 1 docked,
/ 2 hit the station, 0 neither.  To dock the player must be just in
/ front of the slot face, near its centre, heading into it, with the
/ slot level (the station's side vector across the screen).
dockchk:
	clr	r0
	ld	r9, stslot
	test	r9
	ret	mi
	cpb	objs+O_TYPE(r9), $T_HUB
	ret	nz
	/ Farther than 300 units on any axis: nothing to test.
	ldl	rr2, objs+O_X(r9)
	addl	rr2, $300
	cpl	rr2, $600
	ret	uge
	ldl	rr2, objs+O_Y(r9)
	addl	rr2, $300
	cpl	rr2, $600
	ret	uge
	ldl	rr2, objs+O_Z(r9)
	addl	rr2, $300
	cpl	rr2, $600
	ret	uge
/ along the nose (a), side (s) and roof (r) from station to player
	ld	r10, $O_NX
	calr	sdot
	ld	r11, r5
	ld	r10, $O_SX
	calr	sdot
	ld	r12, r5
	ld	r10, $O_RX
	calr	sdot
	ld	r13, r5
	/ In front of the slot and no more than 170 from the centre of the station
	/ (the face is at 80), within 70 of the slot's middle to each side, and
	/ the station's nose pointing at the player.
	test	r11
	jr	le, dc8
	cp	r11, $170
	jr	ge, dc8
	ld	r0, r12
	calr	iabs
	cp	r0, $70
	jr	ge, dc8
	ld	r0, r13
	calr	iabs
	cp	r0, $70
	jr	ge, dc8
	ld	r0, objs+O_NZ(r9)
	cp	r0, $-13000
	jr	gt, dc8
	/ The slot is level when the side vector has little height.
	ld	r0, objs+O_SY(r9)
	calr	iabs
	cp	r0, $4500
	jr	ge, dc8
	ld	r0, $1
	ret
dc8:
/ not lined up: a hit if inside the drum
	ld	r0, r11
	calr	iabs
	/ Inside the drum: within 100 along its axis, and side + roof below 300.
	cp	r0, $100
	jr	ge, dc9
	ld	r0, r12
	calr	iabs
	ld	r1, r0
	ld	r0, r13
	calr	iabs
	add	r0, r1
	cp	r0, $300
	jr	ge, dc9
	ld	r0, $2
	ret
dc9:
	clr	r0
	ret

/ sdot: -(P . V) >> 14 -> r5, where P is slot r9's position (low
/ words) and V the vector at offset r10 in its record
sdot:
	ld	r8, r9
	add	r8, r10
	ld	r1, objs+O_X+2(r9)
	mult	rr0, objs(r8)
	ldl	rr4, rr0
	ld	r1, objs+O_Y+2(r9)
	mult	rr0, objs+2(r8)
	addl	rr4, rr0
	ld	r1, objs+O_Z+2(r9)
	mult	rr0, objs+4(r8)
	addl	rr4, rr0
	ldl	rr2, rr4
	clr	r4
	clr	r5
	subl	rr4, rr2
	slal	rr4, $2
	ld	r5, r4
	ret

/ r0 = |r0|
iabs:
	test	r0
	ret	pl
	neg	r0
	ret

/ ------------------------------------------------------------------
/ 32 syllables of two letters.
sylt:
	.ascii	"kaveorantilumosedarionelbazunofiaristeya"
	.ascii	"honeusrameolkipaensaurex"
/ goods: base price, change per economy step, chance mask
gtab:
	.word	20, -2, 3
	.word	34, -3, 7
	.word	26, -1, 7
	.word	48, -3, 15
	.word	22, -2, 3
	.word	70, 5, 15
	.word	30, -2, 7
	.word	44, 3, 7
	.word	84, 6, 15
	.word	110, 8, 15
	.word	96, 6, 31
	.word	180, -8, 63
gnames:
	.ascii	"Grain"
	.blkb	9
	.ascii	"Fruit"
	.blkb	9
	.ascii	"Textiles"
	.blkb	6
	.ascii	"Spirits"
	.blkb	7
	.ascii	"Timber"
	.blkb	8
	.ascii	"Medicine"
	.blkb	6
	.ascii	"Ore"
	.blkb	11
	.ascii	"Alloys"
	.blkb	8
	.ascii	"Machinery"
	.blkb	5
	.ascii	"Electronics"
	.blkb	3
	.ascii	"Weapons"
	.blkb	7
	.ascii	"Gemstones"
	.blkb	5
/ economies 0-7 (industry to farming) then governments 0-7, 16 bytes each
names:
	.ascii	"Forge world"
	.blkb	5
	.ascii	"Factory world"
	.blkb	3
	.ascii	"Mining world"
	.blkb	4
	.ascii	"Mixed economy"
	.blkb	3
	.ascii	"Trade hub"
	.blkb	7
	.ascii	"Frontier"
	.blkb	8
	.ascii	"Farm world"
	.blkb	6
	.ascii	"Garden world"
	.blkb	4
	.ascii	"Lawless"
	.blkb	9
	.ascii	"Clan rule"
	.blkb	7
	.ascii	"Cartel"
	.blkb	10
	.ascii	"Junta"
	.blkb	11
	.ascii	"Theocracy"
	.blkb	7
	.ascii	"Guild council"
	.blkb	3
	.ascii	"Republic"
	.blkb	8
	.ascii	"Federation"
	.blkb	6
s_dock:	.ascii	"Docked at "
	.byte	0
s_mkt:	.ascii	"Market at "
	.byte	0
s_econ:	.ascii	"Economy     "
	.byte	0
s_gov:	.ascii	"Government  "
	.byte	0
s_tech:	.ascii	"Tech level  "
	.byte	0
s_cred:	.ascii	"Credits  "
	.byte	0
s_cr:	.ascii	" cr"
	.byte	0
s_fuel:	.ascii	"Fuel     "
	.byte	0
s_ly:	.ascii	" ly"
	.byte	0
s_cargo:	.ascii	"Cargo    "
	.byte	0
s_of:	.ascii	" of "
	.byte	0
s_sel:	.ascii	"Selected  "
	.byte	0
s_dist:	.ascii	"Distance  "
	.byte	0
s_mhead:	.ascii	"  Goods             Price     Stock     "
	.ascii	"Held"
	.byte	0
s_t:	.ascii	" t"
	.byte	0
s_rank:	.ascii	"Rank     "
	.byte	0
s_kills:	.ascii	"  (kills "
	.byte	0
s_miss:	.ascii	"Missiles "
	.byte	0
s_equip:	.ascii	"Fitted   "
	.byte	0
s_none:	.ascii	"nothing extra"
	.byte	0
s_eqat:	.ascii	"Equipment at "
	.byte	0
s_tl:	.ascii	"  (tech level "
	.byte	0
s_have:	.ascii	"have "
	.byte	0
s_fitted:	.ascii	"fitted"
	.byte	0
s_needs:	.ascii	"needs tech "
	.byte	0
s_ehelp:	.ascii	"S X choose   B buy     1 status"
	.ascii	"   4 equip   L launch"
	.byte	0
n_tech:	.ascii	"Not sold at this tech level."
	.byte	0
n_rack:	.ascii	"The missile rack is full."
	.byte	0
n_have:	.ascii	"Already fitted."
	.byte	0
n_cash:	.ascii	"Not enough credits."
	.byte	0
n_fit:	.ascii	"Fitted."
	.byte	0
n_saved:	.ascii	"Commander saved to farhaul.sav."
	.byte	0
n_nosave:	.ascii	"Could not write farhaul.sav."
	.byte	0
n_loaded:	.ascii	"Saved commander loaded."
	.byte	0
/ ranks, 8 bytes each, and the kills each needs
ranks:	.ascii	"Rookie"
	.byte	0, 0
	.ascii	"Pilot"
	.byte	0, 0, 0
	.ascii	"Hunter"
	.byte	0, 0
	.ascii	"Veteran"
	.byte	0
	.ascii	"Ace"
	.byte	0, 0, 0, 0, 0
	.ascii	"Legend"
	.byte	0, 0
	.even
rkmin:	.word	4, 16, 48, 128, 512
/ equipment: price, tech level; names 16 bytes each
NEQ	= 6
eqtab:	.word	30, 1, 400, 2, 1000, 5, 1500, 6, 600, 4, 5000, 7
bitm:	.word	1, 2, 4, 8, 16
eqnames:
	.ascii	"Missile"
	.blkb	9
	.ascii	"Large cargo bay"
	.blkb	1
	.ascii	"Beam laser"
	.blkb	6
	.ascii	"Energy unit"
	.blkb	5
	.ascii	"ECM system"
	.blkb	6
	.ascii	"Galactic drive"
	.blkb	2
s_khelp:	.ascii	"1 status   2 market   3 chart   4 equip"
	.ascii	"   F refuel   S save   L launch   Q quit"
	.byte	0
s_mhelp:	.ascii	"S X choose   B buy   N sell     1 status"
	.ascii	"   2 market   3 chart   L launch"
	.byte	0
s_chelp:	.ascii	", . S X select   H jumps there in flight"
	.ascii	"     1 status   2 market   L launch"
	.byte	0
	.even
/ cos(k * 22.5 degrees) * 16384 / 4, k = 0..15 (sin is k + 12)
c16:
	.word	4096, 3784, 2896, 1567, 0, -1567, -2896, -3784
	.word	-4096, -3784, -2896, -1567, 0, 1567, 2896, 3784

	.prvd
	.even
credits:	.long	0
gseed:	.word	1  / the galaxy's random numbers
chartno:	.word	0  / chart 0-3
cursys:	.word	0  / where the player is
selsys:	.word	0  / where the next jump goes
fuel:	.word	0  / tenths of a light year
cargo:	.word	0  / tonnes in the hold
stslot:	.word	-1  / the station's slot in objs
page:	.word	0  / screen shown while docked
gsel:	.word	0  / line selected on it
tbp:	.word	0  / length of the text in tbuf
ccx:	.word	0  / centre of the fuel circle
ccy:	.word	0
lx:	.word	0  / its last point
ly:	.word	0
bx0:	.word	0  / gbox4's corners
by0:	.word	0
bx1:	.word	0
by1:	.word	0
price:	.blkw	NGOODS  / of each kind of goods here
stock:	.blkb	NGOODS  / tonnes on sale
held:	.blkb	NGOODS  / tonnes the player has
sysx:	.blkb	NSYS  / the systems: position
sysy:	.blkb	NSYS
syse:	.blkb	NSYS  / economy
sysg:	.blkb	NSYS  / government
syst:	.blkb	NSYS  / tech level
sysn:	.blkb	NSYS*4  / syllables of the name
tbuf:	.blkb	128
holdcap:	.word	20  / size of the hold
/ Equipment, a bit each: 1 large cargo bay, 2 beam laser, 4 energy unit, 8
/ ECM system, 16 galactic drive.
eqflags:	.word	0
note:	.long	0  / message to show, 0 = none
gjx:	.word	0  / position before a galactic jump
gjy:	.word	0
savebuf:	.blkw	SAVLEN/2

/ ai.s - Farhaul: combat.  The player's laser and missiles, shields and
/ energy, the other ships' behaviour, explosions, spawning and the
/ dashboard scanner.
/
/ Steering works in the ship's own axes: with T the direction to the
/ target, the ship rolls to bring T towards its roof (T.side) and
/ pitches its nose towards T (T.roof), so it turns like a plane.

	.shri
	.globl	combat, ainit, arefit, hudnew, scanner, spawnat
	.globl	fsh, ash, energy, nmiss, legal, dead, firek, missk, kills
	.globl	objs, objnew, objfree, rnd, lfire, gline, gmode, gwin, gview, gv3d
	.globl	credits, cursys, sysg, held, cargo, msg, pspeed
	.globl	eqflags, holdcap, ecmk

NSCAN	= 24		/ scanner lines kept for erasing

/ ------------------------------------------------------------------
/ ainit: a fresh ship; arefit: what a station does for you on docking
ainit:
	clr	legal
	clr	dead
	clr	kills
	ld	nmiss, $3
arefit:
	ld	fsh, $255
	ld	ash, $255
	ld	energy, $255
	clr	firek
	clr	ecmk
	clr	missk
	clr	lcool
	clr	lfire
	clr	snl
	ld	spt, $150  / frames to the first arrival
	ret

/ hudnew: the crosshair object (slot 0 after objinit)
hudnew:
	ldb	rl0, $T_HUD
	call	objnew
	ret

/ ------------------------------------------------------------------
/ combat: one frame of fighting
combat:
	pushl	(rr14), rr8
	pushl	(rr14), rr10
	pushl	(rr14), rr12
	ld	r0, lfire
	test	r0
	jr	z, cb0
	dec	lfire, $1
/ lfire keeps the beams on the screen for two frames, and lcool makes the
/ laser wait five frames between shots.
cb0:
	ld	r0, lcool
	test	r0
	jr	z, cb1
	dec	lcool, $1
cb1:
	ld	r0, firek
	test	r0
	jr	z, cb2
	clr	firek
	ld	r0, lcool
	test	r0
	jr	nz, cb2
	ld	lcool, $5
	ld	lfire, $2
	calr	plaser
cb2:
	ld	r0, missk
	test	r0
	jr	z, cb3
	clr	missk
	calr	pmissile
cb3:
	ld	r0, ecmk
	test	r0
	jr	z, cb3a
	clr	ecmk
	calr	ecm
cb3a:
	clr	r9
/ Every object but the crosshair. An exploding one only gets older, and its
/ slot is freed after 20 frames.
cb4:
	ldb	rl0, objs+O_TYPE(r9)
	cpb	rl0, $0xFF
	jp	z, cb9
	cpb	rl0, $T_HUD
	jp	z, cb9
	ldb	rl1, objs+O_EX(r9)
	testb	rl1
	jr	z, cb5
	incb	objs+O_EX(r9), $1
	cpb	rl1, $20
	jp	ult, cb9
	call	objfree
	jp	cb9
cb5:
	testb	objs+O_TM(r9)
	jr	z, cb6
	decb	objs+O_TM(r9), $1
/ Clear the firing flag, then act by behaviour. A pirate that shoots sets
/ it again.
cb6:
	resb	objs+O_FL(r9), $3
	ldb	rl0, objs+O_AI(r9)
	cpb	rl0, $AI_PIRATE
	jr	nz, cb7
	calr	aipir
	jr	cb9
cb7:
	cpb	rl0, $AI_TRADER
	jr	nz, cb7a
	calr	aitrad
	jr	cb9
cb7a:
	cpb	rl0, $AI_POLICE
	jr	nz, cb7b
	calr	aipol
	jr	cb9
cb7b:
	cpb	rl0, $AI_MISSILE
	jr	nz, cb7c
	calr	aimis
	jr	cb9
cb7c:
	cpb	rl0, $AI_CAN
	jr	nz, cb9
	calr	aican
cb9:
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jp	ult, cb4
	calr	recharge
	calr	spawn
	popl	rr12, (rr14)
	popl	rr10, (rr14)
	popl	rr8, (rr14)
	ret

/ ------------------------------------------------------------------
/ the player's laser: hits the nearest ship under the crosshair
plaser:
	calr	sight
	test	r10
	ret	mi
	ld	r9, r10
	ld	r0, objs+O_EN(r9)
	ld	r1, eqflags
	and	r1, $2
	jr	z, plb
	sub	r0, $40
/ 60 points of damage, or 100 with the beam laser. A ship that is hit
/ fights back from then on.
plb:
	sub	r0, $60
	ld	objs+O_EN(r9), r0
	ldb	objs+O_AG(r9), $1
	ldb	rl1, objs+O_AI(r9)
	cpb	rl1, $AI_TRADER
	jr	z, plz1
	cpb	rl1, $AI_POLICE
	jr	nz, plz2
/ Shooting at a trader or the police is an offence.
plz1:
	ld	r1, $8
	calr	offend
plz2:
	test	r0
	ret	gt
	jp	pkill

/ sight: r10 = the slot whose box the crosshair is on, nearest first
/ (or -1).  The box is the ship's radius plus r12 * z / 65536.
sight:
	clr	r12
/ Entry for a wider search, with r12 already set.
sgt:
	ld	r10, $-1
	ld	r11, $12000
	clr	r9
sg1:
	ldb	rl0, objs+O_TYPE(r9)
	/ Ships are the models below the station, and the Kite, which has the
	/ highest number. An empty slot holds 0xFF.
	cpb	rl0, $T_HUB
	jr	ult, sg2
	cpb	rl0, $T_KITE
	jr	nz, sg9
sg2:
	testb	objs+O_EX(r9)
	jr	nz, sg9
	ldl	rr2, objs+O_Z(r9)
	test	r2
	jr	nz, sg9
	cp	r3, r11
	jr	uge, sg9
	cp	r3, $NEAR
	jr	ult, sg9
/ allowed miss: radius + r12 * z / 65536
	/ (mult leaves the product shifted down by 16 in r6)
	ld	r7, r12
	mult	rr6, r3
	ld	r13, r6
	add	r13, objs+O_R(r9)
	ldl	rr4, objs+O_X(r9)
	calr	labs
	test	r4
	jr	nz, sg9
	cp	r5, r13
	jr	uge, sg9
	ldl	rr4, objs+O_Y(r9)
	calr	labs
	test	r4
	jr	nz, sg9
	cp	r5, r13
	jr	uge, sg9
	ld	r11, r3
	ld	r10, r9
sg9:
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jr	ult, sg1
	ret

/ pkill: slot r9 destroyed by the player: bounty or offence, the
/ explosion, and perhaps a cargo canister
pkill:
	ldb	rl1, objs+O_AI(r9)
	cpb	rl1, $AI_PIRATE
	jr	nz, pk2
	call	rnd
	and	r0, $31
	add	r0, $30
	ld	r3, r0
	clr	r2
	ldl	rr4, credits
	addl	rr4, rr2
	ldl	credits, rr4
	inc	kills, $1
	ldl	rr4, $m_bounty
	call	msg
	jr	pk3
pk2:
	cpb	rl1, $AI_TRADER
	jr	z, pk2a
	cpb	rl1, $AI_POLICE
	jr	nz, pk3
pk2a:
	ld	r1, $32
	calr	offend
/ Pirates and traders leave a canister half of the time.
pk3:
	ldb	rl1, objs+O_AI(r9)
	push	(rr14), r1
	calr	explode
	pop	r1, (rr14)
	cpb	rl1, $AI_PIRATE
	jr	z, pk4
	cpb	rl1, $AI_TRADER
	ret	nz
pk4:
	call	rnd
	bit	r0, $4
	ret	z
/ drop a canister where the ship was
	ldl	rr2, objs+O_X(r9)
	ldl	cx, rr2
	ldl	rr2, objs+O_Y(r9)
	ldl	cy, rr2
	ldl	rr2, objs+O_Z(r9)
	ldl	cz, rr2
	ldb	rl0, $T_CAN
	call	objnew
	test	r9
	ret	mi
	ldl	rr2, cx
	ldl	objs+O_X(r9), rr2
	ldl	rr2, cy
	ldl	objs+O_Y(r9), rr2
	ldl	rr2, cz
	ldl	objs+O_Z(r9), rr2
	ldb	objs+O_AI(r9), $AI_CAN
	ld	objs+O_RR(r9), $500
	ld	objs+O_PR(r9), $300
	call	rnd
	clr	r1
	/ A random kind of goods, 0 to 11: the remainder of a division by 12.
	ldb	rl1, rl0
	clr	r0
	div	rr0, $12
	ldb	objs+O_CG(r9), rl0
	ret

/ offend: add r1 to the player's legal record (to 255 at most)
offend:
	ld	r2, legal
	add	r2, r1
	cp	r2, $255
	jr	le, of1
	ld	r2, $255
of1:
	ld	legal, r2
	ret

/ explode: slot r9 starts to fly apart
explode:
	ldb	objs+O_EX(r9), $1
	clr	objs+O_SPD(r9)
	clr	objs+O_RR(r9)
	clr	objs+O_PR(r9)
	ldb	objs+O_AI(r9), $AI_NONE
	resb	objs+O_FL(r9), $3
	ret

/ pmissile: launch a missile at the ship nearest the crosshair
pmissile:
	ld	r0, nmiss
	test	r0
	ret	z
	ld	r12, $16384
	calr	sgt
	test	r10
	jr	pl, pm1
	ldl	rr4, $m_notgt
	jp	msg
/ The slot number is what the missile remembers. It starts just below and
/ in front of the player. O_CG = 1 marks it as the player's own.
pm1:
	ld	r11, r10
	srl	r11, $6
	ldb	rl0, $T_DART
	call	objnew
	test	r9
	ret	mi
	dec	nmiss, $1
	ldl	rr2, $-30
	ldl	objs+O_Y(r9), rr2
	ldl	rr2, $60
	ldl	objs+O_Z(r9), rr2
	ldb	objs+O_AI(r9), $AI_MISSILE
	ld	r0, r11
	ldb	objs+O_TG(r9), rl0
	ldb	objs+O_CG(r9), $1
	ld	objs+O_SPD(r9), $30
	ldl	rr4, $m_away
	jp	msg

/ emissile: ship r9 launches a missile at the player
emissile:
	ldl	rr2, objs+O_X(r9)
	ldl	cx, rr2
	ldl	rr2, objs+O_Y(r9)
	ldl	cy, rr2
	ldl	rr2, objs+O_Z(r9)
	ldl	cz, rr2
	push	(rr14), r9
	ldb	rl0, $T_DART
	call	objnew
	test	r9
	jr	mi, em9
	ldl	rr2, cx
	ldl	objs+O_X(r9), rr2
	ldl	rr2, cy
	ldl	objs+O_Y(r9), rr2
	ldl	rr2, cz
	ldl	objs+O_Z(r9), rr2
	ldb	objs+O_AI(r9), $AI_MISSILE
	ldb	objs+O_TG(r9), $0xFF
	clrb	objs+O_CG(r9)
	ld	objs+O_SPD(r9), $24
	ld	objs+O_EN(r9), $1
	ldl	rr4, $m_inbound
	call	msg
em9:
	pop	r9, (rr14)
	ret

/ hurt: the player takes r0 damage on the fore (r1 = 1) or aft shield;
/ what the shield cannot take comes off the energy bank
hurt:
	ld	r2, ash
	test	r1
	jr	z, hu1
	ld	r2, fsh
hu1:
	sub	r2, r0
	clr	r3
	test	r2
	jr	pl, hu2
	ld	r3, r2
	neg	r3
	clr	r2
hu2:
	test	r1
	jr	z, hu3
	ld	fsh, r2
	jr	hu4
hu3:
	ld	ash, r2
hu4:
	ld	r2, energy
	sub	r2, r3
	jr	gt, hu5
	clr	r2
	ld	dead, $1
hu5:
	ld	energy, r2
	ret

/ recharge: energy, then shields
recharge:
	ld	r0, rct
	inc	r0, $1
	ld	rct, r0
/ a point every 4th frame, every other frame with the energy unit
	ld	r1, eqflags
	and	r1, $4
	ld	r1, $3
	jr	z, rc0
	ld	r1, $1
/ The shields recharge only while there are at least 32 units of energy.
rc0:
	and	r0, r1
	ret	nz
	ld	r0, energy
	cp	r0, $255
	jr	uge, rc1
	inc	energy, $1
rc1:
	cp	r0, $32
	ret	ult
	ld	r0, fsh
	cp	r0, $255
	jr	uge, rc2
	inc	fsh, $1
rc2:
	ld	r0, ash
	cp	r0, $255
	ret	uge
	inc	ash, $1
	ret

/ ------------------------------------------------------------------
/ behaviours.  All take the ship in r9.

/ pirates: close in, fire when lined up, now and then a missile
/ Aim at the player. Then choose the speed: slower and pitching the other
/ way when it is closer than 700, which carries it past.
aipir:
	calr	tplayer
	ld	r11, $1200
	calr	steer
	ld	r0, tdist
	cp	r0, $700
	jr	ge, ap1
/ too close: break away
	ld	objs+O_SPD(r9), $10
	ld	r0, objs+O_PR(r9)
	neg	r0
	ld	objs+O_PR(r9), r0
	jr	ap2
ap1:
	ld	objs+O_SPD(r9), $16
/ Fire if the player is ahead, nearer than 4000, and off the nose by less
/ than an eighth to either side. O_TM is the pause between two shots.
ap2:
	ld	r0, tn
	test	r0
	jr	le, ap5
	ld	r0, tdist
	cp	r0, $4000
	jr	ge, ap5
	ld	r1, tn
	sra	r1, $3
	ld	r0, ts
	calr	iabs
	cp	r0, r1
	jr	ge, ap5
	ld	r0, tr
	calr	iabs
	cp	r0, r1
	jr	ge, ap5
	testb	objs+O_TM(r9)
	jr	nz, ap5
	ldb	objs+O_TM(r9), $8
	setb	objs+O_FL(r9), $3
/ the hit lands on the shield facing the attacker
	ld	r0, $16
	clr	r1
	ld	r2, objs+O_Z(r9)
	test	r2
	jr	mi, ap4
	ld	r1, $1
ap4:
	calr	hurt
/ A missile, if it carries one: 1 chance in 256 each frame.
ap5:
	testb	objs+O_TG(r9)
	ret	z
	ld	r0, tdist
	cp	r0, $5000
	ret	ge
	call	rnd
	and	r0, $255
	ret	nz
	decb	objs+O_TG(r9), $1
	jp	emissile

/ traders keep going, unless the player has shot at them
aitrad:
	testb	objs+O_AG(r9)
	jr	nz, aipir
	ld	objs+O_SPD(r9), $8
	ret

/ police leave the clean alone and hunt offenders
aipol:
	testb	objs+O_AG(r9)
	jp	nz, aipir
	ld	r0, legal
	cp	r0, $32
	jp	ge, aipir
	ld	objs+O_SPD(r9), $10
	clr	objs+O_PR(r9)
	ld	objs+O_RR(r9), $200
	ret

/ missiles home on their target (O_TG = slot number, 0xFF = player)
aimis:
	ldb	rl1, objs+O_TG(r9)
	cpb	rl1, $0xFF
	jr	z, am5
	ldb	rh1, $0  / slot number * 64 = offset
	sll	r1, $6
	ld	r10, r1
	cpb	objs+O_TYPE(r10), $0xFF
	jr	z, am9
	testb	objs+O_EX(r10)
	jr	nz, am9
	ldl	rr2, objs+O_X(r10)
	ldl	rr4, objs+O_X(r9)
	subl	rr2, rr4
	ldl	tl0, rr2
	ldl	rr2, objs+O_Y(r10)
	ldl	rr4, objs+O_Y(r9)
	subl	rr2, rr4
	ldl	tl1, rr2
	ldl	rr2, objs+O_Z(r10)
	ldl	rr4, objs+O_Z(r9)
	subl	rr2, rr4
	ldl	tl2, rr2
	/ The target may be gone or blowing up, in which case the missile goes
	/ too. Otherwise turn towards it.
	calr	tscale
	push	(rr14), r10
	ld	r11, $2400
	calr	steer
	pop	r10, (rr14)
	ld	r0, objs+O_R(r10)
	add	r0, $40
	cp	r0, tdist
	ret	le
/ hit: the target goes too
	ld	r11, r9
	ld	r9, r10
	testb	objs+O_CG(r11)
	jr	z, am2
	calr	pkill
	jr	am3
am2:
	calr	explode
am3:
	ld	r9, r11
	jp	explode
/ At the player: 100 points of damage within 80 units.
am5:
	calr	tplayer
	ld	r11, $2000
	calr	steer
	ld	r0, tdist
	cp	r0, $80
	ret	ge
	ld	r0, $100
	clr	r1
	ld	r2, objs+O_Z(r9)
	test	r2
	jr	mi, am6
	ld	r1, $1
am6:
	calr	hurt
am9:
	jp	explode

/ canisters: scooped up by flying into them (nose first)
aican:
	ldl	rr2, objs+O_Z(r9)
	test	r2
	ret	nz
	cp	r3, $150
	ret	uge
	ldl	rr4, objs+O_X(r9)
	calr	labs
	test	r4
	ret	nz
	cp	r5, $100
	ret	uge
	ldl	rr4, objs+O_Y(r9)
	calr	labs
	test	r4
	ret	nz
	cp	r5, $100
	ret	uge
	ld	r0, cargo
	cp	r0, holdcap
	jr	uge, ac1
	inc	cargo, $1
	ldb	rl1, objs+O_CG(r9)
	ldb	rh1, $0
	incb	held(r1), $1
	ldl	rr4, $m_scoop
	call	msg
/ With a full hold the canister is lost.
ac1:
	jp	objfree

/ ------------------------------------------------------------------
/ steering helpers

/ tplayer: T = the direction from ship r9 to the player (-position)
tplayer:
	clr	r2
	clr	r3
	ldl	rr4, objs+O_X(r9)
	subl	rr2, rr4
	ldl	tl0, rr2
	clr	r2
	clr	r3
	ldl	rr4, objs+O_Y(r9)
	subl	rr2, rr4
	ldl	tl1, rr2
	clr	r2
	clr	r3
	ldl	rr4, objs+O_Z(r9)
	subl	rr2, rr4
	ldl	tl2, rr2
/ tscale: the longs tl0-2 -> tvx/y/z within +-8191; tdist = their
/ largest size (at most 32767) and tmag the largest after scaling
tscale:
	ldl	rr4, tl0
	calr	labs
	ldl	rr2, rr4
	ldl	rr4, tl1
	calr	labs
	cpl	rr4, rr2
	jr	le, tc1
	ldl	rr2, rr4
tc1:
	ldl	rr4, tl2
	calr	labs
	cpl	rr4, rr2
	jr	le, tc2
	ldl	rr2, rr4
tc2:
	ld	r0, r3
	test	r2
	jr	nz, tc3
	test	r3
	jr	pl, tc4
tc3:
	ld	r0, $32767
tc4:
	ld	tdist, r0
	clr	r6
/ Halve all three until the largest is below 8192. Then the sums of
/ products in dotv fit 32 bits.
tc5:
	cpl	rr2, $8192
	jr	ult, tc6
	sral	rr2, $1
	inc	r6, $1
	jr	tc5
tc6:
	ld	tmag, r3
	ldl	rr4, tl0
	calr	tsh
	ld	tvx, r5
	ldl	rr4, tl1
	calr	tsh
	ld	tvy, r5
	ldl	rr4, tl2
	calr	tsh
	ld	tvz, r5
	ret
/ rr4 shifted right r6 times.
tsh:
	ld	r7, r6
	test	r7
	ret	z
tsh1:
	sral	rr4, $1
	djnz	r7, tsh1
	ret

/ steer: turn ship r9 towards T at rate r11; leaves tn, ts, tr
/ (T along the nose, side and roof)
steer:
	ld	r10, $O_NX
	calr	dotv
	ld	tn, r1
	ld	r10, $O_SX
	calr	dotv
	ld	ts, r1
	ld	r10, $O_RX
	calr	dotv
	ld	tr, r1
	ld	r12, tmag
	srl	r12, $4
/ roll the roof towards the target
	clr	r2
	ld	r0, ts
	calr	iabs
	cp	r0, r12
	jr	le, st2
	ld	r2, r11
	ld	r0, ts
	test	r0
	jr	pl, st2
	neg	r2
/ r12 is a sixteenth of the size of T: nearer than that is good enough, or
/ the ship would swing from side to side for ever.
st2:
	ld	objs+O_RR(r9), r2
/ pitch the nose towards it (always up when it is behind)
	clr	r2
	ld	r0, tn
	test	r0
	jr	pl, st3
	ld	r2, r11
	jr	st4
st3:
	ld	r0, tr
	calr	iabs
	cp	r0, r12
	jr	le, st4
	ld	r2, r11
	ld	r0, tr
	test	r0
	jr	pl, st4
	neg	r2
st4:
	ld	objs+O_PR(r9), r2
	ret

/ dotv: r1 = T . (the vector at offset r10 in slot r9) >> 14
dotv:
	ld	r8, r9
	add	r8, r10
	ld	r1, tvx
	mult	rr0, objs(r8)
	ldl	rr4, rr0
	ld	r1, tvy
	mult	rr0, objs+2(r8)
	addl	rr4, rr0
	ld	r1, tvz
	mult	rr0, objs+4(r8)
	addl	rr4, rr0
	slal	rr4, $2
	ld	r1, r4
	ret

/ labs: rr4 = |rr4|
labs:
	test	r4
	ret	pl
	ldl	rr6, rr4
	clr	r4
	clr	r5
	subl	rr4, rr6
	ret

iabs:
	test	r0
	ret	pl
	neg	r0
	ret

/ ------------------------------------------------------------------
/ spawn: now and then pirates (more where the law is weak) or a trader
spawn:
	ld	r0, spt
	dec	r0, $1
	ld	spt, r0
	ret	nz
	call	rnd
	and	r0, $127
	add	r0, $240
	ld	spt, r0
/ no more than three pirates about
	clr	r1
	clr	r9
sp1:
	cpb	objs+O_AI(r9), $AI_PIRATE
	jr	nz, sp2
	cpb	objs+O_TYPE(r9), $0xFF
	jr	z, sp2
	inc	r1, $1
sp2:
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jr	ult, sp1
	cp	r1, $3
	jr	uge, sp5
	ld	r2, cursys
	ldb	rl3, sysg(r2)
	ldb	rh3, $0
	call	rnd
	and	r0, $7
	/ The government number, 0 lawless to 7 federation: the chance of pirates
	/ falls from 8 in 8 to 1 in 8.
	cp	r0, r3
	jr	ult, sp5
/ one or two pirates
	call	rnd
	and	r0, $1
	inc	r0, $1
	ld	r10, r0
sp3:
	call	rnd
	ld	r2, r0
	and	r2, $3
	ldb	rl0, ptypes(r2)
	ldb	rl1, $AI_PIRATE
	calr	spawnat
	djnz	r10, sp3
	ret
sp5:
	call	rnd
	and	r0, $3
	ret	nz
	ldb	rl0, $T_MULE
	ldb	rl1, $AI_TRADER
	jp	spawnat

ptypes:
	.byte	T_WASP, T_CORSAIR, T_KITE, T_WASP

/ spawnat: a new ship of type rl0 and behaviour rl1 somewhere about
/ 7-9000 units ahead of or behind the player
spawnat:
	push	(rr14), r1
	call	objnew
	pop	r1, (rr14)
	test	r9
	ret	mi
	ldb	objs+O_AI(r9), rl1
	ld	objs+O_EN(r9), $120
	cpb	rl1, $AI_PIRATE
	jr	nz, sa1
	call	rnd
	and	r0, $1
	ldb	objs+O_TG(r9), rl0
sa1:
	call	rnd
	and	r0, $8191
	sub	r0, $4096
	ld	r3, r0
	exts	rr2
	ldl	objs+O_X(r9), rr2
	call	rnd
	and	r0, $4095
	sub	r0, $2048
	ld	r3, r0
	exts	rr2
	ldl	objs+O_Y(r9), rr2
	call	rnd
	ld	r1, r0
	and	r0, $2047
	add	r0, $7000
	ld	r3, r0
	clr	r2
	bit	r1, $12  / half of them behind the player
	jr	z, sa2
	ldl	rr4, rr2
	clr	r2
	clr	r3
	subl	rr2, rr4
sa2:
	ldl	objs+O_Z(r9), rr2
	ld	objs+O_SPD(r9), $10
	ret

/ ------------------------------------------------------------------
/ scanner: a plan view of everything within 6000 units, ahead up the
/ screen; each contact is a dot on a stick showing its height
scanner:
	pushl	(rr14), rr8
	pushl	(rr14), rr10
	pushl	(rr14), rr12
	ld	r0, $641
	ld	r1, $529
	ld	r2, $1014
	ld	r3, $782
	call	gwin
	ld	r12, snl
	test	r12
	jr	z, sc2
	ld	r0, $1
	call	gmode
	clr	r13
/ Clear the old lines first.
sc1:
	ld	r0, sbuf(r13)
	ld	r1, sbuf+2(r13)
	ld	r2, sbuf+4(r13)
	ld	r3, sbuf+6(r13)
	call	gline
	add	r13, $8
	djnz	r12, sc1
	clr	r0
	call	gmode
sc2:
	clr	r13
	clr	r9
sc3:
	ldb	rl0, objs+O_TYPE(r9)
	cpb	rl0, $T_PLANET
	jp	uge, sc9
	ldl	rr4, objs+O_X(r9)
	calr	s6k
	jp	nz, sc9
	ld	r10, r5
	ldl	rr4, objs+O_Y(r9)
	calr	s6k
	jp	nz, sc9
	ld	r11, r5
	ldl	rr4, objs+O_Z(r9)
	calr	s6k
	jp	nz, sc9
/ x: 828 + x/32; base: 656 - z*21/1024; top: base - y*21/1024
	sra	r10, $5
	add	r10, $828
	ld	r12, $656
	ld	r1, objs+O_Z+2(r9)
	mult	rr0, $21
	slal	rr0, $6
	sub	r12, r0
	ld	r1, r11
	mult	rr0, $21
	slal	rr0, $6
	ld	r11, r12
	sub	r11, r0
	/ Two lines each: the stick, and a short bar at its end.
	ld	sbuf(r13), r10
	ld	sbuf+2(r13), r12
	ld	sbuf+4(r13), r10
	ld	sbuf+6(r13), r11
	ld	r0, r10
	sub	r0, $3
	ld	sbuf+8(r13), r0
	ld	sbuf+10(r13), r11
	add	r0, $6
	ld	sbuf+12(r13), r0
	ld	sbuf+14(r13), r11
	add	r13, $16
	cp	r13, $NSCAN*8
	jr	uge, sc10
sc9:
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jp	ult, sc3
sc10:
	ld	r12, r13
	srl	r12, $3
	ld	snl, r12
	test	r12
	jr	z, sc12
	clr	r13
sc11:
	ld	r0, sbuf(r13)
	ld	r1, sbuf+2(r13)
	ld	r2, sbuf+4(r13)
	ld	r3, sbuf+6(r13)
	call	gline
	add	r13, $8
	djnz	r12, sc11
sc12:
	call	gv3d
	popl	rr12, (rr14)
	popl	rr10, (rr14)
	popl	rr8, (rr14)
	ret

/ s6k: is the long rr4 within +-6000?  Z set if so, r5 the value
s6k:
	addl	rr4, $6000
	cpl	rr4, $12000
	jr	uge, s6
	sub	r5, $6000
	cp	r5, r5
	ret
s6:
	or	r5, $1
	ret

m_bounty:	.ascii	"Pirate destroyed.  Bounty paid."
	.byte	0
m_notgt:	.ascii	"No target in the sights."
	.byte	0
	.even
/ ecm: blow up every missile aimed at the player (O_CG = 0)
ecm:
	ld	r0, eqflags
	and	r0, $8
	jr	nz, ec1
	ldl	rr4, $m_noecm
	jp	msg
ec1:
	ld	r0, energy
	cp	r0, $40
	jr	uge, ec2
	ldl	rr4, $m_lowen
	jp	msg
ec2:
	sub	r0, $32
	ld	energy, r0
	pushl	(rr14), rr8
	clr	r9
ec3:
	cpb	objs+O_TYPE(r9), $0xFF
	jr	z, ec4
	ldb	rl0, objs+O_AI(r9)
	cpb	rl0, $AI_MISSILE
	jr	nz, ec4
	testb	objs+O_CG(r9)
	jr	nz, ec4
	calr	explode
ec4:
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jr	ult, ec3
	popl	rr8, (rr14)
	ldl	rr4, $m_ecm
	jp	msg

m_noecm:	.ascii	"No ECM system fitted."
	.byte	0
m_lowen:	.ascii	"Not enough energy for ECM."
	.byte	0
m_ecm:	.ascii	"ECM fired."
	.byte	0
m_away:	.ascii	"Missile away."
	.byte	0
m_inbound:	.ascii	"Incoming missile!"
	.byte	0
m_scoop:	.ascii	"Canister scooped."
	.byte	0

	.prvd
	.even
fsh:	.word	0  / fore shield, 0-255
ash:	.word	0  / aft shield
energy:	.word	0  / energy bank
nmiss:	.word	0  / missiles left
legal:	.word	0  / offences, 0-255
dead:	.word	0  / the game is over
kills:	.word	0  / pirates destroyed
firek:	.word	0  / keys seen: fire, missile, ECM
missk:	.word	0
ecmk:	.word	0
lcool:	.word	0  / frames until the laser is ready
spt:	.word	0  / frames until the next arrival
rct:	.word	0  / counts frames for recharge
snl:	.word	0  / lines on the scanner
tdist:	.word	0  / distance to the target
tmag:	.word	0  / size of the vector after scaling
tvx:	.word	0  / direction to the target
tvy:	.word	0
tvz:	.word	0
tn:	.word	0  / that, along nose, side and roof
ts:	.word	0
tr:	.word	0
tl0:	.long	0  / the same before scaling
tl1:	.long	0
tl2:	.long	0
cx:	.long	0  / position of a new object
cy:	.long	0
cz:	.long	0
sbuf:	.blkw	NSCAN*4  / the scanner's lines

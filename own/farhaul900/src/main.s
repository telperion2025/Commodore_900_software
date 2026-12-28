/ main.s - Farhaul: the game loop, controls and the dashboard.

	.shri
	.globl	game_, key_, msec_
	.globl	ginit, gcls, gview, gv3d, gwin, gline, gtext, gnum, gfill, gclrows
	.globl	objinit, objnew, moveall, drawall, dustinit, dustdraw, rnd
	.globl	objs, pspeed, proll, ppitch, frame
	.globl	tinit, mkmarket, docked, dockchk, hypchk, sysname
	.globl	tnum, tch
	.globl	tclr, tstr, tpad, tout, tfuel, fuel, stslot, cursys
	.globl	gmode
	.globl	combat, ainit, arefit, hudnew, scanner, spawnat, msg
	.globl	fsh, ash, energy, nmiss, legal, dead, firek, missk
	.globl	ecmk, galjump, cload, credits, eqflags, holdcap

MAXSPD	= 40  / speed, units a frame
MAXROLL	= 2400  / roll, 0.16 radians a frame
MAXPIT	= 1600  / pitch, the same

/ game_(bench): bench = 0 to play, or the number of frames to run with
/ fixed controls (for timing) before returning.
/ A C function: its arguments are on the stack and it keeps r8 to r13.
game_:
	ld	r0, 4(r15)
	ld	r1, 6(r15)
	dec	r15, $12
	ldm	(rr14), r8, $6
	ld	bench, r0
	ld	scene, r1
	call	ginit
	call	gv3d
	ld	stslot, $-1
	/ A timing run goes straight to a fixed scene, with no title screen.
	ld	r0, bench
	test	r0
	jr	z, play
	call	gcls
	call	objinit
	call	dustinit
	call	hudnew
	calr	demo
	calr	dashinit
	jr	gl0
/ play: start docked; launching, docking and jumping move between
/ the station's screens and flight
play:
	call	tinit
	call	ainit
	ld	r0, scene
	test	r0
	jr	nz, pl7
	calr	title
	call	cload
	ld	r0, scene
/ The scenes 6 to 9 are the test starts of fh.c. 0 is a normal game, which
/ begins with the title and loads the saved commander if there is one.
pl7:
	cp	r0, $6
	jr	nz, pl7a
/ farhaul -r: a rich commander with everything fitted (shop test)
	ldl	rr2, $50000
	ldl	credits, rr2
	ld	eqflags, $31  / all five items
	ld	holdcap, $35
	jp	pdock
pl7a:
	cp	r0, $7
	jr	z, pl8
	cp	r0, $8
	jr	nz, pl9
/ The target is put 2500 units straight ahead, whatever spawnat chose.
pl8:
/ farhaul -c: start in flight with a pirate ahead (combat test)
	call	gcls
	call	objinit
	call	dustinit
	call	hudnew
	calr	arrivesc
	ldb	rl0, $T_MULE
	ldb	rl1, $AI_NONE
	ld	r2, scene
	cp	r2, $7
	jr	z, pl8a
	ldb	rl0, $T_CORSAIR
	ldb	rl1, $AI_PIRATE
pl8a:
	call	spawnat
	test	r9
	jp	mi, gl0
	ldl	rr2, $0
	ldl	objs+O_X(r9), rr2
	ldl	objs+O_Y(r9), rr2
	ldl	rr2, $2500
	ldl	objs+O_Z(r9), rr2
	clr	pspeed
	calr	dashinit
	jp	gl0
pl9:
	cp	r0, $9
	jr	nz, pdock
/ farhaul -d: start in flight lined up with a still station (docking test)
	call	gcls
	call	objinit
	call	dustinit
	call	hudnew
	calr	arrivesc
	ld	r9, stslot
	ldl	rr2, $0
	ldl	objs+O_X(r9), rr2
	ldl	objs+O_Y(r9), rr2
	ldl	rr2, $700
	ldl	objs+O_Z(r9), rr2
	clr	objs+O_RR(r9)
	ld	pspeed, $6
	calr	dashinit
	jr	gl0
/ In the station: repair, new prices, then the docked screens until the
/ player launches (r0 = 0) or quits.
pdock:
	call	arefit
	call	mkmarket
	call	docked
	test	r0
	jp	nz, gl9
	call	gcls
	call	objinit
	call	dustinit
	call	hudnew
	calr	launchsc
	calr	dashinit
	ldl	rr4, $m_launch
	calr	msg
/ Start of a flight: take the time, and stop any turn.
gl0:
	call	msec_
	ld	tlast, r1
	ld	tsec, r1
	clr	rroll
	clr	rpitch
/ The main loop, once a frame. The keys set flags, which are dealt with
/ here: quit, jump, galactic jump. Then comes combat, movement, the test
/ for docking, and all the drawing.
gl1:
	calr	input
	ld	r0, quit
	test	r0
	jr	nz, gl9
	ld	r0, hypf
	test	r0
	jp	nz, ghyp
	ld	r0, galf
	test	r0
	jp	nz, ggal
	ld	r0, bench
	test	r0
	jr	nz, glm
	call	combat
	ld	r0, dead
	test	r0
	jp	nz, gdead
glm:
	call	moveall
	ld	r0, bench
	test	r0
	jr	nz, gl1a
	call	dockchk
	cp	r0, $1
	jr	z, gdock
	cp	r0, $2  / ran into the station
	jr	nz, gl1a
	clr	pspeed
	ldl	rr4, $m_hit
	calr	msg
	calr	bounce
gl1a:
	call	drawall
	call	dustdraw
	ld	r0, frame
	and	r0, $VSCN
	jr	nz, gl1s
	call	scanner
gl1s:
	calr	dash
	ld	r0, frame
	inc	r0, $1
	ld	frame, r0
	ld	r1, bench
	test	r1
	jr	z, gl2
	cp	r0, r1
	jr	uge, gl9
	jr	gl1
gl2:
	calr	pace
	jr	gl1
gl9:
	ldm	r8, (rr14), $6
	inc	r15, $12
	ret
gdock:
	clr	pspeed
	jp	pdock
/ gdead: the end of this commander
gdead:
	call	gcls
	ldl	rr4, $m_dead
	ld	r0, $240
	ld	r1, $40
	call	gtext
	ldl	rr4, $m_again
	ld	r0, $272
	ld	r1, $40
	call	gtext
gd1:
	call	key_
	cp	r1, $-1
	jr	z, gd1
	clr	pspeed
	jp	play
/ A jump. hypchk says whether the selected system can be reached.
ghyp:
	clr	hypf
	call	hypchk
	test	r0
	jr	z, gh1
	ldl	rr4, $m_here
	cp	r0, $1
	jr	z, gh0
	ldl	rr4, $m_range
gh0:
	calr	msg
	jr	gl1a
/ A galactic jump, if the drive is fitted.
ggal:
	clr	galf
	call	galjump
	test	r0
	jr	z, gg1
	ldl	rr4, $m_nogal
	calr	msg
	jp	gl1a
gg1:
	call	gcls
	call	objinit
	call	dustinit
	call	hudnew
	calr	arrivesc
	calr	dashinit
	ldl	rr4, $m_galjmp
	calr	msg
	jp	gl0
/ Arrived: empty space and set up the new system.
gh1:
	call	gcls
	call	objinit
	call	dustinit
	call	hudnew
	calr	arrivesc
	calr	dashinit
	ldl	rr4, $m_arrive
	calr	msg
	jp	gl0

/ title: a ship turning slowly over the game's name, until a key
title:
	call	gcls
	calr	deco
	call	gv3d
	call	objinit
	call	dustinit
	clr	pspeed
	clr	proll
	clr	ppitch
	ldb	rl0, $T_CORSAIR
	ldl	rr4, $0
	ldl	rr6, $0
	/ A Corsair 260 units ahead, turning about two of its axes.
	ldl	rr2, $260
	ld	r8, $220
	ld	r10, $140
	calr	place
	ldl	rr4, $t_name
	ld	r0, $560
	ld	r1, $54
	call	gtext
	ldl	rr4, $t_sub
	ld	r0, $600
	ld	r1, $47
	call	gtext
	ldl	rr4, $t_load
	ld	r0, $640
	ld	r1, $45
	call	gtext
	ldl	rr4, $t_key
	ld	r0, $700
	ld	r1, $54
	call	gtext
	call	msec_
	ld	tlast, r1
	ld	tsec, r1
/ Nothing else moves here, so the usual loop is cut down to this.
ti1:
	call	moveall
	call	drawall
	calr	pace
	call	key_
	cp	r1, $-1
	jr	z, ti1
	ret

/ deco: the fixed frame round a small view (nothing for the full one):
/ a dithered bezel, cockpit struts from the screen's corners, a scale
/ of ticks above and horizon marks at the sides.  Drawn once, outside
/ the view, so nothing ever erases it.
deco:
	ld	r0, $VX0
	test	r0
	ret	z
	pushl	(rr14), rr8
	pushl	(rr14), rr10
	call	gview
	clr	r0
	call	gmode
/ the bezel: a checkerboard 16 pixels wide (VX0 and VX1+1 are byte-
/ aligned), alternating 0xAA and 0x55 rows
	ld	r8, $VY0
	sub	r8, $16
	ld	r10, $VY1
	add	r10, $16
	ldb	rl4, $0xAA
/ One pixel row at a time. rl4 is the pattern, turned over after each row,
/ which gives the checkerboard.
de1:
	ld	r0, r8
	ld	r1, $VX0
	srl	r1, $3
	dec	r1, $2
	ld	r2, $2
	ld	r3, $1
	cp	r8, $VY0
	jr	lt, de2
	cp	r8, $VY1
	jr	gt, de2
/ beside the view: the two side strips
	pushl	(rr14), rr4
	call	gfill
	popl	rr4, (rr14)
	ld	r0, r8
	ld	r1, $VX1
	inc	r1, $1
	srl	r1, $3
	ld	r2, $2
	ld	r3, $1
	pushl	(rr14), rr4
	call	gfill
	popl	rr4, (rr14)
	jr	de3
/ above and below: right across
de2:
	ld	r2, $VW
	inc	r2, $1
	srl	r2, $3
	inc	r2, $4
	pushl	(rr14), rr4
	call	gfill
	popl	rr4, (rr14)
de3:
	comb	rl4
	inc	r8, $1
	cp	r8, r10
	jr	le, de1
/ the lines: inner and outer frame, struts, ticks and horizon marks
	ldl	rr10, $declines
/ Four words a line, up to the -1 at the end of the table.
de4:
	ld	r0, (rr10)
	cp	r0, $-1
	jr	z, de5
	inc	r11, $2
	ld	r1, (rr10)
	inc	r11, $2
	ld	r2, (rr10)
	inc	r11, $2
	ld	r3, (rr10)
	inc	r11, $2
	pushl	(rr14), rr10
	call	gline
	popl	rr10, (rr14)
	jr	de4
de5:
	ldl	rr4, $s_fwd
	ld	r0, $80
	ld	r1, $58
	call	gtext
	popl	rr10, (rr14)
	popl	rr8, (rr14)
	ret

/ bounce: push the station half as far away again
bounce:
	ld	r9, stslot
	ldl	rr2, objs+O_X(r9)
	ldl	rr4, rr2
	sral	rr4, $1
	addl	rr2, rr4
	ldl	objs+O_X(r9), rr2
	ldl	rr2, objs+O_Y(r9)
	ldl	rr4, rr2
	sral	rr4, $1
	addl	rr2, rr4
	ldl	objs+O_Y(r9), rr2
	ldl	rr2, objs+O_Z(r9)
	ldl	rr4, rr2
	sral	rr4, $1
	addl	rr2, rr4
	ldl	objs+O_Z(r9), rr2
	ret

/ msg: show the string rr4 on the dashboard's message line
msg:
	pushl	(rr14), rr4
	call	tclr
	popl	rr4, (rr14)
	call	tstr
	ld	r2, $60
	call	tpad
	ld	r0, $712
	ld	r1, $2
	jp	tout

/ pace: hold the frame rate to 30 a second and count frames a second
pace:
/ the clock ticks every 10 ms, so keep a running target (+33 ms a
/ frame) rather than waiting 33 ms from now, which would cap at 25 fps
/ Wait for the 33 ms to pass. The unsigned subtraction is right even when
/ the 16-bit clock wraps.
pc1:
	call	msec_
	ld	r0, r1
	sub	r0, tlast
	cp	r0, $33
	jr	ult, pc1
	ld	r2, tlast
	add	r2, $33
	cp	r0, $100
	jr	ult, pc2
	ld	r2, r1
/ More than 100 ms late: start again from now, rather than run too fast to
/ catch up. Once a second, work out the frames per second.
pc2:
	ld	tlast, r2
	ld	r0, r1
	sub	r0, tsec
	cp	r0, $1000
	ret	ult
	ld	tsec, r1
	ld	r0, frame
	ld	r1, r0
	sub	r1, fsec
	ld	fsec, r0
	ld	fps, r1
	ret

/ ------------------------------------------------------------------
/ input: read every waiting key; roll and pitch build up while keys
/ arrive (the keyboard repeats) and drift back to zero when they stop.
input:
	ld	r0, bench
	test	r0
	jr	z, in0
	ld	proll, $600
	ld	ppitch, $300
	ld	pspeed, $12
	ret
/ gotr and gotp note whether a roll or pitch key came in this frame.
in0:
	clr	gotr
	clr	gotp
in1:
	call	key_
	cp	r1, $-1
	jp	z, in8
	cpb	rl1, $44  / ,
	jr	z, inrl
	cpb	rl1, $60  / <
	jr	z, inrl
	cpb	rl1, $46  / .
	jr	z, inrr
	cpb	rl1, $62  / >
	jr	z, inrr
	cpb	rl1, $115  / s
	jr	z, inpu
	cpb	rl1, $120  / x
	jr	z, inpd
	cpb	rl1, $32  / space
	jr	z, infa
	cpb	rl1, $47  / slash
	jr	z, insl
	cpb	rl1, $97  / a: fire
	jr	nz, in1a
	ld	firek, $1
	jr	in1
in1a:
	cpb	rl1, $109  / m: missile
	jr	nz, in1b
	ld	missk, $1
	jr	in1
in1b:
	cpb	rl1, $104  / h: jump
	jr	nz, in1c
	ld	hypf, $1
	jp	in1
in1c:
	cpb	rl1, $101  / e: ECM
	jr	nz, in1d
	ld	ecmk, $1
	jp	in1
in1d:
	cpb	rl1, $103  / g: galactic jump
	jr	nz, in1q
	ld	galf, $1
	jp	in1
in1q:
	cpb	rl1, $113  / q: quit
	jp	nz, in1
	ld	quit, $1
	ret
/ Each key adds to the turn, so holding it down turns faster.
inrl:
	ld	r0, rroll
	sub	r0, $800
	ld	rroll, r0
	ld	gotr, $1
	jr	in1
inrr:
	ld	r0, rroll
	add	r0, $800
	ld	rroll, r0
	ld	gotr, $1
	jr	in1
inpu:
	ld	r0, rpitch
	add	r0, $600
	ld	rpitch, r0
	ld	gotp, $1
	jr	in1
inpd:
	ld	r0, rpitch
	sub	r0, $600
	ld	rpitch, r0
	ld	gotp, $1
	jp	in1
infa:
	ld	r0, pspeed
	add	r0, $2
	cp	r0, $MAXSPD
	jr	le, inf1
	ld	r0, $MAXSPD
inf1:
	ld	pspeed, r0
	jp	in1
insl:
	ld	r0, pspeed
	sub	r0, $2
	jr	ge, inf1
	clr	r0
	jr	inf1
in8:
/ clamp, decay, apply
	ld	r0, rroll
	ld	r1, $MAXROLL
	ld	r2, gotr
	calr	shape
	ld	rroll, r0
	ld	proll, r0
	ld	r0, rpitch
	ld	r1, $MAXPIT
	ld	r2, gotp
	calr	shape
	ld	rpitch, r0
	ld	ppitch, r0
	ret

/ shape: r0 = rate, r1 = limit, r2 = key seen -> r0 clamped, and moved
/ 120 towards zero when no key was seen
shape:
	cp	r0, r1
	jr	le, sh1
	ld	r0, r1
sh1:
	neg	r1
	cp	r0, r1
	jr	ge, sh2
	ld	r0, r1
sh2:
	test	r2
	ret	nz
	test	r0
	ret	z
	jr	mi, sh3
	sub	r0, $120
	ret	pl
	clr	r0
	ret
sh3:
	add	r0, $120
	ret	mi
	clr	r0
	ret

/ ------------------------------------------------------------------
/ demo: a station, some ships and a planet to fly around
demo:
	ld	r0, scene
	cp	r0, $2
	jr	nz, demo0
/ scene 2: close to the station, slot ahead
	calr	arrivesc
	ld	r9, stslot
	ldl	rr2, $0
	ldl	objs+O_X(r9), rr2
	ldl	objs+O_Y(r9), rr2
	ldl	rr2, $450
	ldl	objs+O_Z(r9), rr2
	ret
/ Scene 0: many ships near by, for the slowest case.
demo0:
	test	r0
	jp	nz, demo1
	ldb	rl0, $T_HUB
	ldl	rr4, $0
	ldl	rr6, $0
	ldl	rr2, $2400
	ld	r8, $300
	clr	r10
	calr	place
	ldb	rl0, $T_MULE
	ldl	rr4, $-400
	ldl	rr6, $0
	ldl	rr2, $900
	clr	r8
	ld	r10, $200
	calr	place
	ld	objs+O_SPD(r9), $2
	ldb	rl0, $T_WASP
	ldl	rr4, $300
	ldl	rr6, $120
	ldl	rr2, $700
	ld	r8, $500
	ld	r10, $-300
	calr	place
	ldb	rl0, $T_CORSAIR
	ldl	rr4, $150
	ldl	rr6, $-200
	ldl	rr2, $1300
	ld	r8, $-250
	clr	r10
	calr	place
	ldb	rl0, $T_KESTREL
	ldl	rr4, $-150
	ldl	rr6, $160
	ldl	rr2, $500
	clr	r8
	ld	r10, $400
	calr	place
	ldb	rl0, $T_SHARD
	ldl	rr4, $700
	ldl	rr6, $0
	ldl	rr2, $2000
	ld	r8, $150
	ld	r10, $100
	calr	place
	ldb	rl0, $T_PLANET
	ldl	rr4, $-60000
	ldl	rr6, $40000
	ldl	rr2, $100000
	clr	r8
	clr	r10
	calr	place
	ld	objs+O_R(r9), $24000
	ret

/ scene 1: a typical arrival - station ahead, a trader and a pirate
/ a little way off, the planet beyond
demo1:
	ldb	rl0, $T_HUB
	ldl	rr4, $-300
	ldl	rr6, $100
	ldl	rr2, $5000
	ld	r8, $300
	clr	r10
	calr	place
	ldb	rl0, $T_MULE
	ldl	rr4, $600
	ldl	rr6, $-200
	ldl	rr2, $2600
	clr	r8
	ld	r10, $100
	calr	place
	ld	objs+O_SPD(r9), $3
	ldb	rl0, $T_WASP
	ldl	rr4, $-500
	ldl	rr6, $250
	ldl	rr2, $1800
	ld	r8, $400
	ld	r10, $-200
	calr	place
	ldb	rl0, $T_PLANET
	ldl	rr4, $-20000
	ldl	rr6, $8000
	ldl	rr2, $90000
	clr	r8
	clr	r10
	calr	place
	ld	objs+O_R(r9), $24000
	ret

/ launchsc: just out of the slot, the station behind, the planet ahead
launchsc:
	ldb	rl0, $T_HUB
	ldl	rr4, $0
	ldl	rr6, $0
	ldl	rr2, $-330
	ld	r8, $300
	clr	r10
	calr	place
	ld	stslot, r9
	ldb	rl0, $T_LANCER
	ldl	rr4, $900
	ldl	rr6, $200
	ldl	rr2, $2500
	clr	r8
	clr	r10
	calr	place
	ldb	objs+O_AI(r9), $AI_POLICE
	ldb	rl0, $T_PLANET
	ldl	rr4, $-20000
	ldl	rr6, $8000
	ldl	rr2, $90000
	clr	r8
	clr	r10
	calr	place
	ld	objs+O_R(r9), $24000
	ld	pspeed, $8
	ret

/ arrivesc: out of the jump with the planet ahead and the station
/ between, its slot towards us
arrivesc:
	ldb	rl0, $T_PLANET
	ldl	rr4, $0
	ldl	rr6, $0
	ldl	rr2, $60000
	clr	r8
	clr	r10
	calr	place
	ld	objs+O_R(r9), $24000
	ldb	rl0, $T_HUB
	ldl	rr4, $2000
	ldl	rr6, $-800
	ldl	rr2, $16000
	ld	r8, $300
	clr	r10
	calr	place
	ld	stslot, r9
	ld	objs+O_NZ(r9), $-16384
	ld	objs+O_SX(r9), $-16384
	ldb	rl0, $T_MULE
	ldl	rr4, $-1500
	ldl	rr6, $600
	ldl	rr2, $9000
	clr	r8
	ld	r10, $100
	calr	place
	ld	objs+O_SPD(r9), $3
	ldb	objs+O_AI(r9), $AI_TRADER
	ldb	rl0, $T_LANCER
	ldl	rr4, $2600
	ldl	rr6, $-500
	ldl	rr2, $15000
	clr	r8
	clr	r10
	calr	place
	ldb	objs+O_AI(r9), $AI_POLICE
	ld	pspeed, $12
	ret

/ place: new object rl0 at (rr4, rr6, rr2), roll rate r8, pitch r10
place:
	pushl	(rr14), rr2
	pushl	(rr14), rr4
	pushl	(rr14), rr6
	call	objnew
	popl	rr6, (rr14)
	popl	rr4, (rr14)
	popl	rr2, (rr14)
	cp	r9, $-1
	ret	z
	ldl	objs+O_X(r9), rr4
	ldl	objs+O_Y(r9), rr6
	ldl	objs+O_Z(r9), rr2
	ld	objs+O_RR(r9), r8
	ld	objs+O_PR(r9), r10
	ret

/ ------------------------------------------------------------------
/ the dashboard (rows 512-799)
/ Draw the parts of the dashboard that do not change. The values follow in
/ dash, which draws only those that differ from the last time.
dashinit:
	ld	r0, $514
	clr	r1
	ld	r2, $128
	ld	r3, $2
	ldb	rl4, $0xFF
	call	gfill
	ld	r0, $528
	ld	r1, $2
	ldl	rr4, $s_title
	call	gtext
	ld	r0, bench
	test	r0
	jr	nz, dsi1
	/ The name of the system and the fuel, on the title line.
	call	tclr
	ld	r9, cursys
	call	sysname
	ld	r2, $20
	call	tpad
	ldl	rr4, $s_fuel
	call	tstr
	ld	r2, fuel
	call	tfuel
	ldl	rr4, $s_ly
	call	tstr
	ld	r0, $528
	ld	r1, $24
	call	tout
dsi1:
	ldl	rr4, $s_speed
	ld	r0, $552
	calr	dlabel
	ldl	rr4, $s_fore
	ld	r0, $572
	calr	dlabel
	ldl	rr4, $s_aft
	ld	r0, $592
	calr	dlabel
	ldl	rr4, $s_energy
	ld	r0, $612
	calr	dlabel
	ldl	rr4, $s_stat
	ld	r0, $636
	calr	dlabel
	ldl	rr4, $s_keys
	ld	r0, $668
	calr	dlabel
	ldl	rr4, $s_keys2
	ld	r0, $684
	calr	dlabel
/ the scanner's frame, and the player at its centre
	clr	r0
	ld	r1, $512
	ld	r2, $1023
	ld	r3, $799
	call	gwin
	clr	r0
	call	gmode
	ld	r0, $640
	ld	r1, $528
	ld	r2, $1015
	ld	r3, r1
	call	gline
	ld	r0, $1015
	ld	r1, $528
	ld	r2, r0
	ld	r3, $783
	call	gline
	ld	r0, $1015
	ld	r1, $783
	ld	r2, $640
	ld	r3, r1
	call	gline
	ld	r0, $640
	ld	r1, $783
	ld	r2, r0
	ld	r3, $528
	call	gline
	/ A small arrow in the middle of the scanner is the player.
	ld	r0, $824
	ld	r1, $660
	ld	r2, $828
	ld	r3, $652
	call	gline
	ld	r0, $828
	ld	r1, $652
	ld	r2, $832
	ld	r3, $660
	call	gline
	calr	deco
	call	gv3d
	/ Forget the values shown, so that dash draws them all.
	ld	r0, $-1
	ld	lspd, r0
	ld	lfsh, r0
	ld	lash, r0
	ld	lenr, r0
	ld	lmis, r0
	ld	lleg, r0
	ld	lfps, r0
	ret

/ A label at the left edge of row r0.
dlabel:
	ld	r1, $2
	jp	gtext

/ bar: r0 = row, r2 = 0..255 drawn as a bar of r2/8 bytes at column 10
bar:
	push	(rr14), r2
	push	(rr14), r0
	ld	r1, $10
	ld	r2, $32
	ld	r3, $8
	ldb	rl4, $0
	call	gfill
	pop	r0, (rr14)
	pop	r2, (rr14)
	srl	r2, $3
	test	r2
	ret	z
	ld	r1, $10
	ld	r3, $8
	ldb	rl4, $0xFF
	jp	gfill

/ Each value has a copy of what is on the screen: lspd for the speed, lfsh
/ and lash for the shields, and so on.
dash:
	ld	r2, pspeed
	cp	r2, lspd
	jr	z, da1
	ld	lspd, r2
	sll	r2, $2
	ld	r0, $556
	calr	bar
da1:
	ld	r2, fsh
	cp	r2, lfsh
	jr	z, da2
	ld	lfsh, r2
	ld	r0, $576
	calr	bar
da2:
	ld	r2, ash
	cp	r2, lash
	jr	z, da3
	ld	lash, r2
	ld	r0, $596
	calr	bar
da3:
	ld	r2, energy
	cp	r2, lenr
	jr	z, da4
	ld	lenr, r2
	ld	r0, $616
	calr	bar
da4:
	ld	r2, nmiss
	cp	r2, lmis
	jr	z, da5
	ld	lmis, r2
	ld	r0, $636
	ld	r1, $12
	ld	r3, $1
	call	gnum
/ Below 32 the legal record is clean, below 96 an offender.
da5:
	ld	r2, legal
	cp	r2, lleg
	jr	z, da6
	ld	lleg, r2
	ldl	rr4, $s_clean
	cp	r2, $32
	jr	lt, da5a
	ldl	rr4, $s_off
	cp	r2, $96
	jr	lt, da5a
	ldl	rr4, $s_fug
da5a:
	ld	r0, $636
	ld	r1, $26
	call	gtext
da6:
	ld	r2, fps
	cp	r2, lfps
	ret	z
	ld	lfps, r2
	ld	r0, $636
	ld	r1, $49
	ld	r3, $3
	jp	gnum

s_fore:	.ascii	"FORE"
	.byte	0
s_aft:	.ascii	"AFT"
	.byte	0
s_energy:	.ascii	"ENERGY"
	.byte	0
s_stat:	.ascii	"MISSILES     LEGAL                  FPS"
	.byte	0
s_clean:	.ascii	"Clean    "
	.byte	0
s_off:	.ascii	"Offender "
	.byte	0
s_fug:	.ascii	"Fugitive "
	.byte	0
m_dead:	.ascii	"Your ship has been destroyed."
	.byte	0
m_again:	.ascii	"Press a key.  Your last saved commander"
	.ascii	" flies again."
	.byte	0
s_title:
	.ascii	"FARHAUL   "
	.byte	0
s_speed:
	.ascii	"SPEED"
	.byte	0
s_fps:
	.ascii	"FPS"
	.byte	0
s_keys:
	.ascii	"< > roll   S X pitch   SPACE faster   / "
	.ascii	"slower"
	.byte	0
s_keys2:
	.ascii	"A fire   M missile   E ECM   H jump   G "
	.ascii	"galactic jump   Q quit"
	.byte	0

s_fwd:	.ascii	"FORWARD VIEW"
	.byte	0
	.even
/ deco's lines, x0 y0 x1 y1, for the 640x256 view at (192, 128)
declines:
	.word	191, 127, 832, 127, 832, 127, 832, 384
	.word	832, 384, 191, 384, 191, 384, 191, 127
	.word	175, 111, 848, 111, 848, 111, 848, 400
	.word	848, 400, 175, 400, 175, 400, 175, 111
	.word	0, 0, 175, 111, 40, 0, 207, 111
	.word	1023, 0, 848, 111, 983, 0, 816, 111
	.word	0, 511, 175, 400, 40, 511, 207, 400
	.word	1023, 511, 848, 400, 983, 511, 816, 400
	.word	160, 256, 172, 256, 851, 256, 863, 256
	.word	192, 104, 192, 108, 256, 104, 256, 108
	.word	320, 104, 320, 108, 384, 104, 384, 108
	.word	448, 104, 448, 108, 512, 100, 512, 108
	.word	576, 104, 576, 108, 640, 104, 640, 108
	.word	704, 104, 704, 108, 768, 104, 768, 108
	.word	832, 104, 832, 108
	.word	-1
s_fuel:	.ascii	"FUEL "
	.byte	0
s_ly:	.ascii	" ly"
	.byte	0
m_launch:	.ascii	"Launched.  Turn round and line up with t"
	.ascii	"he slot to dock."
	.byte	0
m_hit:	.ascii	"Hit the station!"
	.byte	0
m_here:	.ascii	"Choose another system on the chart first"
	.ascii	"."
	.byte	0
m_range:	.ascii	"Out of range."
	.byte	0
m_nogal:	.ascii	"No galactic drive fitted."
	.byte	0
m_galjmp:	.ascii	"Galactic jump complete.  A new chart."
	.byte	0
t_name:	.ascii	"F  A  R  H  A  U  L"
	.byte	0
t_sub:	.ascii	"Trading and combat among the stars"
	.byte	0
t_load:	.ascii	"Docked, press S to save the commander."
	.byte	0
t_key:	.ascii	"Press a key to begin"
	.byte	0
m_arrive:	.ascii	"Jump complete.  The station is ahead."
	.byte	0

	.prvd
	.even
bench:	.word	0  / frames to run, 0 = play
scene:	.word	0  / special start, 0 = normal
quit:	.word	0
tlast:	.word	0  / clock at the last frame
tsec:	.word	0  / clock at the last full second
fsec:	.word	0  / frame number then
fps:	.word	0  / frames per second
lfps:	.word	-1  / values shown on the dashboard
lspd:	.word	-1
lfsh:	.word	-1
lash:	.word	-1
lenr:	.word	-1
lmis:	.word	-1
lleg:	.word	-1
rroll:	.word	0  / turn built up by the keys
rpitch:	.word	0
gotr:	.word	0  / a key was seen this frame
gotp:	.word	0
hypf:	.word	0  / jump asked for
galf:	.word	0  / galactic jump asked for

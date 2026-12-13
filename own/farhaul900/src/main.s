/ main.s - Farhaul: the game loop, controls and the dashboard.

	.shri
	.globl	game_, key_, msec_
	.globl	ginit, gcls, gview, gwin, gline, gtext, gnum, gfill, gclrows
	.globl	objinit, objnew, moveall, drawall, dustinit, dustdraw, rnd
	.globl	objs, pspeed, proll, ppitch, frame

MAXSPD	= 40
MAXROLL	= 2400
MAXPIT	= 1600

/ game_(bench): bench = 0 to play, or the number of frames to run with
/ fixed controls (for timing) before returning.
game_:
	ld	r0, 4(r15)
	ld	r1, 6(r15)
	dec	r15, $12
	ldm	(rr14), r8, $6
	ld	bench, r0
	ld	scene, r1
	call	ginit
	call	gcls
	call	gview
	call	objinit
	call	dustinit
	calr	demo
	calr	dashinit
	call	msec_
	ld	tlast, r1
	ld	tsec, r1
gl1:
	calr	input
	ld	r0, quit
	test	r0
	jr	nz, gl9
	call	moveall
	call	drawall
	call	dustdraw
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

/ pace: hold the frame rate to 30 a second and count frames a second
pace:
pc1:
	call	msec_
	ld	r0, r1
	sub	r0, tlast
	cp	r0, $33
	jr	ult, pc1
	ld	tlast, r1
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
in0:
	clr	gotr
	clr	gotp
in1:
	call	key_
	cp	r1, $-1
	jr	z, in8
	cpb	rl1, $44
	jr	z, inrl
	cpb	rl1, $60
	jr	z, inrl
	cpb	rl1, $46
	jr	z, inrr
	cpb	rl1, $62
	jr	z, inrr
	cpb	rl1, $115
	jr	z, inpu
	cpb	rl1, $120
	jr	z, inpd
	cpb	rl1, $32
	jr	z, infa
	cpb	rl1, $47
	jr	z, insl
	cpb	rl1, $113
	jr	nz, in1
	ld	quit, $1
	ret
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
	jr	in1
infa:
	ld	r0, pspeed
	add	r0, $2
	cp	r0, $MAXSPD
	jr	le, inf1
	ld	r0, $MAXSPD
inf1:
	ld	pspeed, r0
	jr	in1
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
	ld	r0, $560
	ld	r1, $2
	ldl	rr4, $s_speed
	call	gtext
	ld	r0, $592
	ld	r1, $2
	ldl	rr4, $s_fps
	call	gtext
	ld	r0, $624
	ld	r1, $2
	ldl	rr4, $s_keys
	call	gtext
	ld	lspd, $-1
	ret

dash:
/ speed bar: 4 pixels a unit, at byte column 10
	ld	r0, pspeed
	cp	r0, lspd
	jr	z, da1
	ld	lspd, r0
	ld	r0, $564
	ld	r1, $10
	ld	r2, $20
	ld	r3, $8
	ldb	rl4, $0
	call	gfill
	ld	r2, pspeed
	srl	r2, $1
	test	r2
	jr	z, da1
	ld	r0, $564
	ld	r1, $10
	ld	r3, $8
	ldb	rl4, $0xFF
	call	gfill
da1:
	ld	r2, fps
	cp	r2, lfps
	ret	z
	ld	lfps, r2
	ld	r0, $592
	ld	r1, $10
	ld	r3, $3
	call	gnum
	ret

s_title:
	.ascii	"FARHAUL  -  flight test"
	.byte	0
s_speed:
	.ascii	"SPEED"
	.byte	0
s_fps:
	.ascii	"FPS"
	.byte	0
s_keys:
	.ascii	"< > roll   S X pitch   SPACE faster   / slower   Q quit"
	.byte	0

	.prvd
	.even
bench:	.word	0
scene:	.word	0
quit:	.word	0
tlast:	.word	0
tsec:	.word	0
fsec:	.word	0
fps:	.word	0
lfps:	.word	-1
lspd:	.word	-1
rroll:	.word	0
rpitch:	.word	0
gotr:	.word	0
gotp:	.word	0

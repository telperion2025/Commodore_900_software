/ eng.s - Farhaul 3D engine: objects, motion, wireframe rendering.
/
/ Everything lives in the player's frame (x right, y up, z ahead):
/ each frame the player's speed and turn are applied to every object,
/ so the camera is always at the origin looking down +z.
/ Hidden lines: a face is drawn when the camera is in front of its
/ plane; an edge is drawn when either of its faces is.

	/  How the parts work together, once a frame:
	/    moveall   moves and turns every object (the player never moves)
	/    drawall   builds each object's lines, erases what has changed and
	/              draws it again
	/    dustdraw  does the same for the specks of dust
	/  Angles are small enough that sin a = a and cos a = 1. The two halves
	/  of each rotation use the new value of the first half in the second,
	/  which keeps the length of a vector from growing.
	/  Vectors are in 1.14 fixed point: 16384 stands for 1.
	/  r9 is the offset of the current object in objs nearly everywhere.
	.shri
	.globl	objinit, objnew, objfree, moveall, drawall, dustinit, dustdraw
	.globl	gline, gplot, gmode, gbox, models, modelsf, proj
	.globl	objs, pspeed, proll, ppitch, frame
	.globl	lfire, projsafe

/ ------------------------------------------------------------------
/ objinit: empty every slot
objinit:
	clr	r9
oi1:
	ldb	objs+O_TYPE(r9), $0xFF
	clr	objs+O_NL(r9)
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jr	ult, oi1
	ret

/ objnew: rl0 = type -> r9 = slot offset, or -1 when every slot is full.
/ The new object sits at the origin, facing +z, at rest.
objnew:
	clr	r9
/ A free slot still has lines on the screen until the next drawall, so such
/ a slot is passed over.
on1:
	cpb	objs+O_TYPE(r9), $0xFF
	jr	nz, on2
	ld	r1, objs+O_NL(r9)
	test	r1
	jr	z, on3
on2:
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jr	ult, on1
	ld	r9, $-1
	ret
/ Clear the record, then give it straight axes and full energy.
on3:
	ldb	objs+O_TYPE(r9), rl0
	clrb	objs+O_FL(r9)
	ld	r2, r9
	ld	r1, $31		/ OSZ/2 - 1 (as has no operator precedence)
	clr	objs+2(r2)
	inc	r2, $2
	dec	r1, $1
on4:
	clr	objs+2(r2)
	inc	r2, $2
	djnz	r1, on4
	ld	r1, $16384
	ld	objs+O_NZ(r9), r1
	ld	objs+O_RY(r9), r1
	ld	objs+O_SX(r9), r1
	ld	objs+O_EN(r9), $255
	cpb	rl0, $T_PLANET
	jr	uge, on5
	ldb	rh0, $0
	sll	r0, $2
	ld	r1, r0
	/ The radius is at offset 4 of the model.
	ldl	rr2, models(r1)
	inc	r3, $4
	ld	r0, (rr2)
	ld	objs+O_R(r9), r0
on5:
	ret

/ objfree: r9 = slot.  The slot's lines are erased by the next drawall.
objfree:
	ldb	objs+O_TYPE(r9), $0xFF
	ret

/ ------------------------------------------------------------------
/ moveall: one frame of motion for every object
moveall:
	pushl	(rr14), rr8
	pushl	(rr14), rr10
	pushl	(rr14), rr12
	clr	r9
ma1:
	cpb	objs+O_TYPE(r9), $0xFF
	jp	z, ma9
	cpb	objs+O_TYPE(r9), $T_HUD
	jp	z, ma9
/ own motion: pos += nose * speed
	ld	r6, objs+O_SPD(r9)
	test	r6
	jr	z, ma2
	sll	r6, $2
	ld	r12, r9
	ld	r10, r9
	ld	r13, $3
/ The speed was multiplied by 4 above, since the vectors have 14 bits after
/ the point and only the high word of the product is used.
ma1a:
	ld	r1, objs+O_NX(r12)
	mult	rr0, r6
	ld	r3, r0
	exts	rr2
	ldl	rr4, objs+O_X(r10)
	addl	rr4, rr2
	ldl	objs+O_X(r10), rr4
	inc	r12, $2
	inc	r10, $4
	djnz	r13, ma1a
ma2:
/ own roll about the nose: side -= k roof, roof += k side
	ld	r8, objs+O_RR(r9)
	test	r8
	jr	z, ma3
	ld	r12, r9
	add	r12, $O_SX
	ld	r13, r9
	add	r13, $O_RX
	calr	vrot3
ma3:
/ own pitch: roof -= k nose, nose += k roof
	ld	r8, objs+O_PR(r9)
	test	r8
	jr	z, ma4
	ld	r12, r9
	add	r12, $O_RX
	ld	r13, r9
	add	r13, $O_NX
	calr	vrot3
ma4:
/ the player's motion: z -= speed
	ldl	rr2, objs+O_Z(r9)
	ld	r5, pspeed
	exts	rr4
	subl	rr2, rr4
	ldl	objs+O_Z(r9), rr2
/ the player's roll: x -= k y, y += k x
	ld	r8, proll
	test	r8
	jr	z, ma5
	ld	r12, r9
	add	r12, $O_X
	ld	r13, r9
	add	r13, $O_Y
	calr	lrot2
	ld	r12, r9
	add	r12, $O_NX
	ld	r13, r9
	add	r13, $O_NY
	calr	vrot3v
ma5:
/ the player's pitch: y -= k z, z += k y
	ld	r8, ppitch
	test	r8
	jr	z, ma9
	ld	r12, r9
	add	r12, $O_Y
	ld	r13, r9
	add	r13, $O_Z
	calr	lrot2
	ld	r12, r9
	add	r12, $O_NY
	ld	r13, r9
	add	r13, $O_NZ
	calr	vrot3v
ma9:
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jp	ult, ma1
	popl	rr12, (rr14)
	popl	rr10, (rr14)
	popl	rr8, (rr14)
	ret

/ rot2: word A at objs(r12) -= hi(k*B); word B at objs(r13) += hi(k*A).
/ k = r8.  (0.16 fixed point angle; the high word of the product)
rot2:
	ld	r1, objs(r13)
	mult	rr0, r8
	ld	r2, objs(r12)
	sub	r2, r0
	ld	objs(r12), r2
	ld	r1, r2
	mult	rr0, r8
	ld	r2, objs(r13)
	add	r2, r0
	ld	objs(r13), r2
	ret

/ vrot3: rot2 on the x, y and z words of two vectors (A at r12, B at r13)
vrot3:
	calr	rot2
	inc	r12, $2
	inc	r13, $2
	calr	rot2
	inc	r12, $2
	inc	r13, $2
	jr	rot2

/ vrot3v: rot2 between two components (A at r12, B at r13) of each of
/ the nose, roof and side vectors (6 bytes apart)
vrot3v:
	calr	rot2
	add	r12, $6
	add	r13, $6
	calr	rot2
	add	r12, $6
	add	r13, $6
	jr	rot2

/ lrot2: the same for longs: A -= hi(k*B), B += hi(k*A)  (k = r8)
/ Positions are longs. Near objects fit in 16 bits, where a multiplication
/ takes far less time.
lrot2:
/ both within +-16384: 16-bit products
	ldl	rr2, objs(r12)
	addl	rr2, $16384
	cpl	rr2, $32768
	jr	uge, lr2
	ldl	rr2, objs(r13)
	addl	rr2, $16384
	cpl	rr2, $32768
	jr	uge, lr2
	ld	r1, objs+2(r13)
	mult	rr0, r8
	ld	r3, objs+2(r12)
	sub	r3, r0
	exts	rr2
	ldl	objs(r12), rr2
	ld	r1, r3
	mult	rr0, r8
	ld	r3, objs+2(r13)
	add	r3, r0
	exts	rr2
	ldl	objs(r13), rr2
	ret
/ The long way: rq0 is the 64-bit product, and the longword from r1 and r2
/ is the product shifted down by 16.
lr2:
	ldl	rr2, objs(r13)
	ld	r5, r8
	exts	rr4
	multl	rq0, rr4
	ld	r7, r2
	ld	r6, r1
	ldl	rr4, objs(r12)
	subl	rr4, rr6
	ldl	objs(r12), rr4
	ldl	rr2, rr4
	ld	r5, r8
	exts	rr4
	multl	rq0, rr4
	ld	r7, r2
	ld	r6, r1
	ldl	rr4, objs(r13)
	addl	rr4, rr6
	ldl	objs(r13), rr4
	ret

/ ------------------------------------------------------------------
/ drawall: render every object in two passes.  The first pass builds
/ each object's new lines and, when they differ from the ones on
/ screen, erases the old picture.  The second pass draws the changed
/ objects, and the unchanged ones that an erase may have cut into.
/ All erasing comes before all drawing, so one object's erase never
/ eats into another's fresh picture.
drawall:
	pushl	(rr14), rr8
	pushl	(rr14), rr10
	pushl	(rr14), rr12
	clr	nerase
	clr	r9
/ First pass. tmpn is the number of lines in tmpl, the new picture.
da1:
	clr	tmpn
	cpb	objs+O_TYPE(r9), $0xFF
	jr	z, da2
/ beyond VFAR units an object is redrawn every other frame (alternate
/ slots on alternate frames); what is skipped stays on the screen
	ld	r0, r9
	srl	r0, $6
	add	r0, frame
	bit	r0, $0
	jr	z, da1b
	ld	r0, objs+O_NL(r9)
	test	r0
	jr	z, da1b
	testb	objs+O_EX(r9)
	jr	nz, da1b
/ a ship firing this frame is always built: the beam lasts one frame
	bitb	objs+O_FL(r9), $3
	jr	nz, da1b
	ldl	rr2, objs+O_Z(r9)
	cpl	rr2, $VFAR
	jr	lt, da1b
	clrb	objs+O_DW(r9)
	jr	da2a
da1b:
	calr	build
da2:
	calr	erase
da2a:
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jr	ult, da1
	clr	r9
/ Second pass.
da3:
	calr	drawsl
	add	r9, $OSZ
	cp	r9, $NOBJ*OSZ
	jr	ult, da3
	popl	rr12, (rr14)
	popl	rr10, (rr14)
	popl	rr8, (rr14)
	ret

/ erase: compare tmpl with slot r9's lines on screen.  Unchanged:
/ clear O_DW and leave the screen alone.  Changed: erase the old
/ picture (by its box when that is cheaper than line by line), note
/ the erased box, then keep tmpl with its box and cost and set O_DW.
erase:
	ld	r11, tmpn
	ld	r12, objs+O_NL(r9)
	ld	r13, r9
	add	r13, r13
	add	r13, r9
	add	r13, r13
	cp	r11, r12
	jr	nz, er1
	test	r11
	jp	z, er0
	clr	r10
	ld	r8, r13
/ The same number of lines: compare all the coordinates.
ec1:
	ld	r0, tmpl(r10)
	cp	r0, lbuf(r8)
	jr	nz, er1
	ld	r0, tmpl+2(r10)
	cp	r0, lbuf+2(r8)
	jr	nz, er1
	ld	r0, tmpl+4(r10)
	cp	r0, lbuf+4(r8)
	jr	nz, er1
	ld	r0, tmpl+6(r10)
	cp	r0, lbuf+6(r8)
	jr	nz, er1
	add	r10, $8
	add	r8, $8
	djnz	r11, ec1
	clrb	objs+O_DW(r9)
	ret
/ r13 = slot * 384 is this object's place in lbuf (r9 = slot * 64, times
/ 6). r0 to r3 become the box of the old picture, cut to the view.
er1:
	test	r12
	jp	z, ep0
	ld	r0, objs+O_BX0(r9)
	ld	r1, objs+O_BY0(r9)
	ld	r2, objs+O_BX1(r9)
	ld	r3, objs+O_BY1(r9)
	cp	r0, $VX0
	jr	ge, fb1
	ld	r0, $VX0
fb1:
	cp	r1, $VY0
	jr	ge, fb2
	ld	r1, $VY0
fb2:
	cp	r2, $VX1
	jr	le, fb3
	ld	r2, $VX1
fb3:
	cp	r3, $VY1
	jr	le, fb4
	ld	r3, $VY1
/ Note the box in ebox. Then choose: clearing the box costs rows * (bytes +
/ 5) / 4 in units of 40 cycles, and clearing the lines costs O_LC.
fb4:
	ld	r4, r3
	sub	r4, r1
	jp	mi, ep0
	inc	r4, $1
	ld	r5, r2
	sra	r5, $3
	ld	r6, r0
	sra	r6, $3
	sub	r5, r6
	jp	mi, ep0
	ld	r6, nerase
	sll	r6, $3
	ld	ebox(r6), r0
	ld	ebox+2(r6), r1
	ld	ebox+4(r6), r2
	ld	ebox+6(r6), r3
	inc	nerase, $1
	add	r5, $6
	mult	rr4, r4
	srl	r5, $2
	test	r4
	jr	z, fb4a
	ld	r5, $-1
fb4a:
	cp	r5, objs+O_LC(r9)
	jr	uge, fb5
	call	gbox
	jr	ep0
/ Draw the old lines again with the pixels cleared.
fb5:
	ld	r0, $1
	call	gmode
	ld	r10, r13
fl1:
	ld	r0, lbuf(r10)
	ld	r1, lbuf+2(r10)
	ld	r2, lbuf+4(r10)
	ld	r3, lbuf+6(r10)
	call	gline
	add	r10, $8
	djnz	r12, fl1
	clr	r0
	call	gmode
/ keep the new lines, finding their box and erase cost on the way
/ (about 40 cycles a pixel and 300 a line, in units of 40)
ep0:
	ld	r11, tmpn
	ld	objs+O_NL(r9), r11
	test	r11
	jr	z, er0
	ldb	objs+O_DW(r9), $1
	ld	r4, $32767
	ld	r5, $-32768
	ld	r6, r4
	ld	r7, r5
	clr	r8
	clr	r12
/ Copy a line to lbuf and widen the box: r4 to r7 are the smallest and
/ largest x, then the smallest and largest y.
ep1:
	ld	r0, tmpl(r12)
	ld	lbuf(r13), r0
	ld	r1, tmpl+2(r12)
	ld	lbuf+2(r13), r1
	ld	r2, tmpl+4(r12)
	ld	lbuf+4(r13), r2
	ld	r3, tmpl+6(r12)
	ld	lbuf+6(r13), r3
	cp	r0, r2
	jr	le, ep2
	ex	r0, r2
ep2:
	cp	r0, r4
	jr	ge, ep3
	ld	r4, r0
ep3:
	cp	r2, r5
	jr	le, ep4
	ld	r5, r2
ep4:
	sub	r2, r0
	cp	r1, r3
	jr	le, ep5
	ex	r1, r3
ep5:
	cp	r1, r6
	jr	ge, ep6
	ld	r6, r1
ep6:
	cp	r3, r7
	jr	le, ep7
	ld	r7, r3
ep7:
	sub	r3, r1
	cp	r2, r3
	jr	ge, ep7a
	ld	r2, r3
/ A line has as many pixels as its longer side, up to the screen's width;
/ the 8 stands for the fixed cost of a line.
ep7a:
	cp	r2, $1024
	jr	ule, ep8
	ld	r2, $1024
ep8:
	add	r2, $8
	add	r8, r2
	add	r12, $8
	add	r13, $8
	djnz	r11, ep1
	ld	objs+O_BX0(r9), r4
	ld	objs+O_BX1(r9), r5
	ld	objs+O_BY0(r9), r6
	ld	objs+O_BY1(r9), r7
	ld	objs+O_LC(r9), r8
	ret
er0:
	clrb	objs+O_DW(r9)
	ret

/ drawsl: draw slot r9's kept lines if they changed, or if they are
/ unchanged but overlap a box erased this frame.
drawsl:
	ld	r11, objs+O_NL(r9)
	test	r11
	ret	z
	testb	objs+O_DW(r9)
	jr	nz, ds3
	ld	r10, nerase
	test	r10
	ret	z
	clr	r8
/ Does the object's box touch any erased box?
ds1:
	ld	r0, ebox(r8)
	cp	r0, objs+O_BX1(r9)
	jr	gt, ds2
	ld	r0, ebox+4(r8)
	cp	r0, objs+O_BX0(r9)
	jr	lt, ds2
	ld	r0, ebox+2(r8)
	cp	r0, objs+O_BY1(r9)
	jr	gt, ds2
	ld	r0, ebox+6(r8)
	cp	r0, objs+O_BY0(r9)
	jr	ge, ds3
ds2:
	add	r8, $8
	djnz	r10, ds1
	ret
/ Draw all its lines.
ds3:
	ld	r13, r9
	add	r13, r13
	add	r13, r9
	add	r13, r13
ds4:
	ld	r0, lbuf(r13)
	ld	r1, lbuf+2(r13)
	ld	r2, lbuf+4(r13)
	ld	r3, lbuf+6(r13)
	call	gline
	add	r13, $8
	djnz	r11, ds4
	ret

/ emit: add the line (r0,r1)-(r2,r3) to tmpl.  Clobbers r4, r5.
emit:
	ld	r4, tmpn
	cp	r4, $MAXL
	ret	uge
	ld	r5, r4
	sll	r5, $3
	ld	tmpl(r5), r0
	ld	tmpl+2(r5), r1
	ld	tmpl+4(r5), r2
	ld	tmpl+6(r5), r3
	inc	r4, $1
	ld	tmpn, r4
	ret

/ The eight directions of an explosion's spokes, 8 units long.
sp8:
	.word	8, 0, 6, 6, 0, 8, -6, 6, -8, 0, -6, -6, 0, -8, 6, -6

/ proj: r0 = x, r1 = y, r2 = z (z >= NEAR, |x|,|y| <= 16z)
/ -> r0, r1 = screen x, y.  Clobbers r4, r5.
/ screen = centre + coordinate * 2^VSH / z. y grows downwards on the screen
/ and upwards in space.
proj:
	ld	r5, r0
	exts	rr4
	slal	rr4, $VSH
	div	rr4, r2
	add	r5, $VCX
	ld	r0, r5
	ld	r5, r1
	exts	rr4
	slal	rr4, $VSH
	div	rr4, r2
	ld	r1, $VCY
	sub	r1, r5
	ret

/ fit16: is the long rr2 within +-FAR?  Z set if so (r3 is the value).
/ A single unsigned compare does for both limits.
fit16:
	ldl	rr4, rr2
	addl	rr4, $FAR
	cpl	rr4, $2*FAR
	ret

/ ------------------------------------------------------------------
/ build: put slot r9's lines in tmpl
build:
	ldb	rl0, objs+O_TYPE(r9)
	cpb	rl0, $T_HUD
	jp	z, bhud
	testb	objs+O_EX(r9)
	jp	nz, bexpl
	cpb	rl0, $T_PLANET
	jp	uge, bplanet
	ldb	rh0, $0
	sll	r0, $2
	ld	r1, r0
	/ rr10 = the model, from ships.s: counts of vertices, edges and faces, the
	/ radius, then the vertices, the faces and the edges. Each vertex has
	/ three words; a face has a normal of three bytes, a filler byte and its
	/ distance; an edge has two vertices and the two faces that meet there.
	ldl	rr10, models(r1)
/ near enough for a wireframe?
	ldl	rr2, objs+O_X(r9)
	calr	fit16
	jp	uge, bfar
	ld	px, r3
	ldl	rr2, objs+O_Y(r9)
	calr	fit16
	jp	uge, bfar
	ld	py, r3
	ldl	rr2, objs+O_Z(r9)
	calr	fit16
	jp	uge, bfar
	ld	pz, r3
/ far enough for the plainer model?
	cp	r3, $VLOD
	jr	lt, bu0
	ldb	rl0, objs+O_TYPE(r9)
	ldb	rh0, $0
	sll	r0, $2
	ld	r1, r0
	ldl	rr10, modelsf(r1)
	ld	r3, pz
/ r5 = z + R is the farthest depth of any part of the object.
bu0:
/ trivial rejects: behind, or off to a side (90 degree view)
	ld	r4, objs+O_R(r9)
	ld	r5, r3
	add	r5, r4
	cp	r5, $NEAR
	ret	lt
	ld	r6, px
	test	r6
	jr	pl, bu1
	neg	r6
bu1:
	sub	r6, r4
	ld	r7, r5
	sra	r7, $VXS
	add	r7, r5
	cp	r6, r7
	ret	gt
	ld	r6, py
	test	r6
	jr	pl, bu2
	neg	r6
bu2:
	sub	r6, r4
	sra	r5, $1
	cp	r6, r5
	ret	gt
/ tiny?  then a dot
	cp	r4, $128  / big ones are never a dot
	jr	uge, bu3
	ld	r5, r4
	sll	r5, $VDOT
	cp	r5, r3
	jp	lt, bdot
bu3:
/ the camera in model space: cam = -(R^T p) (world units)
	ld	r1, px
	mult	rr0, objs+O_SX(r9)
	ld	r3, py
	mult	rr2, objs+O_SY(r9)
	addl	rr0, rr2
	ld	r3, pz
	mult	rr2, objs+O_SZ(r9)
	addl	rr0, rr2
	sral	rr0, $14
	neg	r1
	ld	camx, r1
	/ Since the axes are at right angles, the reverse of the rotation is three
	/ dot products, one with each axis.
	ld	r1, px
	mult	rr0, objs+O_RX(r9)
	ld	r3, py
	mult	rr2, objs+O_RY(r9)
	addl	rr0, rr2
	ld	r3, pz
	mult	rr2, objs+O_RZ(r9)
	addl	rr0, rr2
	sral	rr0, $14
	neg	r1
	ld	camy, r1
	ld	r1, px
	mult	rr0, objs+O_NX(r9)
	ld	r3, py
	mult	rr2, objs+O_NY(r9)
	addl	rr0, rr2
	ld	r3, pz
	mult	rr2, objs+O_NZ(r9)
	addl	rr0, rr2
	sral	rr0, $14
	neg	r1
	ld	camz, r1
/ faces: fv[f] = 1 when n.cam > d
	ldl	rr6, rr10
	ldb	rl0, (rr6)
	ldb	rh0, $0
	ld	r1, r0
	add	r1, r1
	add	r1, r0
	add	r1, r1
	clr	r13
/ No vertex has been transformed yet. rr6 is moved past them, to the faces.
bv0:
	clrb	vf(r13)
	inc	r13, $1
	djnz	r0, bv0
	add	r7, r1
	add	r7, $6
	ldl	rr2, rr10
	inc	r3, $2
	ldb	rl0, (rr2)
	ldb	rh0, $0
	ld	r12, r0
	clr	r13
/ The camera is in front of a face when the dot product with the normal is
/ greater than the face's distance from the centre.
bf1:
	ldb	rl1, (rr6)
	extsb	r1
	mult	rr0, camx
	inc	r7, $1
	ldb	rl3, (rr6)
	extsb	r3
	mult	rr2, camy
	addl	rr0, rr2
	inc	r7, $1
	ldb	rl3, (rr6)
	extsb	r3
	mult	rr2, camz
	addl	rr0, rr2
	inc	r7, $2
	ld	r3, (rr6)
	exts	rr2
	inc	r7, $2
	clrb	rl4
	cpl	rr0, rr2
	tccb	gt, rl4
	ldb	fv(r13), rl4
	inc	r13, $1
	djnz	r12, bf1
/ edges
	ldl	rr2, rr10
	inc	r3, $1
	ldb	rl0, (rr2)
	ldb	rh0, $0
	ld	r12, r0
/ rl0 and rl1 = the two vertices, rl2 and rl3 = the two faces.
be1:
	ldb	rl0, (rr6)
	inc	r7, $1
	ldb	rl1, (rr6)
	inc	r7, $1
	ldb	rl2, (rr6)
	inc	r7, $1
	ldb	rl3, (rr6)
	inc	r7, $1
	ldb	rh4, $0
	ldb	rl4, rl2
	ldb	rl5, fv(r4)
	ldb	rl4, rl3
	orb	rl5, fv(r4)
	testb	rl5
	jr	z, be9
	ldb	rh0, $0
	ldb	rh1, $0
	ld	ea, r0
	ld	eb, r1
	ld	r8, r0
	/ Vertices are transformed only when an edge needs them, and only once.
	calr	vert
	ld	r8, eb
	calr	vert
	ld	r2, ea
	ld	r3, eb
	ldb	rl0, vf(r2)
	andb	rl0, vf(r3)
	/ vf is 1 for a vertex on the screen and 2 for one that needs clipping.
	cpb	rl0, $1
	jr	nz, be2
	add	r2, r2
	add	r3, r3
	ld	r0, sxv(r2)
	ld	r1, syv(r2)
	ld	r2, sxv(r3)
	ld	r3, syv(r3)
	calr	emit
	jr	be9
be2:
	calr	clipedge
be9:
	djnz	r12, be1
/ firing: a beam from the ship to the bottom of the view
	bitb	objs+O_FL(r9), $3
	ret	z
	ld	r0, px
	ld	r1, py
	ld	r2, pz
	calr	projsafe
	ret	nz
	ld	r2, $VCX
	ld	r3, $VY1
	jp	emit

/ bhud: the crosshair, and the player's beams while lfire is set
/ Four short lines around the centre, which stays empty.
bhud:
	ld	r0, $488
	ld	r1, $256
	ld	r2, $504
	ld	r3, r1
	calr	emit
	ld	r0, $520
	ld	r1, $256
	ld	r2, $536
	ld	r3, r1
	calr	emit
	ld	r0, $512
	ld	r1, $240
	ld	r2, r0
	ld	r3, $250
	calr	emit
	ld	r0, $512
	ld	r1, $262
	ld	r2, r0
	ld	r3, $272
	calr	emit
	ld	r0, lfire
	test	r0
	ret	z
	ld	r0, $VBX0
	ld	r1, $VY1
	ld	r2, $508
	ld	r3, $260
	calr	emit
	ld	r0, $VBX1
	ld	r1, $VY1
	ld	r2, $516
	ld	r3, $260
	jp	emit

/ bexpl: an exploding object - eight spokes flying out from its centre
/ O_EX, the age of the explosion, sets how far the spokes have moved out.
bexpl:
	ldl	rr2, objs+O_X(r9)
	calr	fit16
	ret	uge
	ld	px, r3
	ldl	rr2, objs+O_Y(r9)
	calr	fit16
	ret	uge
	ld	py, r3
	ldl	rr2, objs+O_Z(r9)
	calr	fit16
	ret	uge
	cp	r3, $NEAR*4
	ret	lt
	ld	pz, r3
	ld	r0, px
	ld	r1, py
	ld	r2, r3
	calr	projsafe
	ret	nz
	ld	ecx, r0
	ld	ecy, r1
/ r = projected radius (at most VECAP); spokes run from r*ex/16 out by r/3
	ld	r1, objs+O_R(r9)
	exts	rr0
	slal	rr0, $VSH
	div	rr0, pz
	cp	r1, $VECAP
	jr	le, bx1
	ld	r1, $VECAP
bx1:
	add	r1, $VEADD
	ld	r4, r1
	ldb	rl3, objs+O_EX(r9)
	ldb	rh3, $0
	mult	rr2, r1
	srl	r3, $4
	ld	r10, r3
	srl	r4, $2
	add	r4, r3
	ld	r11, r4
	clr	r12
/ One spoke: r10 and r11 are the distances of its two ends.
bx2:
	ld	r5, sp8(r12)
	ld	r7, sp8+2(r12)
	ld	r4, r5
	mult	rr4, r10
	sra	r5, $3
	ld	r0, ecx
	add	r0, r5
	ld	r6, r7
	mult	rr6, r10
	sra	r7, $3
	ld	r1, ecy
	sub	r1, r7
	ld	r5, sp8(r12)
	mult	rr4, r11
	sra	r5, $3
	ld	r2, ecx
	add	r2, r5
	ld	r7, sp8+2(r12)
	mult	rr6, r11
	sra	r7, $3
	ld	r3, ecy
	sub	r3, r7
	calr	emit
	add	r12, $4
	cp	r12, $32
	jr	ult, bx2
	ret

/ vert: make sure vertex r8 is transformed (and projected if it can be)
/ r8 = the vertex number. Its three model coordinates go to r4, r5 and r2.
/ position = x * side + y * roof + z * nose + centre of the object. The
/ model is in units of 4, so the high word of the product with a 1.14
/ number is the right size as it is.
vert:
	ldb	rl0, vf(r8)
	testb	rl0
	ret	nz
	ld	r3, r8
	add	r3, r3
	add	r3, r8
	add	r3, r3
	add	r3, $6
	add	r3, r11
	ld	r2, r10
	ld	r4, (rr2)
	inc	r3, $2
	ld	r5, (rr2)
	inc	r3, $2
	ld	r2, (rr2)
	add	r8, r8
	ld	r1, r4
	mult	rr0, objs+O_SX(r9)
	ld	r3, r0
	ld	r1, r5
	mult	rr0, objs+O_RX(r9)
	add	r3, r0
	ld	r1, r2
	mult	rr0, objs+O_NX(r9)
	add	r3, r0
	add	r3, px
	ld	vxv(r8), r3
	ld	r1, r4
	mult	rr0, objs+O_SY(r9)
	ld	r3, r0
	ld	r1, r5
	mult	rr0, objs+O_RY(r9)
	add	r3, r0
	ld	r1, r2
	mult	rr0, objs+O_NY(r9)
	add	r3, r0
	add	r3, py
	ld	vyv(r8), r3
	ld	r1, r4
	mult	rr0, objs+O_SZ(r9)
	ld	r3, r0
	ld	r1, r5
	mult	rr0, objs+O_RZ(r9)
	add	r3, r0
	ld	r1, r2
	mult	rr0, objs+O_NZ(r9)
	add	r3, r0
	add	r3, pz
	ld	vzv(r8), r3
/ projectable?
	ld	r2, r3
	ld	r0, vxv(r8)
	ld	r1, vyv(r8)
	srl	r8, $1
	ldb	vf(r8), $2
	cp	r2, $NEAR
	ret	lt
	cp	r2, $2048
	jr	uge, vt1
	ld	r3, r2
	sll	r3, $GUARD
	ld	r4, r0
	test	r4
	jr	pl, vt2
	neg	r4
vt2:
	cp	r4, r3
	ret	gt
	ld	r4, r1
	test	r4
	jr	pl, vt3
	neg	r4
vt3:
	cp	r4, r3
	ret	gt
/ On the screen, or near enough to it for 16-bit coordinates.
vt1:
	ldb	vf(r8), $1
	calr	proj
	add	r8, r8
	ld	sxv(r8), r0
	ld	syv(r8), r1
	srl	r8, $1
	ret

/ clipedge: clip the edge ea-eb against the near plane and the guard
/ band in 3D, then project and emit it.
clipedge:
	pushl	(rr14), rr6
	pushl	(rr14), rr10
	push	(rr14), r13
	calr	clipe
	pop	r13, (rr14)
	popl	rr10, (rr14)
	popl	rr6, (rr14)
	ret
/ Copy both ends to ept, where they may be changed.
clipe:
	ld	r2, ea
	add	r2, r2
	ld	r0, vxv(r2)
	ld	ept, r0
	ld	r0, vyv(r2)
	ld	ept+2, r0
	ld	r0, vzv(r2)
	ld	ept+4, r0
	ld	r2, eb
	add	r2, r2
	ld	r0, vxv(r2)
	ld	ept+6, r0
	ld	r0, vyv(r2)
	ld	ept+8, r0
	ld	r0, vzv(r2)
	ld	ept+10, r0
	clr	r6
/ For each of the five planes in turn (r6). ef0 and ef1 say how far each
/ end is outside. Both outside: the edge is not visible. Both inside:
/ nothing to do. Else move the outer end to the plane.
ce1:
	clr	r7
	calr	pf
	ldl	ef0, rr0
	ld	r7, $6
	calr	pf
	ldl	ef1, rr0
	ldl	rr2, ef0
	testl	rr2
	jr	mi, ce3
	jr	z, ce3
/ p0 outside
	testl	rr0
	jr	mi, ce3b
	ret	nz
ce3b:
	clr	r8
	ld	r10, $6
	ldl	rr2, ef0
	ldl	rr4, ef1
	jr	ce4
ce3:
	testl	rr0
	jr	mi, ce8
	jr	z, ce8
/ p1 outside
	ld	r8, $6
	clr	r10
	ldl	rr2, ef1
	ldl	rr4, ef0
ce4:
/ out = r8, in = r10; num = fout (rr2), den = fout - fin
	ldl	rr0, rr2
	subl	rr0, rr4
/ Halve numerator and denominator until they fit 16 bits; their ratio is
/ what counts.
ce5:
	cpl	rr0, $32768
	jr	ult, ce6
	sral	rr0, $1
	sral	rr2, $1
	jr	ce5
ce6:
	ld	enum, r3
	ld	eden, r1
	ld	r13, $3
/ new = out + (in - out) * num / den, for x, y and z.
ce7:
	ld	r1, ept(r10)
	sub	r1, ept(r8)
	mult	rr0, enum
	div	rr0, eden
	add	r1, ept(r8)
	ld	ept(r8), r1
	inc	r8, $2
	inc	r10, $2
	djnz	r13, ce7
	sub	r8, $6
	test	r6
	jr	nz, ce8
	ld	r0, ept+4(r8)
	/ Rounding must not leave z below the near plane.
	cp	r0, $NEAR
	jr	ge, ce8
	ld	ept+4(r8), $NEAR
ce8:
	inc	r6, $1
	cp	r6, $5
	jr	ult, ce1
	ld	r0, ept
	ld	r1, ept+2
	ld	r2, ept+4
	calr	proj
	push	(rr14), r0
	push	(rr14), r1
	ld	r0, ept+6
	ld	r1, ept+8
	ld	r2, ept+10
	calr	proj
	ld	r2, r0
	ld	r3, r1
	pop	r1, (rr14)
	pop	r0, (rr14)
	jp	emit

/ pf: plane r6 (0 near, 1 right, 2 left, 3 top, 4 bottom) at point
/ ept+r7 -> rr0 = f, positive outside.  Clobbers r2-r5.
pf:
	ld	r4, ept+4(r7)
	test	r6
	jr	nz, pf1
	ld	r1, $NEAR
	sub	r1, r4
	exts	rr0
	ret
/ The side planes: f = (+-x or +-y) - 16 z.
pf1:
	ld	r3, r4
	exts	rr2
	slal	rr2, $GUARD
	ld	r5, ept(r7)
	cp	r6, $3
	jr	ult, pf2
	ld	r5, ept+2(r7)
pf2:
	bit	r6, $0
	jr	nz, pf3
	neg	r5
pf3:
	ld	r1, r5
	exts	rr0
	subl	rr0, rr2
	ret

/ bdot: one pixel at the projected centre (px,py,pz all 16 bit)
bdot:
	ld	r2, pz
	cp	r2, $NEAR
	ret	lt
	ld	r0, px
	ld	r1, py
	jr	bd3

/ bfar: a dot for an object beyond FAR (32-bit position)
bfar:
	ldl	rr4, objs+O_Z(r9)
	testl	rr4
	ret	mi
	ret	z
	ldl	rr6, objs+O_X(r9)
	ldl	rr2, objs+O_Y(r9)
/ Halve all three until z is small enough. The direction stays the same.
bd1:
	cpl	rr4, $2048
	jr	ult, bd2
	sral	rr4, $1
	sral	rr6, $1
	sral	rr2, $1
	jr	bd1
/ Off the screen if x or y still needs more than 16 bits.
bd2:
	ld	r1, r7
	exts	rr0
	cpl	rr0, rr6
	ret	nz
	ld	r1, r3
	exts	rr0
	cpl	rr0, rr2
	ret	nz
	ld	r0, r7
	ld	r1, r3
	ld	r2, r5
bd3:
	calr	projsafe
	ret	nz
	ld	r2, r0
	ld	r3, r1
	jp	emit

/ projsafe: r0 = x, r1 = y, r2 = z (> 0) -> screen x, y; Z set when the
/ point is within the guard band and was projected.
projsafe:
	ld	r3, r2
	cp	r3, $2048
	jr	uge, ps1
	sll	r3, $GUARD
	ld	r4, r0
	test	r4
	jr	pl, ps2
	neg	r4
ps2:
	cp	r4, r3
	jr	gt, ps9
	ld	r4, r1
	test	r4
	jr	pl, ps3
	neg	r4
ps3:
	cp	r4, r3
	jr	gt, ps9
ps1:
	calr	proj
	cp	r0, r0
	ret
/ Not visible: leave with Z clear.
ps9:
	ld	r3, $1
	test	r3
	ret

/ ------------------------------------------------------------------
/ bplanet: planets and suns are circles: a 32-gon of the projected
/ radius around the projected centre.  Drawn only while z > R, so the
/ radius stays under 512 pixels.
bplanet:
	ldl	rr4, objs+O_Z(r9)
	ld	r1, objs+O_R(r9)
	clr	r0
	cpl	rr4, rr0
	ret	le
	ldl	rr6, objs+O_X(r9)
	ldl	rr2, objs+O_Y(r9)
	ld	r13, objs+O_R(r9)
	clr	r12
/ Scale the position and the radius down together, as above.
bp1:
	cpl	rr4, $16384
	jr	ult, bp2
	sral	rr4, $1
	sral	rr6, $1
	sral	rr2, $1
	sral	rr12, $1
	jr	bp1
bp2:
/ centre: x and y within 30 z
	ld	r1, r5
	mult	rr0, $30
	ldl	rr10, rr0
	ldl	rr0, rr6
	calr	absl
	cpl	rr0, rr10
	ret	gt
	ldl	rr0, rr2
	calr	absl
	cpl	rr0, rr10
	ret	gt
	ldl	rr0, rr6
	slal	rr0, $VSH
	div	rr0, r5
	add	r1, $VCX
	ld	px, r1
	ldl	rr0, rr2
	slal	rr0, $VSH
	div	rr0, r5
	ld	r0, $VCY
	sub	r0, r1
	ld	py, r0
	ldl	rr0, rr12
	slal	rr0, $VSH
	div	rr0, r5
	ld	prad, r1
	cp	r1, $2
	jr	ge, bp3
	ld	r0, px
	ld	r1, py
	ld	r2, r0
	ld	r3, r1
	jp	emit
/ A small circle needs only half the points.
bp3:
	ld	r12, $4
	cp	r1, $32
	jr	ult, bp4
	ld	r12, $2
bp4:
	clr	r13
	calr	cpt
	ld	r6, r2
	ld	r7, r3
/ From each point to the next, all the way round.
bp5:
	add	r13, r12
	calr	cpt
	ld	r0, r6
	ld	r1, r7
	ld	r6, r2
	ld	r7, r3
	calr	emit
	cp	r13, $64
	jr	ult, bp5
	ret

/ cpt: point r13/2 of the circle (px,py,prad) -> r2, r3
/ The sine comes from the same table, 8 entries (16 bytes) on: that is a
/ quarter of a turn further, which gives -sin. The sign does not matter, as
/ the circle is closed.
cpt:
	ld	r1, prad
	mult	rr0, costab(r13)
	sral	rr0, $14
	add	r1, px
	ld	r2, r1
	ld	r1, prad
	mult	rr0, costab+16(r13)
	sral	rr0, $14
	ld	r3, py
	sub	r3, r1
	ret

/ absl: rr0 = |rr0|
absl:
	testl	rr0
	ret	pl
	com	r0
	com	r1
	addl	rr0, $1
	ret

/ ------------------------------------------------------------------
/ dust: specks that stream past to show motion
/ NDUST, the number of dust specks, comes from view.s or views.s
dustinit:
	clr	r9
di1:
	calr	dnew
	ld	dsx(r9), $-1
	inc	r9, $2
	cp	r9, $NDUST*2
	jr	ult, di1
	ret

/ dnew: a new speck r9 somewhere ahead
/ x in -2048..2047, y in -1024..1023, z in 600..2647.
dnew:
	calr	rnd
	and	r0, $4095
	sub	r0, $2048
	ld	dx(r9), r0
	calr	rnd
	and	r0, $2047
	sub	r0, $1024
	ld	dy(r9), r0
	calr	rnd
	and	r0, $2047
	add	r0, $600
	ld	dz(r9), r0
	ret

/ dustdraw: move, erase and redraw every speck
dustdraw:
	pushl	(rr14), rr8
	pushl	(rr14), rr12
	ld	r0, $1
	call	gmode
	clr	r9
/ Clear all the old specks first; -1 means nothing is on the screen.
dd0:
	ld	r0, dsx(r9)
	cp	r0, $-1
	jr	z, dd0a
	ld	r1, dsy(r9)
	call	gplot
dd0a:
	inc	r9, $2
	cp	r9, $NDUST*2
	jr	ult, dd0
	clr	r0
	call	gmode
	clr	r9
dd1:
/ The same motion as in moveall, on 16-bit coordinates.
dd2:
	ld	r0, dz(r9)
	sub	r0, pspeed
	ld	dz(r9), r0
	ld	r8, proll
	test	r8
	jr	z, dd3
	ld	r1, dy(r9)
	mult	rr0, r8
	ld	r2, dx(r9)
	sub	r2, r0
	ld	dx(r9), r2
	ld	r1, r2
	mult	rr0, r8
	add	r0, dy(r9)
	ld	dy(r9), r0
dd3:
	ld	r8, ppitch
	test	r8
	jr	z, dd4
	ld	r1, dz(r9)
	mult	rr0, r8
	ld	r2, dy(r9)
	sub	r2, r0
	ld	dy(r9), r2
	ld	r1, r2
	mult	rr0, r8
	add	r0, dz(r9)
	ld	dz(r9), r0
/ A speck that has gone past, or is outside the view, is replaced by a new
/ one ahead.
dd4:
	ld	r2, dz(r9)
	cp	r2, $64
	jr	lt, dd5
	cp	r2, $3000
	jr	gt, dd5
	ld	r0, dx(r9)
	ld	r1, dy(r9)
	calr	projsafe
	jr	nz, dd5
	cp	r0, $VX0
	jr	lt, dd5
	cp	r0, $VX1
	jr	gt, dd5
	cp	r1, $VY0
	jr	lt, dd5
	cp	r1, $VY1
	jr	gt, dd5
	ld	dsx(r9), r0
	ld	dsy(r9), r1
	call	gplot
	jr	dd6
dd5:
	calr	dnew
	ld	dsx(r9), $-1
dd6:
	inc	r9, $2
	cp	r9, $NDUST*2
	jr	ult, dd1
	popl	rr12, (rr14)
	popl	rr8, (rr14)
	ret

/ rnd: r0 = a pseudo-random word (xorshift)
	.globl	rnd
rnd:
	ld	r0, seed
	ld	r1, r0
	sll	r1, $7
	xor	r0, r1
	ld	r1, r0
	srl	r1, $9
	xor	r0, r1
	ld	r1, r0
	sll	r1, $8
	xor	r0, r1
	ld	seed, r0
	ret

/ cos(k pi/16) in 1.14, 40 entries (sin = the entry 8 on)
costab:
	.word	16384, 16069, 15137, 13623, 11585, 9102, 6270, 3196
	.word	0, -3196, -6270, -9102, -11585, -13623, -15137, -16069
	.word	-16384, -16069, -15137, -13623, -11585, -9102, -6270, -3196
	.word	0, 3196, 6270, 9102, 11585, 13623, 15137, 16069
	.word	16384, 16069, 15137, 13623, 11585, 9102, 6270, 3196
	.word	0

	.prvd
	.even
seed:	.word	0x1D2B  / of the random numbers
pspeed:	.word	0  / the player's speed, roll and pitch
proll:	.word	0
ppitch:	.word	0
frame:	.word	0  / frames since the start
tmpn:	.word	0  / lines in tmpl
lfire:	.word	0  / the player's laser is on
ecx:	.word	0  / centre of an explosion
ecy:	.word	0
nerase:	.word	0  / boxes erased this frame
ebox:	.blkw	4*NOBJ  / those boxes
px:	.word	0  / position of the object being built
py:	.word	0
pz:	.word	0
prad:	.word	0  / radius of a circle
camx:	.word	0  / the camera in model space
camy:	.word	0
camz:	.word	0
ea:	.word	0  / the two vertices of the edge
eb:	.word	0
enum:	.word	0  / clipping ratio
eden:	.word	0
ef0:	.long	0  / how far each end is outside
ef1:	.long	0
ept:	.blkw	6  / the two ends being clipped
vxv:	.blkw	32  / vertices: position in space
vyv:	.blkw	32
vzv:	.blkw	32
sxv:	.blkw	32  / vertices: position on the screen
syv:	.blkw	32
vf:	.blkb	32  / vertices: 0 not done, 1 visible, 2 to clip
fv:	.blkb	16  / faces: 1 = turned to the camera
dx:	.blkw	NDUST  / dust: position in space
dy:	.blkw	NDUST
dz:	.blkw	NDUST
dsx:	.blkw	NDUST  / dust: position on the screen
dsy:	.blkw	NDUST
tmpl:	.blkb	LSZ  / the new lines of one object
objs:	.blkb	NOBJ*OSZ  / the objects
lbuf:	.blkb	NOBJ*LSZ  / the lines on the screen, for each object

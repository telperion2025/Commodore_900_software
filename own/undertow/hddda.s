/ dda.s - castall(): cast every ray and build its run list.
/
/ Hand-written Z8000 for Coherent as (r6-r13 callee-saved, r0-r5
/ scratch).  Same maths as the C in render.c's castray (-DNOASM),
/ but with the 16-bit MULT and 32/16 DIV the C compiler never uses.
/ In:  ncast_ (rays to cast), rel8w_, cdx_ cdy_ cplx_ cply_ camtab_ px_ py_ map_ doorpos_ (the map
/      has a solid border), texs_ shadetab_ lighttab_ and the ceiling
/      and floor bands ceilend_ ceilsh_ flend_ flsh_ (3 floor bands).
/ Out: zbuf_ and the run lists rend_ rsh_ (20 bytes a ray) for fill.s.
/ Must match ray.h: NRAY 96, VH 240, VMID 120, MAXRUN 20, 3 floor
/ bands, texs[8][8][8], shadetab[17][17].
/ Registers in the loop: r8 sdx, r9 sdy, r10 map index, r11 ddx,
/ r12 ddy, r6 x step (+-1), r7 y step (+-32).

/ view size: keep in step with ray.h (art/setview.py rewrites both)
NRAY	= 96
VH	= 240
VMID	= 120
HMAX	= 960
HSCALE	= 74240

	.shri
	.globl	castall_
castall_:
	dec	r15, $16
	ldm	(rr14), r6, $8
	clr	dray_
ray:
	ld	r13, dray_
	add	r13, r13
	ld	r3, camtab_(r13)
	mult	rr2, cplx_
	slll	rr2, $2
	ld	r3, r2
	add	r3, cdx_
	ld	rdx_, r3
	ld	r3, camtab_(r13)
	mult	rr2, cply_
	slll	rr2, $2
	ld	r3, r2
	add	r3, cdy_
	ld	rdy_, r3
/ map index of the player's cell
	ld	r10, py_
	sra	r10, $8
	sla	r10, $5
	ld	r1, px_
	sra	r1, $8
	add	r10, r1
/ x: step, |rdx|, ddx, sdx
	ld	r1, px_
	and	r1, $255
	ld	r2, rdx_
	test	r2
	jr	mi, xneg
	ld	r6, $1
	ld	r0, $256
	sub	r0, r1
	ld	r1, r0
	jr	un, xdiv
xneg:
	ld	r6, $-1
	neg	r2
xdiv:
	ld	r11, $16383
	cp	r2, $257
	jr	lt, xd1
	ldl	rr4, $4194304
	div	rr4, r2
	ld	r11, r5
xd1:
	ld	r3, r1
	mult	rr2, r11
	ldb	rl3, rh3
	ldb	rh3, rl2
	ld	r8, r3
/ y: step, |rdy|, ddy, sdy
	ld	r1, py_
	and	r1, $255
	ld	r2, rdy_
	test	r2
	jr	mi, yneg
	ld	r7, $32
	ld	r0, $256
	sub	r0, r1
	ld	r1, r0
	jr	un, ydiv
yneg:
	ld	r7, $-32
	neg	r2
ydiv:
	ld	r12, $16383
	cp	r2, $257
	jr	lt, yd1
	ldl	rr4, $4194304
	div	rr4, r2
	ld	r12, r5
yd1:
	ld	r3, r1
	mult	rr2, r12
	ldb	rl3, rh3
	ldb	rh3, rl2
	ld	r9, r3
/ the walk (r1's high byte stays clear)
	clr	r1
loop:
	cp	r8, r9
	jr	ge, ystep
	add	r8, r11
	add	r10, r6
	testb	map_(r10)
	jr	eq, loop
	ldb	rl1, map_(r10)
	cp	r1, $8
	jr	ge, xdoor
	ld	r0, r8
	sub	r0, r11
	ld	r3, r0
	mult	rr2, rdy_
	slll	rr2, $2
	ld	r3, r2
	add	r3, py_
	and	r3, $255
	ld	r2, rdx_
	test	r2
	jr	le, xu
	ld	r2, $255
	sub	r2, r3
	ld	r3, r2
xu:
	clr	r4
	jr	un, done
xdoor:
	ld	r0, r11
	sra	r0, $1
	neg	r0
	add	r0, r8
	ld	r3, r0
	mult	rr2, rdy_
	slll	rr2, $2
	ld	r3, r2
	add	r3, py_
	ld	r2, r3
	sra	r2, $8
	ld	r4, r10
	sra	r4, $5
	cp	r2, r4
	jp	ne, loop
	and	r3, $255
	clr	r2
	ldb	rl2, doorpos_(r10)
	cp	r3, r2
	jp	lt, loop
	sub	r3, r2
	clr	r4
	jr	un, done
ystep:
	add	r9, r12
	add	r10, r7
	testb	map_(r10)
	jr	eq, loop
	ldb	rl1, map_(r10)
	cp	r1, $8
	jr	ge, ydoor
	ld	r0, r9
	sub	r0, r12
	ld	r3, r0
	mult	rr2, rdx_
	slll	rr2, $2
	ld	r3, r2
	add	r3, px_
	and	r3, $255
	ld	r2, rdy_
	test	r2
	jr	pl, yu
	ld	r2, $255
	sub	r2, r3
	ld	r3, r2
yu:
	ld	r4, $1
	jr	un, done
ydoor:
	ld	r0, r12
	sra	r0, $1
	neg	r0
	add	r0, r9
	ld	r3, r0
	mult	rr2, rdx_
	slll	rr2, $2
	ld	r3, r2
	add	r3, px_
	ld	r2, r3
	sra	r2, $8
	ld	r4, r10
	and	r4, $31
	cp	r2, r4
	jp	ne, loop
	and	r3, $255
	clr	r2
	ldb	rl2, doorpos_(r10)
	cp	r3, r2
	jp	lt, loop
	sub	r3, r2
	ld	r4, $1
/ r0 perp, r3 u, r1 cell, r4 side: now the runs
done:
	cp	r0, $24
	jr	ge, p1
	ld	r0, $24
p1:
	ld	r13, dray_
	add	r13, r13
/ low detail: a ray a byte, and the sprites want a depth every 4
/ pixels, so it goes in twice (render.c no longer spreads zbuf)
	test	lowdet_
	jr	eq, p2
	add	r13, r13
	ld	zbuf_+2(r13), r0
p2:
	ld	zbuf_(r13), r0
/ r7 = h = 74240 / perp, at most 960
	ldl	rr6, $HSCALE
	div	rr6, r0
	cp	r7, $HMAX
	jr	le, h1
	ld	r7, $HMAX
h1:
/ r8 = top
	ld	r8, r7
	sra	r8, $1
	neg	r8
	add	r8, $VMID
/ r9 = light, three quarters on y sides
	ld	r2, r0
	sra	r2, $7
	and	r2, $63
	add	r2, r2
	ld	r9, lighttab_(r2)
	test	r4
	jr	eq, l1
	ld	r2, r9
	add	r9, r9
	add	r9, r2
	sra	r9, $2
l1:
/ r2 = texture: door 7, locked door 5, else cell-1
	ld	r2, $7
	cp	r1, $8
	jr	eq, t1
	ld	r2, $5
	cp	r1, $9
	jr	eq, t1
	ld	r2, r1
	dec	r2, $1
	and	r2, $7
t1:
/ r10 = texs (words) index tex*128 + (u>>5)*16, r11 = shadetab row
/ light*17
	sla	r2, $7
	ld	r10, r3
	sra	r10, $5
	sla	r10, $4
	add	r10, r2
	ld	r11, r9
	sla	r11, $4
	add	r11, r9
/ r13 = run slot dray*20
	ld	r13, dray_
	ld	r2, r13
	sla	r13, $4
	sla	r2, $2
	add	r13, r2
/ ceiling bands above the wall top
	clr	r12
c1:
	ld	r2, ceilend_(r12)
	cp	r2, r8
	jr	ge, c2
	ldb	rend_(r13), rl2
	ld	r2, ceilsh_(r12)
	ldb	rsh_(r13), rl2
	inc	r13, $1
	inc	r12, $2
	jr	un, c1
c2:
	ld	r2, r8
	test	r2
	jr	pl, c3
	clr	r2
c3:
	ldb	rend_(r13), rl2
	ld	r5, ceilsh_(r12)
	ldb	rsh_(r13), rl5
	inc	r13, $1
/ dark edge on the wall top
	cp	r7, $12
	jr	le, c4
	inc	r2, $1
	ldb	rend_(r13), rl2
	clr	r5
	ldb	rsh_(r13), rl5
	inc	r13, $1
c4:
/ rh5 = the shade of the last run: a cell (or floor band) of the same
/ shade just moves that run's end down (same pixels, fewer runs)
	ldb	rh5, rl5
/ eight wall cells, ends stepped in eighths of a row (r6 = pos8);
/ short walls take every 2nd or 4th texel: r3 texel step, r1 = h*step,
/ r12 cells to go
	ld	r3, $1
	ld	r12, $8
	cp	r7, $64
	jr	gt, c4b
	ld	r3, $2
	ld	r12, $4
	cp	r7, $20
	jr	gt, c4b
	ld	r3, $4
	ld	r12, $2
c4b:
	ld	r1, r7
	cp	r3, $1
	jr	eq, c4c
	add	r1, r1
	cp	r3, $2
	jr	eq, c4c
	add	r1, r1
c4c:
/ walls no taller than the view need no clamping: cell ends come from
/ rel8w_[h][k] = (k+1)*h/8, top added (r9 its index, r0 2*step)
	cp	r7, $VH
	jr	gt, c4s
	ld	r9, r7
	sla	r9, $4
	ld	r0, r3
	add	r0, r0
	add	r9, r0
	dec	r9, $2
c5f:
	ld	r2, rel8w_(r9)
	add	r2, r8
	ld	r4, texs_(r10)
	add	r4, r11
	ldb	rl5, shadetab_(r4)
	cpb	rl5, rh5
	jr	ne, c5g
	dec	r13, $1
c5g:
	ldb	rend_(r13), rl2
	ldb	rsh_(r13), rl5
	ldb	rh5, rl5
	inc	r13, $1
	add	r10, r0
	add	r9, r0
	dec	r12, $1
	jr	ne, c5f
	jr	un, f0
/ taller walls: step and clamp
c4s:
	ld	r0, r3
	add	r0, r0
	ld	r6, r8
	sla	r6, $3
c5:
	add	r6, r1
	ld	r2, r6
	sra	r2, $3
	test	r2
	jr	pl, c6
	clr	r2
	jr	un, c7
c6:
	cp	r2, $VH
	jr	le, c7
	ld	r2, $VH
c7:
/ clamped cells above or below the view are empty: skip them
	cpb	rl2, rend_-1(r13)
	jr	eq, c7n
	ld	r4, texs_(r10)
	add	r4, r11
	ldb	rl5, shadetab_(r4)
	cpb	rl5, rh5
	jr	ne, c7g
	dec	r13, $1
c7g:
	ldb	rend_(r13), rl2
	ldb	rsh_(r13), rl5
	ldb	rh5, rl5
	inc	r13, $1
c7n:
	add	r10, r0
	dec	r12, $1
	jr	ne, c5
/ floor bands below the wall
f0:
	clr	r12
f1:
	ld	r4, flend_(r12)
	cp	r4, r2
	jr	le, f2
	ld	r0, flsh_(r12)
	cpb	rl0, rh5
	jr	ne, f1g
	dec	r13, $1
f1g:
	ldb	rend_(r13), rl4
	ldb	rsh_(r13), rl0
	ldb	rh5, rl0
	inc	r13, $1
f2:
	inc	r12, $2
	cp	r12, $6
	jr	lt, f1
/ next ray
	ld	r2, dray_
	inc	r2, $1
	ld	dray_, r2
	cp	r2, ncast_
	jp	lt, ray
	ldm	r6, (rr14), $8
	inc	r15, $16
	ret	un

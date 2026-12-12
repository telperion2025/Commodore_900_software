/ boot.s - start-up for the boot-disk build (no Coherent).
/
/ The C900 boot ROM loads a file called "coherent" from the boot
/ disk's root directory as if it were the kernel (to physical 0x80000,
/ segment 0x30) and jumps to 0x30:0000 in system mode with interrupts
/ off (Commodore_900_synthrom docs/03).  mkboot.py lays the game out
/ there as: a jump to 0x30:0600, the text from 0x80600, the data on
/ the next 256-byte boundary.  This file must be linked first so that
/ start_ is at text offset 0.
/
/ The game is linked like any Coherent program, code in segment 3 and
/ data in segment 4, so start_ points those segments at the loaded
/ image with the Z8010 MMU, maps the bitmap where Coherent puts it
/ (segments 0x3A/0x3B -> physical 0x3E0000/0x3F0000), clears the bss,
/ sets the stack at the top of segment 4 and calls main.  MMU access
/ is special I/O, written as words: SOUTB port, rl3 = 0x3AB7 port
/ (SAR 0x01FC, DSC 0x20FC, base 0x08FC twice, limit 0x09FC, attribute
/ 0x0AFC), the sequence the boot ROM itself uses.
/
/ inb()/outb() for the CIO (keyboard, timer): INB rl1, (r3) = 0x3C39,
/ OUTB (r3), rl2 = 0x3E3A.  Arguments are on the stack after the
/ 4-byte return address (Coherent cc), results in r1.

	.shri
	.globl	start_
start_:
/ segment 3 (code) -> the loaded text, segment 4 (data) -> the loaded
/ data (mkboot.py patches 0x5B5B with its base), segments 0x3A, 0x3B
/ -> the bitmap; 64K each, attribute 0.  We get here from the 6-byte
/ stub mkboot.py puts at 0x30:0000 (the ROM clears 0x80006-0x805FF
/ after the load, so the text starts at 0x80600) and run at
/ 0x30:0600 until segment 3 is ours, so only relative calls here.
	ldb	rl3, $3
	ld	r4, $0x0806
	calr	mmuseg
	ldb	rl3, $4
	ld	r4, $0x5B5B
	calr	mmuseg
	ldb	rl3, $0x3A
	ld	r4, $0x3E00
	calr	mmuseg
	ldb	rl3, $0x3B
	ld	r4, $0x3F00
	calr	mmuseg
/ cc addresses locals as short segment-0 addresses off r13, so the
/ stack lives in segment 0: give it 64K of its own at 0xA0000
	ldb	rl3, $0
	ld	r4, $0x0A00
	calr	mmuseg
/ the stack at the top of segment 0
	ld	r14, $0
	ld	r15, $0xFFF0
/ clear the bss: from the end of the data (mkboot.py patches 0x5A5A
/ with the data size) to the end of segment 4
	ld	r3, $0x5A5A
	ld	r2, $0x0400
	clr	r0
	ld	(rr2), r0
	ld	r1, $0xFFE0
	sub	r1, r3
	srl	r1, $1
	ldl	rr4, rr2
	inc	r5, $2
	ldir	(rr4), (rr2), r1
/ into segment 3 proper, and the game
	jp	un, go
go:
	calr	main_
	jr	un, go

/ one MMU descriptor: rl3 segment, r4 base (256-byte units);
/ limit 0xFF (64K), attribute 0
mmuseg:
	.word	0x3AB7, 0x01FC
	ldb	rl3, $0
	.word	0x3AB7, 0x20FC
	ldb	rl3, rh4
	.word	0x3AB7, 0x08FC
	ldb	rl3, rl4
	.word	0x3AB7, 0x08FC
	ldb	rl3, $0xFF
	.word	0x3AB7, 0x09FC
	ldb	rl3, $0
	.word	0x3AB7, 0x0AFC
	ret	un

	.globl	inb_
inb_:
	ldl	rr4, rr14
	inc	r5, $4
	ld	r3, (rr4)
	.word	0x3C39
	clrb	rh1
	ret	un

	.globl	outb_
outb_:
	ldl	rr4, rr14
	inc	r5, $4
	ld	r3, (rr4)
	inc	r5, $2
	ld	r2, (rr4)
	.word	0x3E3A
	ret	un

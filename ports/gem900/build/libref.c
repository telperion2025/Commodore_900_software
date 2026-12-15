/*
 * libref.c - the libc routines the AES and Desktop modules call, linked into the
 * resident segld so the modules can use them (segld reads its own
 * symbol table). segld itself already brings in open, read, close,
 * lseek, malloc, printf and exit.
 * Part of the GEM port to the Commodore 900. GPL-2.0.
 */
int creat(), write(), unlink(), link(), chdir(), stat(), free();
int ioctl(), ftime(), setjmp(), longjmp(), getpid(), sync();
int chmod(), mknod(), signal();

int (*libreff[])() = {
	creat, write, unlink, link, chdir, stat, free,
	ioctl, ftime, setjmp, longjmp, getpid, sync,
	chmod, mknod,			/* the Desktop's (desktop/d9dos.c) */
	signal,				/* the AES's fault report (aes/c900main.c) */
	0
};

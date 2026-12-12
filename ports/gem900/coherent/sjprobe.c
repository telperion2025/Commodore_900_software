/*
 * sjprobe.c - find where Coherent's setjmp keeps the stack pointer
 * (RR14) in a jmp_buf, then prove that a jmp_buf can be pointed at a
 * fresh stack in a malloc block and switched to and back twice.
 * This is the basis of the C dispatcher for the GEM AES on the C900.
 * Prints one report; the last line is "SJPROBE PASS" or "SJPROBE FAIL".
 * K&R C for Coherent cc. GPL-2.0-or-later (with the AES port).
 */
#include <stdio.h>
#include <setjmp.h>

#ifdef __GNUC__
#include <stdlib.h>
#else
char *malloc();
#endif

typedef union {
	char *p;
	long l;
	unsigned w[2];
} PW;

jmp_buf mainctx, coctx;
#define MJ ((int *)mainctx)
#define CJ ((int *)coctx)
int spi;
int hits;
unsigned costk, cohi;
PW top;

unsigned hiw(p)
char *p;
{
	PW u;
	u.p = p;
	return u.w[0];
}

unsigned low(p)
char *p;
{
	PW u;
	u.p = p;
	return u.w[1];
}

int coroutine()
{
	char here;

	costk = low(&here);
	cohi = hiw(&here);
	printf("co: running, &local, &local %x:%x\n", hiw(&here), low(&here));
	hits++;
	if (setjmp(coctx) == 0)
		longjmp(mainctx, 1);
	printf("co: resumed, &local %x:%x\n", hiw(&here), low(&here));
	hits++;
	longjmp(mainctx, 2);
	return (0);
}

int main()
{
	char here;
	int i, r;
	char *stk;

	spi = -1;
	setjmp(mainctx);
	printf("&local %x:%x  sizeof(jmp_buf) %d\n", hiw(&here), low(&here),
		(int)sizeof(jmp_buf));
	for (i = 0; i < 12; i++)
		printf("jb[%d] %x\n", i, MJ[i]);
	/* the highest pair that looks like RR14: the segment bits of the
	 * high word match (its low byte is not used) and the offset is just
	 * below the local; R12/R13 can look the same, and comes first */
	for (i = 10; i >= 0 && spi < 0; i--)
		if (((unsigned)MJ[i] & 0x7F00) == (hiw(&here) & 0x7F00)
		 && (unsigned)(low(&here) - (unsigned)MJ[i+1]) < 128)
			spi = i;
	printf("stack pointer at jb[%d]\n", spi);
	if (spi < 0) {
		printf("SJPROBE FAIL\n");
		exit(1);
	}
	stk = malloc(4096);
	top.p = stk + 4096 - 16;
	printf("new stack top %x:%x\n", top.w[0], top.w[1]);
	r = setjmp(mainctx);
	if (r == 0) {
		if (setjmp(coctx) == 0) {
			CJ[spi] = top.w[0];
			CJ[spi+1] = top.w[1];
			longjmp(coctx, 1);
		}
		coroutine();
		printf("coroutine returned\n");
		exit(1);
	}
	if (r == 1) {
		printf("main: back, switching to the coroutine again\n");
		longjmp(coctx, 1);
	}
	printf("main: back again, r %d hits %d\n", r, hits);
	if (r == 2 && hits == 2 && (cohi & 0x7F00) == (top.w[0] & 0x7F00)
	 && costk - top.w[1] + 4096 < 4096)
		printf("SJPROBE PASS\n");
	else
		printf("SJPROBE FAIL\n");
	exit(0);
	return (0);
}

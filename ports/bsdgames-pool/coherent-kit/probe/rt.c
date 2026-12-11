/* runtime probe: sizes and behaviours, printed to stdout */
#include <stdio.h>
struct s { int a; long b; };
int abcdefghijklmn1 = 1;
int abcdefghijklmn2 = 2;
extern int externalnamexx1, externalnamexx2;
int main()
{
	char *p = "\101\102";
	long l;
	unsigned u;
	printf("sizeof char=%d short=%d int=%d long=%d ptr=%d float=%d double=%d\n",
	    (int)sizeof(char), (int)sizeof(short), (int)sizeof(int), (int)sizeof(long),
	    (int)sizeof(char *), (int)sizeof(float), (int)sizeof(double));
	printf("sizeof struct s=%d\n", (int)sizeof(struct s));
	l = sizeof(long);
	printf("sizeof as long arg: %ld\n", (long)sizeof(int));
	printf("escapes: %d %d\n", p[0], p[1]);
	printf("char signed: %d\n", (char)0x80 < 0);
	printf("int overflow 30000+30000=%d\n", 30000 + 30000);
	printf("long mult 1000*1000=%ld\n", 1000L * 1000L);
	printf("shift 1<<15=%d\n", 1 << 15);
	u = 65535;
	printf("unsigned 65535 > 0: %d, -1 < u: %d\n", u > 0, -1 < u);
	printf("rand: %d %d %d\n", rand(), rand(), rand());
	printf("double: %f %e %g\n", 3.25, 1234.5, 0.001);
	printf("ld %ld lu %lu x %x o %o\n", 123456789L, 3000000000L, 255, 8);
	printf("%5s|%-5s|%05d|%.2s|%c\n", "ab", "cd", 42, "xyz", 'q');
	printf("locals distinct after 14 chars: %d (want 3)\n", abcdefghijklmn1 + abcdefghijklmn2);
	printf("externals distinct: %d (want 30)\n", externalnamexx1 + externalnamexx2);
	printf("sprintf returns: %d\n", (int)(sprintf((char *)&l, "%d", 1) != 0));
	return 0;
}

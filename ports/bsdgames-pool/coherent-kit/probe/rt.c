/* runtime probe: sizes and behaviours, printed to stdout */
#include <stdio.h>
struct s { int a; long b; };
int main()
{
	char *p = "\101\x42";
	printf("sizeof char=%d short=%d int=%d long=%d ptr=%d float=%d double=%d\n",
	    (int)sizeof(char), (int)sizeof(short), (int)sizeof(int), (int)sizeof(long),
	    (int)sizeof(char *), (int)sizeof(float), (int)sizeof(double));
	printf("sizeof struct s=%d\n", (int)sizeof(struct s));
	printf("escapes: %d %d\n", p[0], p[1]);
	printf("char signed: %d\n", (char)0x80 < 0);
	printf("int overflow 30000+30000=%d\n", 30000 + 30000);
	printf("long mult 1000*1000=%ld\n", 1000L * 1000L);
	printf("shift 1<<15=%d\n", 1 << 15);
	printf("rand max sample: %d %d %d\n", rand(), rand(), rand());
	printf("double: %f %e %g\n", 3.25, 1234.5, 0.001);
	printf("percent-ld %ld, percent-lu %lu, percent-x %x, percent-o %o\n", 123456789L, 4000000000L, 255, 8);
	printf("%5s|%-5s|%05d|%.2s\n", "ab", "cd", 42, "xyz");
	return 0;
}

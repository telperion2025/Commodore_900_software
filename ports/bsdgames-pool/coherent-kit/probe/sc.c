/* round 6: scanf scan sets and %lf, ftime resolution, ptr diff size */
#include <stdio.h>
#include <timeb.h>

main()
{
	char a[40], b[40];
	double d;
	int n, i, k, last, seen;
	struct timeb t;
	char *p, *q;
	long t0;

	n = sscanf("  ;;abc def", "%*[ \t;]%[^ \t;\n]", a);
	printf("sc: scanset n=%d a=<%s>\n", n, n > 0 ? a : "");
	d = 0.0;
	n = sscanf("3.5", "%lf", &d);
	printf("sc: lf n=%d d*10=%d\n", n, (int)(d * 10.0));
	n = sscanf("2.25", "%f", &d);
	printf("sc: f-into-double n=%d d*100=%d\n", n, (int)(d * 100.0));
	p = a; q = a + 7;
	printf("sc: sizeof(q-p)=%d\n", sizeof(q - p));
	ftime(&t);
	t0 = t.time;
	seen = 0; last = -1; k = 0;
	for (i = 0; i < 3000 && t.time < t0 + 2; i++) {
		ftime(&t);
		if (t.millitm != last) {
			seen++;
			last = t.millitm;
		}
		k = t.millitm;
	}
	printf("sc: ftime distinct millitm values=%d in %d calls, last=%d\n", seen, i, k);
	exit(0);
}

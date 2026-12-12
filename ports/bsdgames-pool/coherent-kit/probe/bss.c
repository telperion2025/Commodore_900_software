/* round 8: big bss and big heap blocks */
char	bigb[40000];

main()
{
	char *p, *q;

	write(1, "bss: started\n", 13);
	bigb[39999] = 1;
	p = calloc(1020, 34);
	q = malloc(60000);
	printf("bss: %d calloc %s malloc %s\n", bigb[39999],
	    p ? "ok" : "failed", q ? "ok" : "failed");
	if (p)
		p[34679] = 2;
	if (q)
		q[59999] = 3;
	printf("bss: written\n");
	exit(0);
}

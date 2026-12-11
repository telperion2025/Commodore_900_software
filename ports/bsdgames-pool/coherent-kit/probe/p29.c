/* pointer comparison against plain 0 and NULL from stdio */
#include <stdio.h>
int g(p) char *p; { if (p == 0) return 1; if (p == NULL) return 2; return 0; }

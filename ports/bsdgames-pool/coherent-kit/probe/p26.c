/* union and pointer to member */
union u { int i; long l; char *p; } x;
int g() { union u *q = &x; return q->i; }
